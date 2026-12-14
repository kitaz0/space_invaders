#include "common/log.h"
#include "err.h"
#include "swap_chain.h"
#include "texture2d.h"

namespace D3D11 {

SwapChain::SwapChain(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx)
    : m_device(pDevice), m_ctx(pCtx) {}

SwapChain::~SwapChain() = default;

void SwapChain::onSize(unsigned int reqWidth, unsigned int reqHeight) {
    LOG_INFO(Common::Logger::Class::VideoBackend, "Swap chain: Resize");
    HR(m_swapChain->ResizeBuffers(NUM_FRAMEBUFFERS, reqWidth, reqHeight, DXGI_FORMAT_R8G8B8A8_UNORM,
                                  0));
}

void SwapChain::present() {
    DXGI_PRESENT_PARAMETERS presentParameters{};
    presentParameters.DirtyRectsCount = 0u; // means update the whole frame
    presentParameters.pDirtyRects = NULL;
    presentParameters.pScrollRect =
        NULL; // no content should be scrolled from the previous frame to the current frame;
    presentParameters.pScrollOffset = NULL;

    // set to 0u: no sync
    // set to 1u: vsync
    m_swapChain->Present1(1u, 0u, &presentParameters);
}

void SwapChain::create(HWND hwnd, unsigned int reqWidth, unsigned int reqHeight) {
    // To correctly create the swap chain, we must use the IDXGIFactory that was
    // used to create the device.  If we tried to use a different IDXGIFactory instance
    // (by calling CreateDXGIFactory), we get an error: "IDXGIFactory::CreateSwapChain:
    // This function is being called with a device from a different IDXGIFactory."

    ComPtr<IDXGIDevice> dxgiDevice = nullptr;
    HR(m_device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice));

    ComPtr<IDXGIAdapter> dxgiAdapter = nullptr;
    HR(dxgiDevice->GetParent(__uuidof(IDXGIAdapter), (void**)dxgiAdapter.ReleaseAndGetAddressOf()));

    ComPtr<IDXGIFactory2> dxgiFactory2 = nullptr;
    HR(dxgiAdapter->GetParent(__uuidof(IDXGIFactory2),
                              (void**)dxgiFactory2.ReleaseAndGetAddressOf()));

    DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
    swapChainDesc.Width =
        reqWidth; // 0u would mean: obtain the width of the output window at runtime.
    swapChainDesc.Height =
        reqHeight; // 0u would mean: obtain the height of the output window at runtime.
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.Stereo = FALSE;          // set to TRUE if you render image twice for 3D glasses
    swapChainDesc.SampleDesc.Count = 1u;   // no antialiasing via msaa
    swapChainDesc.SampleDesc.Quality = 0u; // no antialiasing via msaa
    swapChainDesc.BufferCount = 2u;        // one front buffer, and one back buffer
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.Scaling = DXGI_SCALING_NONE; // DXGI_SCALING_STRETCH
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH; // Allow to switch from windowed
                                                                  // to full screen and vice versa

    // optional
    // DXGI_SWAP_CHAIN_FULLSCREEN_DESC swapChainFullscreenDesc{};
    // IDXGIOutput* restrictToOutput = nullptr;

    HR(dxgiFactory2->CreateSwapChainForHwnd(
        m_device, hwnd, &swapChainDesc,
        /*&swapChainFullscreenDesc,*/ nullptr, // nullptr: for windowed mode
        /*restrictToOutput,*/ nullptr,         // nullptr: don't want to restrict content to output
                                               // target
        m_swapChain.ReleaseAndGetAddressOf()));

    onSize(reqWidth, reqHeight);
}

std::unique_ptr<Texture2DBuffer> SwapChain::getBuffer() {
    ComPtr<ID3D11Texture2D> backbuffer;
    HRESULT hr =
        m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                               reinterpret_cast<void**>(backbuffer.ReleaseAndGetAddressOf()));

    return std::make_unique<Texture2DBuffer>(m_device, backbuffer);
}

} // namespace D3D11