#pragma once

#include "common/log.h"
#include "err.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <cstdint>
#include <memory>
#include <span>

namespace D3D11 {

class StagingBuffer {
  public:
    StagingBuffer(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx, uint32_t byteWidth);

    StagingBuffer(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx,
                  Microsoft::WRL::ComPtr<ID3D11Buffer> pBuffer);

    ID3D11Buffer* getHandle() const {
        return m_buffer.Get();
    }

    uint32_t getByteWidth() const {
        return m_desc.ByteWidth;
    }

    void copyTo(ID3D11Buffer* buffer) {
        m_ctx->CopySubresourceRegion(buffer, 0, 0, 0, 0, m_buffer.Get(), 0, nullptr);
    }

    void copyFrom(ID3D11Buffer* buffer) {
        m_ctx->CopySubresourceRegion(m_buffer.Get(), 0, 0, 0, 0, buffer, 0, nullptr);
    }

    void setData(std::span<uint8_t> data) {
        D3D11_MAPPED_SUBRESOURCE mappedResource;
        auto* pStagingBuffer = m_buffer.Get();
        HR(m_ctx->Map(pStagingBuffer, 0, D3D11_MAP_WRITE, 0, &mappedResource));

        uint8_t* dataPtr = reinterpret_cast<uint8_t*>(mappedResource.pData);
        auto byteSize = data.size_bytes();
        memcpy(dataPtr, data.data(), byteSize);

        m_ctx->Unmap(pStagingBuffer, 0);

        m_desc.ByteWidth = byteSize;
    }

  private:
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_ctx;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_buffer;
    D3D11_BUFFER_DESC m_desc;
};

} // namespace D3D11