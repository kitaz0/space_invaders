#pragma once

#include "common/ringbuffer.h"
#include "shared_resources.h"
#include "state_stack.h"

#include <memory>
#include <d3d11_4.h>
#include <wrl/client.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

class VideoBackend;

namespace Common {
class Timer;
} // namespace Common

namespace Core {
class Event;
class InputState;
class LayerBase;
class LayerFactory;
class WindowSizeEvent;
class Window;

} // namespace Core

using Microsoft::WRL::ComPtr;

namespace Core {

class Application {
  public:
    Application();
    virtual ~Application();

    Application(Application& other) = delete;
    Application(Application&& other) = delete;
    Application& operator=(Application& other) = delete;
    Application& operator=(Application&& other) = delete;

    virtual void init() = 0;
    void _init(HINSTANCE hInstance, int nCmdShow);

    void run();

    LayerFactory* getLayerFactory() const;
    void pushLayer(std::unique_ptr<LayerBase> state);
    void popLayer();

    // void updateFrameStats(double dt);
    void draw(float dt);
    void onEvent(Event& event);

  private:
    void processEvents();
    bool onSize(WindowSizeEvent& event);

  private:
    std::unique_ptr<Common::Timer> m_timer;
    std::unique_ptr<InputState> m_keyState;
    std::unique_ptr<VideoBackend> m_videoBackend;
    std::unique_ptr<LayerFactory> m_layerFactory;
    std::unique_ptr<Window> m_window;
    StateStack<LayerBase> m_stateStack;
    Common::Ringbuffer<std::unique_ptr<Event>> m_eventQueue;

    SharedResources m_sharedResources;
    std::jthread m_renderThread;
};

} // namespace Core