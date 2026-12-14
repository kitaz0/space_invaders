#pragma once

#include "win_frontend/shared_resources.h"

class DeviceBase;
class DeviceContextBase;

namespace Core {
class WindowSizeEvent;
class Window;

} // namespace Core

class VideoBackend {
  public:
    virtual ~VideoBackend() = default;

    virtual void initialize(Core::Window* pWindow) = 0;
    virtual void shutdown() = 0;
    virtual const char* getName() = 0;

    virtual DeviceBase* getDevice() const = 0;
    virtual DeviceContextBase* getDeviceContext() const = 0;

    virtual bool onSize(Core::WindowSizeEvent& e) = 0;

    virtual void startFrame() = 0;
    virtual void endFrame() = 0;

    virtual void startRenderThread(std::stop_token stopToken, SharedResources& sharedResources) = 0;
};