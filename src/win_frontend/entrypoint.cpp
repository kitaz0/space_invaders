#include "application.h"
#include "emulation_timing.h"
#include "runtime_stats.h"
#include "game_bitmap.h"
#include "game_controls.h"
#include "memory_view.h"
#include "common/profile.h"
#include "common/ringbuffer.h"
#include "console.h"
#include "layer_base.h"
#include "win_frontend/event.h"
#include "win_frontend/key_event.h"

#include "space_invaders/io.h"
#include "space_invaders/main.h"

#include "video_backends/device.h"
#include "video_backends/device_context.h"
#include "video_backends/video_backend.h"

#include <imgui/imgui.h>

#include <windows.h>

class Layer : public Core::LayerBase {
  public:
    Layer(const Core::LayerDependencies& deps) : Core::LayerBase(deps) {}

    virtual void render() override {
        auto* device = m_deps.videoBackend->getDevice();
        auto* finalRenderTarget = device->getPresentRenderTarget();
        auto* ctx = m_deps.videoBackend->getDeviceContext();
        ctx->clearRenderTarget(finalRenderTarget);
        ctx->bindRenderTarget(finalRenderTarget);

        if (finalRenderTarget->getWidth() != m_targetWidth ||
            finalRenderTarget->getHeight() != m_targetHeight)
            updateQuad(device, finalRenderTarget->getWidth(), finalRenderTarget->getHeight());
        Desktop::decodeBitmap(i8080::getFramebuffer(), m_image);
        ctx->setTextureData(m_texFromMem.get(), m_image);

        ctx->bindRenderTarget(finalRenderTarget);
        ctx->bindVertexBuffers({m_vertexBuffer.get()}, {8 * sizeof(float)}, {0});
        ctx->bindIndexBuffer(m_indexBuffer.get(), 0);
        ctx->bindTexture(0, m_texFromMem.get());
        ctx->bindPipeline(m_pipeline.get());
        ctx->drawIndexed(6, 0, 0);

        // TODO: implement in a separate layer
        {
            if (ImGui::Begin("Control")) {
                bool limited = i8080::isSpeedLimited();
                if (ImGui::Checkbox("Limit game speed", &limited))
                    i8080::setSpeedLimited(limited);
                ImGui::Text("Game target: %.2f Hz", Desktop::gameFrequency);
                ImGui::Text("Renderer: %.1f FPS", ImGui::GetIO().Framerate);
                const auto& stats = Desktop::runtimeStats;
                ImGui::Text("Game: %.2f FPS (0 when paused)", stats.gameFps);
                ImGui::Text("Main-loop interval avg/max: %.2f / %.2f ms", stats.averageMs,
                            stats.worstMs);
                ImGui::Text("Emulation per loop avg/max: %.3f / %.3f ms", stats.emulationAverageMs,
                            stats.emulationWorstMs);
                ImGui::Text("Emulated address space: %zu bytes (ROM/video RAM included)",
                            i8080::getMemory().size());
                ImGui::Text("Decoded bitmap: %zu bytes (CPU)", m_image.size());
                ImGui::TextUnformatted("Timing: last ~1 s; excludes GPU execution timing.\nMemory: "
                                       "selected buffers, not total process/GPU usage.");
                if (!limited)
                    ImGui::TextWrapped(
                        "One game frame per rendered frame. VSync may cap unrestricted speed.");
                ImGui::Checkbox("Memory viewer", &m_showMemory);
                bool capture = i8080::isDisassemblyCaptureEnabled();
                if (ImGui::Checkbox("Record disassembly", &capture))
                    i8080::setDisassemblyCaptureEnabled(capture);
                ImGui::TextUnformatted("A / D: move (both players)\nSpace: fire (both "
                                       "players)\nEnter: coin   1: one player   2: two players");
                ImGui::Separator();

                if (ImGui::Button("Reset")) {
                    i8080::reset();
                }

                if (ImGui::Button("Step next instruction")) {
                    i8080::stepNextInstruction();
                }

                if (ImGui::Button("Inject half vblank interrupt")) {
                    i8080::injectVBlankInterrupt(0x1);
                }

                if (ImGui::Button("Inject vblank interrupt")) {
                    i8080::injectVBlankInterrupt(0x2);
                }

                if (ImGui::Button(i8080::isPaused() ? "Resume" : "Pause")) {
                    i8080::togglePauseResume();
                }
            }
            ImGui::End();
        }

        if (i8080::isDisassemblyCaptureEnabled()) {
            if (ImGui::Begin("Disassembly")) {
                auto& history = i8080::getDisassembly();
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(history.size()));
                while (clipper.Step())
                    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
                        ImGui::TextUnformatted(history[static_cast<size_t>(row)].c_str());
            }
            ImGui::End();
        }

