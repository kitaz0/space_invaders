#include "application.h"
#include "emulation_timing.h"
#include "runtime_stats.h"

#include "common/log.h"
#include "common/profile.h"
#include "common/timer.h"
#include "event.h"
#include "input_state.h"
#include "key_event.h"
#include "layer_base.h"
#include "mouse_event.h"
#include "space_invaders/main.h"
#include "video_backends/d3d11_backend.h"
#include "window.h"
#include "window_event.h"

#include <array>
#include <sstream>

#include <DirectXColors.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h> // DirectX Graphics Infrastructure, for swap chain
#include <windows.h>

namespace Core {

Application::Application()
    : m_timer(std::make_unique<Common::Timer>()), m_keyState(std::make_unique<Core::InputState>()),
      m_videoBackend(std::make_unique<D3D11::D3D11Backend>()), m_stateStack(), m_eventQueue(100),
      m_sharedResources(), m_layerFactory(std::make_unique<Core::LayerFactory>(
                               m_videoBackend.get(), m_keyState.get(), &m_stateStack)),
      m_window(nullptr) {}

Application::~Application() {
    {
        std::unique_lock<std::mutex> lock(m_sharedResources.mtx);
        m_renderThread.request_stop();
        m_sharedResources.ready = true;
        m_sharedResources.cv.notify_all();
    }

    LOG_INFO(Common::Logger::Class::Core, "Application: Quit");
}

void Application::_init(HINSTANCE hInstance, int nCmdShow) {
    PROFILE_FUNCTION();

    LOG_INFO(Common::Logger::Class::Core, "Application: Init");

    if (!i8080::init("rom/invaders.rom")) {
        exit(1);
    }

    m_window =
        std::make_unique<Window>(this, hInstance, "Learn D3D11", WINDOW_WIDTH, WINDOW_HEIGHT);
    m_videoBackend->initialize(m_window.get());

    init();

    auto runRenderThread = [this](std::stop_token stopToken) {
        m_videoBackend->startRenderThread(stopToken, m_sharedResources);
    };
    m_renderThread = std::jthread(runRenderThread);

    m_window->show(nCmdShow);
}

void Application::run() {
    PROFILE_FUNCTION();

    Desktop::FramePacer pacer;
    int64_t cycleCredit = 0;
    uint64_t resetGeneration = i8080::getResetGeneration();
    m_timer->reset();
    MSG msg{};
    while (msg.message != WM_QUIT) {
        m_window->processMessage(&msg);

        m_timer->update();
        float dt = m_timer->getDeltaTime();

        processEvents();

        for (auto it = m_stateStack.rbegin(); it < m_stateStack.rend(); it++) {
            auto* layer = it->get();
            layer->onUpdate(dt);
        }
        if (resetGeneration != i8080::getResetGeneration()) {
            resetGeneration = i8080::getResetGeneration();
            pacer.reset();
            cycleCredit = 0;
        }
        const auto emulationStart = Desktop::StatsClock::now();
        unsigned completedFrames = 0;
        const bool running = !i8080::isPaused();
        const unsigned frames = pacer.framesDue(dt, running, i8080::isSpeedLimited());
        for (unsigned frame = 0; frame < frames && !i8080::isPaused(); ++frame) {
            for (uint32_t vector : {1u, 2u}) {
                cycleCredit += Desktop::cyclesPerFrame / 2;
                while (cycleCredit > 0 && !i8080::isPaused())
                    cycleCredit -= std::max(i8080::tick(), uint32_t{4});
                if (i8080::isPaused())
                    break;
                cycleCredit -= i8080::injectVBlankInterrupt(vector);
            }
            if (!i8080::isPaused())
                ++completedFrames;
        }
        if (!running && i8080::shouldStep())
            i8080::tick();

        Desktop::runtimeStats.sample(
            dt, completedFrames,
            std::chrono::duration<double, std::milli>(Desktop::StatsClock::now() - emulationStart)
                .count());
        draw(dt);
        m_stateStack.processPendingModifications();

        {
            std::unique_lock<std::mutex> lock(m_sharedResources.mtx);
            m_sharedResources.ready = true;
            m_sharedResources.processed = false;
            m_sharedResources.cv.notify_one();
            m_sharedResources.cv.wait(lock, [this] { return m_sharedResources.processed; });
        }
    }
}

LayerFactory* Application::getLayerFactory() const {
    return m_layerFactory.get();
}

void Application::pushLayer(std::unique_ptr<LayerBase> state) {
    m_stateStack.push(std::move(state));
}
void Application::popLayer() {
    m_stateStack.pop();
}

// void Application::updateFrameStats(double dt) {
//     static double acc = 0.0;
//
//     acc += dt;
//     if (acc >= 1000.0) {
//         std::stringstream ss;
//         ss << m_window->getName() << "\t"
//            << "FPS: " << round(1000.0 / dt) << " | "
//            << "cpu frame time: " << dt << "ms"
//            << " | "
//            << "gpu frame time: " << m_gpuProfiler->dt(GTS_EndFrame) << "ms";
//         m_window->setWindowText(ss.str().c_str());
//         acc = 0.0;
//     }
// }

void Application::draw(float dt) {
    auto isWindowHandleValid = m_window->getHandle();
    if (!isWindowHandleValid)
        return;

    PROFILE_SCOPE("draw frame");
    {
        PROFILE_D3D11_SCOPE(m_rasterizer->getProfileCtxt(), "draw frame");
        m_videoBackend->startFrame();
        for (auto it = m_stateStack.begin(); it < m_stateStack.end(); it++) {
            auto* layer = it->get();
            layer->render();
        }

        m_videoBackend->endFrame();
    }
}

void Application::onEvent(Core::Event& event) {

    auto onClose = [this](Core::WindowCloseEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::WindowCloseEvent>(event));
        return false;
    };
    auto onSize = [this](Core::WindowSizeEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::WindowSizeEvent>(event));
        return false;
    };
    auto onSetFocus = [this](Core::WindowSetFocusEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::WindowSetFocusEvent>(event));
        return false;
    };
    auto onKillFocus = [this](Core::WindowKillFocusEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::WindowKillFocusEvent>(event));
        return false;
    };
    auto onKeyDown = [this](Core::KeyDownEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::KeyDownEvent>(event));
        return false;
    };
    auto onKeyUp = [this](Core::KeyUpEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::KeyUpEvent>(event));
        return false;
    };
    auto onTextInput = [this](Core::TextInputEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::TextInputEvent>(event));
        return false;
    };
    auto onMouseButtonDown = [this](Core::MouseButtonDownEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::MouseButtonDownEvent>(event));
        return false;
    };
    auto onMouseButtonUp = [this](Core::MouseButtonUpEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::MouseButtonUpEvent>(event));
        return false;
    };
    auto onMouseMove = [this](Core::MouseMoveEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::MouseMoveEvent>(event));
        return false;
    };
    auto onMouseWheel = [this](Core::MouseWheelEvent& event) {
        m_eventQueue.push_back(std::make_unique<Core::MouseWheelEvent>(event));
        return false;
    };

    Core::EventDispatcher dispatcher(event);

    dispatcher.dispatch<Core::WindowCloseEvent>(onClose);

    dispatcher.dispatch<Core::WindowSizeEvent>(onSize);

    dispatcher.dispatch<Core::WindowSetFocusEvent>(onSetFocus);

    dispatcher.dispatch<Core::WindowKillFocusEvent>(onKillFocus);

    dispatcher.dispatch<Core::KeyDownEvent>(onKeyDown);

    dispatcher.dispatch<Core::KeyUpEvent>(onKeyUp);

    dispatcher.dispatch<Core::TextInputEvent>(onTextInput);

    dispatcher.dispatch<Core::MouseButtonDownEvent>(onMouseButtonDown);

    dispatcher.dispatch<Core::MouseButtonUpEvent>(onMouseButtonUp);

    dispatcher.dispatch<Core::MouseMoveEvent>(onMouseMove);

    dispatcher.dispatch<Core::MouseWheelEvent>(onMouseWheel);
}

