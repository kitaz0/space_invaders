#include "render_target.h"

namespace D3D11 {
RenderTarget::RenderTarget(ID3D11Device* pDevice, uint32_t width, uint32_t height, bool genDsv,
                           bool genSrvRt, bool genSrvDs)
    : m_device(pDevice), m_dsv(nullptr), m_dsSrv(nullptr),
      RenderTargetBase(width, height, genDsv, genSrvRt, genSrvDs) {

    if (genDsv) {
        createDsv();
    }
}

void RenderTarget::addAttachment() {
    std::unique_ptr<Texture2DBuffer> texture =
        createTexture2D(DXGI_FORMAT_R8G8B8A8_UNORM,
                        m_genSrvRt ? D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE
                                   : D3D11_BIND_RENDER_TARGET);
    addAttachment(std::move(texture));
}

void RenderTarget::addAttachment(std::unique_ptr<Texture2DBufferBase>&& textureBuffer) {
    ComPtr<ID3D11RenderTargetView> tmpRtv;

    // cast to d3d11 specific impl
    auto* pTex = textureBuffer.release();
    auto tex = std::unique_ptr<Texture2DBuffer>(pTex->as<Texture2DBuffer>());

    // create render target view
    m_rtvs.push_back(tex->getRTV());

    // create shader resource view if requested
    if (m_genSrvRt) {
        m_srvs.push_back(tex->getSRV());
    }

    // store the texture instance
    m_textures.push_back(std::move(tex));
}

void RenderTarget::createDsv() {
    UINT bindflags = D3D11_BIND_DEPTH_STENCIL;
    auto format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    if (m_genSrvDs) {
        bindflags |= D3D11_BIND_SHADER_RESOURCE;

        // Use typeless format because the DSV is going to interpret
        // the bits as DXGI_FORMAT_D24_UNORM_S8_UINT, whereas the SRV is going to interpret
        // the bits as DXGI_FORMAT_R24_UNORM_X8_TYPELESS.
        format = DXGI_FORMAT_R24G8_TYPELESS;
    }

    std::unique_ptr<Texture2DBuffer> tmp = createTexture2D(format, bindflags);

    // create shader resource view of depth stencil buffer if requested
    if (m_genSrvDs) {
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
        srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        srvDesc.Texture2D.MostDetailedMip = 0;
        m_dsSrv = tmp->getSRV(&srvDesc);
    }

    // create depth stencil view
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc;
    dsvDesc.Flags = 0;
    dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;
    m_dsv = tmp->getDSV(&dsvDesc);

    // store texture instance so all created views will last
    m_textures.push_back(std::move(tmp));
}

} // namespace D3D11