        auto recentStates = i8080::getRecentStates();
        {
            ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar;
            ImGui::Begin("i8080 state", 0, windowFlags);

            auto& rec = recentStates.rec;
            auto& prev = recentStates.prev;

            auto getColor = [](uint16_t l, uint32_t r) {
                ImVec4 color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

                if (l != r)
                    color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);

                return color;
            };

            auto drawDebugInfo = [&prev, &getColor](const i8080::StateView& state) {
                ImGui::Text("Misc");
                ImGui::TextColored(getColor(state.pc, prev.pc), "pc \t0x%04X", state.pc);
                ImGui::TextColored(getColor(state.sp, prev.sp), "sp \t0x%04X", state.sp);
                ImGui::TextColored(getColor(state.int_enable, prev.int_enable), "int\t%i",
                                   state.int_enable);
                ImGui::Separator();

                ImGui::Text("Register states");
                ImGui::TextColored(getColor(state.a, prev.a), "A  \t0x%02X", state.a);
                ImGui::TextColored(getColor(state.b, prev.b), "B  \t0x%02X", state.b);
                ImGui::TextColored(getColor(state.c, prev.c), "C  \t0x%02X", state.c);
                ImGui::TextColored(getColor(state.d, prev.d), "D  \t0x%02X", state.d);
                ImGui::TextColored(getColor(state.e, prev.e), "E  \t0x%02X", state.e);
                ImGui::TextColored(getColor(state.h, prev.h), "H  \t0x%02X", state.h);
                ImGui::TextColored(getColor(state.l, prev.l), "L  \t0x%02X", state.l);
                ImGui::Separator();

                ImGui::Text("Condition codes");
                ImGui::TextColored(getColor(state.cc.z, prev.cc.z), "z  \t%i", state.cc.z);
                ImGui::TextColored(getColor(state.cc.s, prev.cc.s), "s  \t%i", state.cc.s);
                ImGui::TextColored(getColor(state.cc.p, prev.cc.p), "p  \t%i", state.cc.p);
                ImGui::TextColored(getColor(state.cc.cy, prev.cc.cy), "cy \t%i", state.cc.cy);
                // ImGui::Text("ac\t%i", rec.cc.ac);
            };

            ImGuiTableFlags flags =
                ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;

            if (ImGui::BeginTable("Table", 2, flags)) {
                ImGui::TableSetupColumn("Latest", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Previous", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                drawDebugInfo(rec);

                ImGui::TableSetColumnIndex(1);
                drawDebugInfo(prev);

                ImGui::EndTable();
            }

            ImGui::End();
        }

