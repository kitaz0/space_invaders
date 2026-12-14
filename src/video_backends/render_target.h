#pragma once

#include "common/log.h"
#include "device_object.h"
#include "err.h"
#include "texture2d.h"

#include <d3d11_4.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

using Microsoft::WRL::ComPtr;

class RenderTargetBase : public DeviceObjectBase {
  public:
    RenderTargetBase(uint32_t width, uint32_t height, bool genDsv, bool genSrvRt,
                     bool genSrvDs = false)
        : m_width(width), m_height(height), m_genDsv(genDsv), m_genSrvRt(genSrvRt),
          m_genSrvDs(genSrvDs) {

        m_aspectRatio = static_cast<FLOAT>(width) / height;

        m_clearColor[0] = 40.0f / 255.0f;
        m_clearColor[1] = 45.0f / 255.0f;
        m_clearColor[2] = 53.0f / 255.0f;
        m_clearColor[3] = 255.0f / 255.0f;
    }

    virtual void addAttachment() = 0;
    virtual void addAttachment(std::unique_ptr<Texture2DBufferBase>&& textureBuffer) = 0;

    void setClearColor(const std::array<float, 4>& color) {
        m_clearColor = color;
    };

    void setClearColor(float r, float g, float b, float a) {
        setClearColor({r, g, b, a});
    }

    [[nodiscard]] auto getClearColor() const {
        return std::span(m_clearColor);
    }

    [[nodiscard]] uint32_t getWidth() const {
        return m_width;
    }

    [[nodiscard]] uint32_t getHeight() const {
        return m_height;
    }

    [[nodiscard]] float getAspectRatio() const {
        return m_aspectRatio;
    }

    [[nodiscard]] bool canUseRtAsShaderResource() const {
        return m_genSrvRt;
    }

    [[nodiscard]] bool canUseDsAsShaderResource() const {
        return m_genSrvDs;
    }

    [[nodiscard]] bool hasDepthStencilView() const {
        return m_genDsv;
    }

  protected:
    bool m_genSrvRt; // should a srv be created for each render target?
    bool m_genSrvDs; // should a srv be created for the depth stencilc buffer?
    bool m_genDsv;   // should a depth stencil view be created?

    uint32_t m_width;
    uint32_t m_height;
    float m_aspectRatio;
    std::array<float, 4> m_clearColor;
}; // class VideoCore::RenderTarget

namespace D3D11 {

class RenderTarget : public RenderTargetBase {
  public:
    RenderTarget(ID3D11Device* pDevice, uint32_t width, uint32_t height, bool genDsv, bool genSrvRt,
                 bool genSrvDs = false);

    virtual void addAttachment() override;

    virtual void addAttachment(std::unique_ptr<Texture2DBufferBase>&& textureBuffer) override;

    // virtual void clear() override;

    [[nodiscard]] auto& getRenderTargetViews() const {
        return m_rtvs;
    }

    [[nodiscard]] ID3D11DepthStencilView* getDepthStencilView() const {
        return m_dsv;
    }

  private:
    std::unique_ptr<Texture2DBuffer> createTexture2D(DXGI_FORMAT format, UINT bindFlags) {
        return std::make_unique<Texture2DBuffer>(m_device, m_width, m_height, format, bindFlags);
    }

    void createDsv();

  private:
    ID3D11Device* m_device;

    // texture2d instances, keep them alive so all their views stay alive
    std::vector<std::unique_ptr<Texture2DBuffer>> m_textures;

    // attachments
    std::vector<ID3D11ShaderResourceView*> m_srvs;
    std::vector<ID3D11RenderTargetView*> m_rtvs;

    // depth stencil
    ID3D11DepthStencilView* m_dsv;
    ID3D11ShaderResourceView* m_dsSrv;
}; // class RenderTarget

} // namespace D3D11