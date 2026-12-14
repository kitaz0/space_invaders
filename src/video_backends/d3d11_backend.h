#pragma once

#include "device.h"
#include "device_context.h"
#include "render_target.h"
#include "swap_chain.h"
#include "video_backend.h"

#include <memory>

namespace D3D11 {
// class Device;
// class GraphicsContext;
// class GPUProfiler;
// class ProfileCtxt;

} // namespace D3D11

namespace D3D11 {
class D3D11Backend : public VideoBackend {
  public:
    virtual void initialize(Core::Window* pWindow) override;
    virtual void shutdown() override;
    virtual const char* getName() override {
        return "D3D11";
    }

    virtual DeviceBase* getDevice() const override {
        return static_cast<DeviceBase*>(m_device.get());
    }
    virtual DeviceContextBase* getDeviceContext() const override {
        return static_cast<DeviceContextBase*>(m_ctx.get());
    }

    virtual bool onSize(Core::WindowSizeEvent& e) override;

    virtual void startFrame() override;
    virtual void endFrame() override;

    virtual void startRenderThread(std::stop_token stopToken,
                                   SharedResources& sharedResources) override;

  private:
    std::unique_ptr<Device> m_device;
    std::unique_ptr<DeviceContext> m_ctx;
    // std::unique_ptr<GpuProfiler> m_gpuProfiler;
    std::unique_ptr<SwapChain> m_swapChain;
    std::unique_ptr<RenderTarget> m_presentRenderTarget;
    // ProfileCtxt* m_profileContext;
};
} // namespace D3D11