void Application::processEvents() {
    auto onClose = [this](Core::WindowCloseEvent& event) {
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        this->m_window->clean();

        return false;
    };
    auto onSize = [this](Core::WindowSizeEvent& event) { return this->onSize(event); };
    auto onSetFocus = [this](Core::WindowSetFocusEvent& event) {
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };
    auto onKillFocus = [this](Core::WindowKillFocusEvent& event) {
        m_keyState->reset();
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };
    auto onKeyDown = [this](Core::KeyDownEvent& event) {
        m_keyState->setState(event.getKeyCode(), true);
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };
    auto onKeyUp = [this](Core::KeyUpEvent& event) {
        m_keyState->setState(event.getKeyCode(), false);
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };
    auto onMouseButtonDown = [this](Core::MouseButtonDownEvent& event) {
        m_keyState->setState(event.getKeyCode(), true);
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };
    auto onMouseButtonUp = [this](Core::MouseButtonUpEvent& event) {
        m_keyState->setState(event.getKeyCode(), false);
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        return false;
    };

    std::unique_ptr<Core::Event> e;
    while (m_eventQueue.pop_front(e)) {
        Core::Event& event = *e;

        Core::EventDispatcher dispatcher(event);

        dispatcher.dispatch<Core::WindowCloseEvent>(onClose);

        dispatcher.dispatch<Core::WindowSizeEvent>(onSize);

        dispatcher.dispatch<Core::WindowSetFocusEvent>(onSetFocus);

        dispatcher.dispatch<Core::WindowKillFocusEvent>(onKillFocus);

        dispatcher.dispatch<Core::KeyDownEvent>(onKeyDown);

        dispatcher.dispatch<Core::KeyUpEvent>(onKeyUp);

        dispatcher.dispatch<Core::MouseButtonDownEvent>(onMouseButtonDown);

        dispatcher.dispatch<Core::MouseButtonUpEvent>(onMouseButtonUp);

        for (auto it = m_stateStack.rbegin(); it < m_stateStack.rend(); it++) {
            auto* layer = it->get();
            layer->onEvent(event);
        }
    }
}

bool Application::onSize(Core::WindowSizeEvent& event) {
    LOG_INFO(Common::Logger::Class::Core, "Resize");
    LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());

    return m_videoBackend->onSize(event);
};

} // namespace Core