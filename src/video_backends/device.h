#pragma once

#include "buffer.h"
#include "device_object.h"
#include "render_target.h"
#include "texture2d.h"

#include <filesystem>

class DeviceBase {
  public:
    virtual ~DeviceBase() = default;

    // TODO: Move this somewhere else
    [[nodiscard]] virtual RenderTargetBase* getPresentRenderTarget() const = 0;

    [[nodiscard]] virtual std::unique_ptr<RenderTargetBase>
    createRenderTarget(uint32_t width, uint32_t height, bool genDsv, bool genSrvRt,
                       bool genSrvDs = false) = 0;

    [[nodiscard]] virtual std::unique_ptr<BufferBase>
    createBuffer(uint32_t bindFlags, uint32_t miscFlags, uint32_t cpuAccessFlags, USAGE usage,
                 uint32_t byteWidth) = 0;

    [[nodiscard]] virtual std::unique_ptr<BufferBase>
    createImmutableBuffer(uint32_t bindFlags, uint32_t miscFlags,
                          std::span<uint8_t> initialData) = 0;

    [[nodiscard]] virtual std::unique_ptr<Texture2DBufferBase>
    createTexture(uint32_t width, uint32_t height, bool generateMips = false) = 0;
};

namespace D3D11 {

class Device : public DeviceBase {
  public:
    Device(Microsoft::WRL::ComPtr<ID3D11Device> device)
        : m_device(device), m_presentRenderTarget(nullptr) {}

    ID3D11Device* getHandle() const {
        return m_device.Get();
    }

    void setPresentRenderTarget(RenderTarget* renderTarget) {
        m_presentRenderTarget = renderTarget;
    };

    [[nodiscard]] virtual RenderTargetBase* getPresentRenderTarget() const {
        return m_presentRenderTarget;
    };

    virtual std::unique_ptr<RenderTargetBase> createRenderTarget(uint32_t width, uint32_t height,
                                                                 bool genDsv, bool genSrvRt,
                                                                 bool genSrvDs = false) override;

    virtual std::unique_ptr<BufferBase> createBuffer(uint32_t bindFlags, uint32_t miscFlags,
                                                     uint32_t cpuAccessFlags, USAGE usage,
                                                     uint32_t byteWidth) override;

    virtual std::unique_ptr<BufferBase>
    createImmutableBuffer(uint32_t bindFlags, uint32_t miscFlags,
                          std::span<uint8_t> initialData) override;

    [[nodiscard]] virtual std::unique_ptr<Texture2DBufferBase>
    createTexture(uint32_t width, uint32_t height, bool generateMips = false) override;

  private:
    RenderTarget* m_presentRenderTarget;
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
};

} // namespace D3D11