        if (m_showMemory)
            drawMemory();
        ImGui::DockSpaceOverViewport(0, ImGuiDockNodeFlags_PassthruCentralNode);
    }

    virtual void onEnter() override {
        FixedPipelineKey fixedPipeline;
        fixedPipeline.bs.blendEnable = FIXED_PIPELINE_STATE_BLEND_ENABLE_FALSE;
        fixedPipeline.ds.depthEnable = FIXED_PIPELINE_STATE_DEPTH_ENABLE_FALSE;
        fixedPipeline.rs.cullMode = FIXED_PIPELINE_STATE_CULL_NONE;
        fixedPipeline.ss;
        fixedPipeline.topology = FIXED_PIPELINE_STATE_TOPOLOGY_TRIANGLELIST;
        fixedPipeline.vertexFormat = HAS_TEXCOORD0;
        ShaderDescriptor vertexShader;
        vertexShader.path = "shaders/triangle.hlsl";
        vertexShader.stage = STAGE::VERTEX;
        vertexShader.defines;
        ShaderDescriptor pixelShader;
        pixelShader.path = "shaders/triangle.hlsl";
        pixelShader.stage = STAGE::PIXEL;
        pixelShader.defines;

        GraphicsPipelineDescriptor pipelineDesc;
        pipelineDesc.vertexShader = vertexShader;
        pipelineDesc.pixelShader = pixelShader;
        pipelineDesc.fixedPipelineKey = fixedPipeline;

        m_pipeline = std::make_unique<GraphicsPipelineKey>(pipelineDesc);

        auto* device = m_deps.videoBackend->getDevice();
        std::vector<uint32_t> indexData = {0, 1, 2, 2, 3, 0};
        std::span<uint8_t> indexDataSpan(reinterpret_cast<uint8_t*>(indexData.data()),
                                         indexData.size() * sizeof(uint32_t));
        // clang-format on

        m_indexBuffer = device->createImmutableBuffer(BIND_INDEX_BUFFER, 0, indexDataSpan);
        m_texFromMem = device->createTexture(Desktop::gameWidth, Desktop::gameHeight, false);
        m_image.resize(Desktop::gameWidth * Desktop::gameHeight);
    }

    virtual void onExit() override {}

    virtual void onUpdate(double) override {
        const auto* input = m_deps.inputState;
        const bool keyboard = !ImGui::GetIO().WantCaptureKeyboard;
        auto down = [input, keyboard](Core::VirtualKey key) {
            return keyboard && input->isPressed(key);
        };
        Desktop::applyControls({down(Core::VirtualKey::A), down(Core::VirtualKey::D),
                                down(Core::VirtualKey::SPACE), down(Core::VirtualKey::RETURN),
                                down(Core::VirtualKey::NUM1), down(Core::VirtualKey::NUM2)});
    }
    virtual void onEvent(Core::Event&) override {}

    virtual const char* toString() const override {
        return "Layer";
    }

    virtual VideoCore::RenderTarget* const getRenderTarget() const override {
        return nullptr;
    }

  private:
    void updateQuad(DeviceBase* device, uint32_t width, uint32_t height) {
        m_targetWidth = std::max(width, 1u);
        m_targetHeight = std::max(height, 1u);
        const float aspect = float(m_targetWidth) / m_targetHeight;
        constexpr float gameAspect = float(Desktop::gameWidth) / Desktop::gameHeight;
        const float halfHeight = 0.9f * std::min(1.0f, aspect / gameAspect);
        const float halfWidth = halfHeight * gameAspect / aspect;
        // Shader flips V for the D3D texture origin; bitmap is already portrait.
        std::array<float, 32> vertices{
            -halfWidth, -halfHeight, 0, 1, 0, 0, 0, 0, halfWidth,  -halfHeight, 0, 1, 1, 0, 0, 0,
            halfWidth,  halfHeight,  0, 1, 1, 1, 0, 0, -halfWidth, halfHeight,  0, 1, 0, 1, 0, 0};
        m_vertexBuffer = device->createImmutableBuffer(
            BIND_VERTEX_BUFFER, 0, {reinterpret_cast<uint8_t*>(vertices.data()), sizeof(vertices)});
    }

    void drawMemory() {
        Desktop::drawMemoryViewer(m_showMemory, m_memoryAddress, i8080::getMemory());
    }

    uint32_t m_targetWidth = 0, m_targetHeight = 0, m_memoryAddress = 0x2000;
    bool m_showMemory = true;
    std::unique_ptr<GraphicsPipelineKey> m_pipeline;
    std::unique_ptr<BufferBase> m_vertexBuffer;
    std::unique_ptr<Texture2DBufferBase> m_texFromMem;
    std::unique_ptr<BufferBase> m_indexBuffer;
    std::vector<uint8_t> m_image;
};

class App : public Core::Application {
  public:
    virtual void init() override {
        std::cout << "Editor app init" << std::endl;
        auto layerFactory = getLayerFactory();

        auto layer = layerFactory->create<Layer>();
        pushLayer(std::move(layer));
    }
};

Core::Application* createApplication() {
    return new App;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {

    Console::RequestConsole();
    auto& logger = Common::Logger::LoggerImpl::getInstance();
    logger.start();
    LOG_INFO(Common::Logger::Class::Core, "Logger initialized successfully");
    LOG_TRACE(Common::Logger::Class::Log, "test color");
    LOG_DEBUG(Common::Logger::Class::Log, "test color");
    LOG_INFO(Common::Logger::Class::Log, "test color");
    LOG_WARNING(Common::Logger::Class::Log, "test color");
    LOG_ERROR(Common::Logger::Class::Log, "test color");
    LOG_CRITICAL(Common::Logger::Class::Log, "test color");
    {
        PROFILE_SET_THREAD_NAME("main thread");
        PROFILE_BEGIN_SESSION("Application init");
        Core::Application* app = createApplication();
        app->_init(hInstance, nCmdShow);
        PROFILE_END_SESSION();

        PROFILE_BEGIN_SESSION("Application run");
        app->run();
        PROFILE_END_SESSION();

        delete app;
    }
    LOG_INFO(Common::Logger::Class::Core, "Close");
    logger.stop();
    Console::Clean();
    return 0;
}