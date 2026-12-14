#include "staging_buffer.h"

using Microsoft::WRL::ComPtr;

namespace D3D11 {
StagingBuffer::StagingBuffer(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx, uint32_t byteWidth)
    : m_device(pDevice), m_ctx(pCtx), m_buffer(nullptr), m_desc() {
    m_desc.ByteWidth = byteWidth;
    m_desc.Usage = D3D11_USAGE_STAGING;
    m_desc.BindFlags = 0;
    m_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    m_desc.MiscFlags = 0;

    m_desc.StructureByteStride = byteWidth;
    HR(m_device->CreateBuffer(&m_desc, NULL, m_buffer.GetAddressOf()));
}

StagingBuffer::StagingBuffer(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx,
                             ComPtr<ID3D11Buffer> pBuffer)
    : m_device(pDevice), m_ctx(pCtx), m_buffer(pBuffer), m_desc() {
    pBuffer->GetDesc(&m_desc);
}
} // namespace D3D11