#include "d3d11_backend.h"

#include "common/log.h"
#include "common/profile.h"
#include "common/stopwatch.h"
#include "err.h"
#include "gpu_profiler.h"
#include "texture2d.h"
#include "util.h"
#include "win_frontend/window.h"
#include "win_frontend/window_event.h"

#include <DirectXColors.h>
#include <d3d11_4.h>
#include <imgui/imgui_impl_dx11.h>
#include <imgui/imgui_impl_win32.h>
#include <wrl/client.h>

#include <array>

using Microsoft::WRL::ComPtr;

void imguiShutdown() {
    LOG_INFO(Common::Logger::Class::VideoBackend, "ImGui client clean");

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}
void imguiInit(HWND hwnd, ID3D11Device* pDevice, ID3D11DeviceContext* pCtx) {
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    // ImGui::StyleColorsLight();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(pDevice, pCtx);
}

namespace D3D11 {

void D3D11Backend::initialize(Core::Window* pWindow) {
    PROFILE_FUNCTION();

    LOG_INFO(Common::Logger::Class::VideoBackend, "Renderer: Init D3D11");

    UINT creationFlags = 0;

#if defined(DEBUG) || defined(_DEBUG)
    creationFlags |= D3D11_CREATE_DEVICE_FLAG::D3D11_CREATE_DEVICE_DEBUG;
#endif

    D3D_FEATURE_LEVEL featureLevel;
    std::array<D3D_FEATURE_LEVEL, 2> requestedFeatureLevels = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
    };

    auto videoAdapterList = enumerateAdapters();
    printAvailableVideoAdapters(videoAdapterList);
    auto videoAdapter = chooseAdapter(videoAdapterList);

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> immediateContext;
    ComPtr<ID3D11Device5> device5;
    ComPtr<ID3D11DeviceContext4> immediateContext4;

    // https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-d3d11createdevice
    // based on the retrieved feature lvl, we can make some choices (not implemented yet)
    HR(D3D11CreateDevice(
        videoAdapter,            // use our chosen video adapter
        D3D_DRIVER_TYPE_UNKNOWN, // must be set to unknown if we specify a video adapter
        nullptr,                 // handle to a DLL that implements a software rasterizer
        creationFlags,           // enable runtime layers (such as DEBUG layer)
        requestedFeatureLevels.data(), static_cast<UINT>(requestedFeatureLevels.size()),
        D3D11_SDK_VERSION,               // use D3D11_SDK
        device.ReleaseAndGetAddressOf(), // returns a device to this location
        &featureLevel,
        immediateContext.ReleaseAndGetAddressOf() // returns a context to this
                                                  // location// use D3D11_SDK
        ));

    HR(device.As(&device5));
    HR(immediateContext.As(&immediateContext4));

    // m_device = std::make_unique<D3D11Device>(device, device5, immediateContext,
    // immediateContext4); m_gfxCtx = m_device->createGraphicsContext();

    auto* pDevice = device.Get();
    auto* pCtx = immediateContext.Get();

    // PROFILE_D3D11_INIT(m_profileContext, pDevice, pCtx);
    // m_gpuProfiler->init(pDevice);

    unsigned int clientWidth = pWindow->getClientRectWidth();
    unsigned int clientHeight = pWindow->getClientRectHeight();

    m_swapChain = std::make_unique<SwapChain>(pDevice, pCtx);
    m_swapChain->create(pWindow->getHandle(), clientWidth, clientHeight);

    // tmpDevice = pDevice;
    // tmpCtx = pCtx;

    imguiInit(pWindow->getHandle(), pDevice, pCtx);

    m_device = std::make_unique<Device>(device);
    m_ctx = std::make_unique<DeviceContext>(device, immediateContext);

    m_presentRenderTarget = std::make_unique<RenderTarget>(pDevice, 1, 1, false, false);
    m_device->setPresentRenderTarget(m_presentRenderTarget.get());
}

void D3D11Backend::shutdown() {
    imguiShutdown();
}

bool D3D11Backend::onSize(Core::WindowSizeEvent& e) {
    LOG_INFO(Common::Logger::Class::VideoBackend, "Renderer: onSize");
    LOG_TRACE(Common::Logger::Class::VideoBackend, "{}", e.toString());

    if (!e.isMinimized()) {
        // we have to clear all old references associated with swapchain buffers before we can
        // resize
        if (m_presentRenderTarget)
            m_presentRenderTarget.reset();

        unsigned int clientRectWidth = e.getWidth();
        unsigned int clientRectHeight = e.getHeight();

        m_swapChain->onSize(clientRectWidth, clientRectHeight);
        auto backbuffer = m_swapChain->getBuffer();
        m_presentRenderTarget = std::make_unique<RenderTarget>(
            m_device->getHandle(), clientRectWidth, clientRectHeight, false, false);

        m_presentRenderTarget->addAttachment(std::move(backbuffer));
        m_device->setPresentRenderTarget(m_presentRenderTarget.get());
    }

    return false;
}

void D3D11Backend::startFrame() {
    // Start the Dear ImGui frame
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

// TODO: replace it, global bad
std::array<ImDrawData, 2> gImGuiCommands;
int gImGuiCommandsIndex = 0;

void D3D11Backend::endFrame() {
    // Rendering
    ImGui::Render();

    // according to https://github.com/ocornut/imgui/issues/5109
    // just submitting ImGui::GetDrawData() is sufficient
    // ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    auto* drawData = ImGui::GetDrawData();
    gImGuiCommands[gImGuiCommandsIndex] = *drawData;
    m_ctx->drawImGui(&gImGuiCommands[gImGuiCommandsIndex]);

    ImGuiIO& io = ImGui::GetIO();
    // Update additional Platform
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
    }

    gImGuiCommandsIndex = (gImGuiCommandsIndex + 1) % 2;
}

void D3D11Backend::startRenderThread(std::stop_token stopToken, SharedResources& sharedResources) {
    LOG_INFO(Common::Logger::Class::VideoBackend, "start render thread");

    // Common::Stopwatch stopwatch;
    while (!stopToken.stop_requested()) {
        {
            std::unique_lock<std::mutex> lock(sharedResources.mtx);
            sharedResources.cv.wait(lock, [&sharedResources] { return sharedResources.ready; });
        }
        // stopwatch.start();
        m_ctx->flush();

        ImGuiIO& io = ImGui::GetIO();
        // Render additional Platform
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            ImGui::RenderPlatformWindowsDefault();
        }

        m_swapChain->present();
        // float time = stopwatch.stop();
        // LOG_DEBUG(Common::Logger::Class::VideoBackend, "Render frame took {}s", time);

        {
            std::unique_lock<std::mutex> lock(sharedResources.mtx);
            sharedResources.processed = true;
            sharedResources.ready = false;
            sharedResources.cv.notify_one(); // Notify the main thread
        }
    }

    shutdown();
    LOG_INFO(Common::Logger::Class::VideoBackend, "Stop render thread");
}

} // namespace D3D11