#pragma once

#include "common/log.h"
#include "err.h"
#include "texture2d.h"

#include "DDSTextureLoader/DDSTextureLoader11.h"
#include "stb_image/stb_image.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>

namespace D3D11 {

class StagingTexture : public Texture2DBufferBase {
  public:
    StagingTexture(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx, uint32_t width,
                   uint32_t height, DXGI_FORMAT format);

    StagingTexture(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx,
                   Microsoft::WRL::ComPtr<ID3D11Texture2D> pTexture);

    static std::unique_ptr<StagingTexture> loadFromFile(ID3D11Device* pDevice,
                                                        ID3D11DeviceContext* pCtx,
                                                        const std::filesystem::path& path);

    ID3D11Texture2D* getHandle() const {
        return m_texture.Get();
    }

    virtual uint32_t getWidth() const override {
        return m_desc.Width;
    }

    virtual uint32_t getHeight() const override {
        return m_desc.Height;
    }

    DXGI_FORMAT getFormat() const {
        return m_desc.Format;
    }

    void copyTo(ID3D11Texture2D* texture) {
        m_ctx->CopySubresourceRegion(texture, 0, 0, 0, 0, m_texture.Get(), 0, nullptr);
    }

    void copyFrom(ID3D11Texture2D* texture) {
        m_ctx->CopySubresourceRegion(m_texture.Get(), 0, 0, 0, 0, texture, 0, nullptr);
    }

    void setData(std::span<uint8_t> data, uint32_t width, uint32_t height, uint32_t rowPitch) {
        int bpp = 1;

        D3D11_MAPPED_SUBRESOURCE mappedResource;
        auto* pStagingTexture = m_texture.Get();
        HR(m_ctx->Map(pStagingTexture, 0, D3D11_MAP_WRITE, 0, &mappedResource));

        // Assuming `data` is a pointer to your texture data.
        unsigned char* dataPtr = reinterpret_cast<unsigned char*>(mappedResource.pData);

        // Copy the data into the staging texture (row by row to account for row pitch).
        for (UINT y = 0; y < height; y++) {
            memcpy(dataPtr + y * mappedResource.RowPitch, data.data() + y * width * bpp,
                   width * bpp);
        }

        m_ctx->Unmap(pStagingTexture, 0);

        m_desc.Width = width;
        m_desc.Height = height;
        // TODO: Do not hardcode this!
        m_desc.Format = DXGI_FORMAT_R8_UNORM;
    }

  private:
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_ctx;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
    D3D11_TEXTURE2D_DESC m_desc;
};

} // namespace D3D11