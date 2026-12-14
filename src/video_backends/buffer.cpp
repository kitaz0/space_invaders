#include "buffer.h"
#include "err.h"

#include <iostream>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

static D3D11_BUFFER_DESC getBufferDesc(uint32_t bindFlags, uint32_t miscFlags,
                                       uint32_t cpuAccessFlags, USAGE usage, uint32_t byteWidth) {
    D3D11_USAGE d3d11Usages[] = {D3D11_USAGE_DEFAULT, D3D11_USAGE_IMMUTABLE, D3D11_USAGE_DYNAMIC,
                                 D3D11_USAGE_STAGING};

    D3D11_BUFFER_DESC d3d11BufferDesc;
    d3d11BufferDesc.ByteWidth = byteWidth;
    d3d11BufferDesc.Usage = d3d11Usages[usage];
    d3d11BufferDesc.CPUAccessFlags = cpuAccessFlags;
    d3d11BufferDesc.MiscFlags = miscFlags;
    d3d11BufferDesc.BindFlags = bindFlags;
    // TODO: Look if we need structured byte stride to be different from byte width
    d3d11BufferDesc.StructureByteStride = byteWidth;

    return d3d11BufferDesc;
}

std::unique_ptr<Buffer> Buffer::create(ID3D11Device* pDevice, uint32_t bindFlags,
                                       uint32_t miscFlags, uint32_t cpuAccessFlags, USAGE usage,
                                       uint32_t byteWidth) {
    D3D11_BUFFER_DESC d3d11BufferDesc =
        getBufferDesc(bindFlags, miscFlags, cpuAccessFlags, usage, byteWidth);

    auto buffer = std::make_unique<Buffer>();
    buffer->m_device = pDevice;
    buffer->m_bindFlags = bindFlags;
    buffer->m_miscFlags = miscFlags;
    buffer->m_cpuAccessFlags = cpuAccessFlags;
    buffer->m_usage = usage;
    buffer->m_byteWidth = byteWidth;
    HR(pDevice->CreateBuffer(&d3d11BufferDesc, nullptr, buffer->m_buffer.ReleaseAndGetAddressOf()));

    return buffer;
}

std::unique_ptr<Buffer> Buffer::createImmutable(ID3D11Device* pDevice, uint32_t bindFlags,
                                                uint32_t miscFlags,
                                                std::span<uint8_t> initialData) {

    auto cpuAccessFlags = CPU_ACCESS_NONE;
    auto usage = USAGE_IMMUTABLE;
    auto byteWidth = initialData.size_bytes();
    D3D11_BUFFER_DESC d3d11BufferDesc =
        getBufferDesc(bindFlags, miscFlags, cpuAccessFlags, usage, byteWidth);

    D3D11_SUBRESOURCE_DATA subData;
    subData.pSysMem = initialData.data();
    // subData.SysMemPitch = initialData.size_bytes();

    auto buffer = std::make_unique<Buffer>();
    buffer->m_device = pDevice;
    buffer->m_bindFlags = bindFlags;
    buffer->m_miscFlags = miscFlags;
    buffer->m_cpuAccessFlags = cpuAccessFlags;
    buffer->m_usage = usage;
    buffer->m_byteWidth = byteWidth;

    ComPtr<ID3D11Buffer> d3d11Buffer;
    HR(pDevice->CreateBuffer(&d3d11BufferDesc, &subData,
                             buffer->m_buffer.ReleaseAndGetAddressOf()));

    return buffer;
}

// auto StagingBufferPool::acquire(const StagingBufferDescriptor& desc) {
//     auto it = m_pool.lower_bound(desc);
//     auto that = shared_from_this();
//
//     auto deleter = [this](StagingBuffer* ptr) { deleteResource(ptr); };
//     while (it != m_pool.end()) {
//         auto& candidate = it->first;
//         if (matches(desc, candidate)) {
//             std::unique_ptr<StagingBuffer, decltype(deleter)> buffer(it->second.release(),
//             deleter);
//             // remove from the pool
//             m_pool.erase(it);
//             return buffer;
//         }
//
//         it++;
//     }
//
//     // Create D3D11 Buffer
//     D3D11_USAGE d3d11Usages[] = {D3D11_USAGE_DEFAULT, D3D11_USAGE_IMMUTABLE, D3D11_USAGE_DYNAMIC,
//                                  D3D11_USAGE_STAGING};
//
//     D3D11_BUFFER_DESC d3d11Desc;
//     d3d11Desc.ByteWidth = desc.byteWidth;
//     d3d11Desc.Usage = d3d11Usages[desc.usage];
//     d3d11Desc.BindFlags = desc.bindFlags;
//     d3d11Desc.CPUAccessFlags = desc.cpuAccessFlags;
//     d3d11Desc.MiscFlags = desc.miscFlags;
//     d3d11Desc.StructureByteStride = desc.structureByteStride;
//
//     ComPtr<ID3D11Buffer> d3d11Buffer;
//     HR(m_device->CreateBuffer(&d3d11Desc, nullptr, d3d11Buffer.ReleaseAndGetAddressOf()));
//
//     return std::unique_ptr<StagingBuffer, decltype(deleter)>(
//         new StagingBuffer(that, desc, d3d11Buffer), deleter);
// }
//
// void StagingBufferPool::add(StagingBuffer* buffer) {
//     auto& desc = buffer->descriptor;
//     auto result = m_pool.emplace(desc, std::unique_ptr<StagingBuffer>(buffer));
// }
//
// void StagingBufferPool::deleteResource(StagingBuffer* ptr) {
//     auto pool = ptr->pool.lock();
//     if (pool) {
//         std::cout << "add resource" << std::endl;
//         pool->add(ptr);
//     } else {
//         std::cout << "delete" << std::endl;
//         delete ptr;
//     }
// }
//
// bool StagingBufferPool::matches(const StagingBufferDescriptor& requirement,
//                                 const StagingBufferDescriptor& candidate) {
//     if (candidate.byteWidth < requirement.byteWidth)
//         return false;
//
//     if (candidate.usage != requirement.usage)
//         return false;
//
//     if (candidate.bindFlags != requirement.bindFlags)
//         return false;
//
//     if (candidate.cpuAccessFlags != requirement.cpuAccessFlags)
//         return false;
//
//     if (candidate.miscFlags != requirement.miscFlags)
//         return false;
//
//     if (candidate.structureByteStride < requirement.structureByteStride)
//         return false;
//
//     return true;
// }

} // namespace D3D11