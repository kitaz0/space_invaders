#pragma once

#include "common/hash.h"
#include "device_object.h"
#include "err.h"
#include "texture_common.h"

#include <d3d11_4.h>
#include <wrl/client.h>

#include <cstdint>
#include <memory>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

class Texture2DBufferBase : public DeviceObjectBase {
  public:
    virtual uint32_t getWidth() const = 0;
    virtual uint32_t getHeight() const = 0;
    // virtual void setData(void* data, UINT rowSize) = 0;
}; // class Texture2DBufferBase

namespace D3D11 {

/**
 * @ todo use a staging buffer pool
 * https://stackoverflow.com/questions/50396189/d3d11-usage-staging-what-kind-of-gpu-cpu-memory-is-used
 */
class Texture2DBuffer : public Texture2DBufferBase {
  public:
    Texture2DBuffer(ID3D11Device* pDevice, uint32_t width, uint32_t height, DXGI_FORMAT format,
                    uint32_t bindFlags, bool generateMips = false);

    Texture2DBuffer(ID3D11Device* pDevice, const D3D11_TEXTURE2D_DESC& desc);

    Texture2DBuffer(ID3D11Device* pDevice, ComPtr<ID3D11Texture2D> pTexture);

    ID3D11Texture2D* getHandle() const {
        return m_texture.Get();
    }

    virtual uint32_t getWidth() const override {
        return m_desc.Width;
    }

    virtual uint32_t getHeight() const override {
        return m_desc.Height;
    }

    // virtual void setData(void* data, UINT rowSize) override {
    //     m_ctx->UpdateSubresource(m_texture.Get(), 0, nullptr, data, rowSize, 0);
    // }

    [[nodiscard]] ID3D11ShaderResourceView*
    getSRV(D3D11_SHADER_RESOURCE_VIEW_DESC* pDesc = nullptr);

    [[nodiscard]] ID3D11DepthStencilView* getDSV(D3D11_DEPTH_STENCIL_VIEW_DESC* pDesc = nullptr);

    [[nodiscard]] ID3D11RenderTargetView* getRTV(D3D11_RENDER_TARGET_VIEW_DESC* pDesc = nullptr);

    [[nodiscard]] ID3D11UnorderedAccessView*
    getUAV(D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc = nullptr);

  private:
    ID3D11Device* m_device;

    ComPtr<ID3D11Texture2D> m_texture;

    std::unordered_map<TextureViewDescriptor, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>,
                       TextureViewDescriptor::Hash>
        m_srvs;

    std::unordered_map<TextureViewDescriptor, Microsoft::WRL::ComPtr<ID3D11DepthStencilView>,
                       TextureViewDescriptor::Hash>
        m_dsvs;

    std::unordered_map<TextureViewDescriptor, Microsoft::WRL::ComPtr<ID3D11RenderTargetView>,
                       TextureViewDescriptor::Hash>
        m_rtvs;

    std::unordered_map<TextureViewDescriptor, Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView>,
                       TextureViewDescriptor::Hash>
        m_uavs;

    // edge case: pDesc == nullptr
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_defaultSrv;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_defaultDsv;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_defaultRtv;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_defaultUav;

    D3D11_TEXTURE2D_DESC m_desc;
    bool m_generateMips;
}; // class Texture2DBuffer

} // namespace D3D11