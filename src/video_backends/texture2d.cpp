#include "texture2d.h"

namespace D3D11 {

Texture2DBuffer::Texture2DBuffer(ID3D11Device* pDevice, uint32_t width, uint32_t height,
                                 DXGI_FORMAT format, uint32_t bindFlags, bool generateMips)
    : m_device(pDevice), m_texture(nullptr), m_desc(), m_generateMips(generateMips) {
    m_desc.Width = static_cast<UINT>(width);
    m_desc.Height = static_cast<UINT>(height);
    m_desc.MipLevels = generateMips ? 0 : 1;
    m_desc.ArraySize = 1;
    m_desc.Format = format;
    m_desc.SampleDesc.Count = 1;
    m_desc.SampleDesc.Quality = 0;
    m_desc.Usage = D3D11_USAGE_DEFAULT;
    m_desc.BindFlags = bindFlags;
    m_desc.BindFlags |= generateMips ? D3D11_BIND_RENDER_TARGET : 0;
    m_desc.CPUAccessFlags = 0;
    m_desc.MiscFlags = generateMips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0;
    HR(m_device->CreateTexture2D(&m_desc, NULL, m_texture.GetAddressOf()));
}

Texture2DBuffer::Texture2DBuffer(ID3D11Device* pDevice, const D3D11_TEXTURE2D_DESC& desc)
    : m_device(pDevice), m_texture(nullptr), m_desc(desc), m_generateMips(m_desc.MipLevels != 1) {
    HR(m_device->CreateTexture2D(&m_desc, NULL, m_texture.GetAddressOf()));
}

Texture2DBuffer::Texture2DBuffer(ID3D11Device* pDevice, ComPtr<ID3D11Texture2D> pTexture)
    : m_device(pDevice), m_texture(pTexture), m_desc(), m_generateMips(false) {
    pTexture->GetDesc(&m_desc);
}

ID3D11ShaderResourceView* Texture2DBuffer::getSRV(D3D11_SHADER_RESOURCE_VIEW_DESC* pDesc) {
    if (pDesc) {
        auto key = TextureViewDescriptor(*pDesc);
        auto it = m_srvs.find(key);

        if (it == m_srvs.end()) {
            ComPtr<ID3D11ShaderResourceView> srv;
            HR(m_device->CreateShaderResourceView(m_texture.Get(), pDesc,
                                                  srv.ReleaseAndGetAddressOf()));

            m_srvs.emplace(key, srv);
            return srv.Get();
        }

        return it->second.Get();

    } else {
        if (!m_defaultSrv) {
            HR(m_device->CreateShaderResourceView(m_texture.Get(), 0,
                                                  m_defaultSrv.ReleaseAndGetAddressOf()));
        }

        return m_defaultSrv.Get();
    }
}

ID3D11DepthStencilView* Texture2DBuffer::getDSV(D3D11_DEPTH_STENCIL_VIEW_DESC* pDesc) {
    if (pDesc) {
        auto key = TextureViewDescriptor(*pDesc);
        auto it = m_dsvs.find(key);

        if (it == m_dsvs.end()) {
            ComPtr<ID3D11DepthStencilView> dsv;
            HR(m_device->CreateDepthStencilView(m_texture.Get(), pDesc,
                                                dsv.ReleaseAndGetAddressOf()));

            m_dsvs.emplace(key, dsv);
            return dsv.Get();
        }

        return it->second.Get();

    } else {
        if (!m_defaultDsv) {
            HR(m_device->CreateDepthStencilView(m_texture.Get(), 0,
                                                m_defaultDsv.ReleaseAndGetAddressOf()));
        }

        return m_defaultDsv.Get();
    }
}

ID3D11RenderTargetView* Texture2DBuffer::getRTV(D3D11_RENDER_TARGET_VIEW_DESC* pDesc) {
    if (pDesc) {
        auto key = TextureViewDescriptor(*pDesc);
        auto it = m_rtvs.find(key);

        if (it == m_rtvs.end()) {
            ComPtr<ID3D11RenderTargetView> rtv;
            HR(m_device->CreateRenderTargetView(m_texture.Get(), pDesc,
                                                rtv.ReleaseAndGetAddressOf()));

            m_rtvs.emplace(key, rtv);
            return rtv.Get();
        }

        return it->second.Get();

    } else {
        if (!m_defaultRtv) {
            HR(m_device->CreateRenderTargetView(m_texture.Get(), 0,
                                                m_defaultRtv.ReleaseAndGetAddressOf()));
        }

        return m_defaultRtv.Get();
    }
}

ID3D11UnorderedAccessView* Texture2DBuffer::getUAV(D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc) {
    if (pDesc) {
        auto key = TextureViewDescriptor(*pDesc);
        auto it = m_uavs.find(key);

        if (it == m_uavs.end()) {
            ComPtr<ID3D11UnorderedAccessView> uav;
            HR(m_device->CreateUnorderedAccessView(m_texture.Get(), pDesc,
                                                   uav.ReleaseAndGetAddressOf()));

            m_uavs.emplace(key, uav);
            return uav.Get();
        }

        return it->second.Get();

    } else {
        if (!m_defaultUav) {
            HR(m_device->CreateUnorderedAccessView(m_texture.Get(), 0,
                                                   m_defaultUav.ReleaseAndGetAddressOf()));
        }

        return m_defaultUav.Get();
    }
}

} // namespace D3D11