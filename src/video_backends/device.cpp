#include "device.h"

#include "staging_buffer.h"
#include "staging_texture.h"

namespace D3D11 {

std::unique_ptr<RenderTargetBase> Device::createRenderTarget(uint32_t width, uint32_t height,
                                                             bool genDsv, bool genSrvRt,
                                                             bool genSrvDs) {
    return std::make_unique<RenderTarget>(m_device.Get(), width, height, genDsv, genSrvRt,
                                          genSrvDs);
}

std::unique_ptr<BufferBase> Device::createBuffer(uint32_t bindFlags, uint32_t miscFlags,
                                                 uint32_t cpuAccessFlags, USAGE usage,
                                                 uint32_t byteWidth) {
    return Buffer::create(m_device.Get(), bindFlags, miscFlags, cpuAccessFlags, usage, byteWidth);
}

// void Device::setBuffer(BufferBase* buffer, std::span<uint8_t> data) {
//     auto* pDevice = m_device.Get();
//     auto* pCtx = m_ctx.Get();
//     auto byteSize = data.size_bytes();
//     auto stagingBuffer = std::make_unique<StagingBuffer>(pDevice, pCtx, byteSize);
//     stagingBuffer->setData(data);
//
//     auto* d3d11Buffer = buffer->as<Buffer>();
//     stagingBuffer->copyTo(d3d11Buffer->getHandle());
// }

std::unique_ptr<BufferBase> Device::createImmutableBuffer(uint32_t bindFlags, uint32_t miscFlags,
                                                          std::span<uint8_t> initialData) {
    return Buffer::createImmutable(m_device.Get(), bindFlags, miscFlags, initialData);
}

std::unique_ptr<Texture2DBufferBase> Device::createTexture(uint32_t width, uint32_t height,
                                                           bool generateMips) {
    auto* pDevice = m_device.Get();
    // auto format = DXGI_FORMAT_R8G8B8A8_UNORM;
    auto format = DXGI_FORMAT_R8_UNORM;
    return std::make_unique<Texture2DBuffer>(pDevice, width, height, format,
                                             D3D11_BIND_SHADER_RESOURCE, generateMips);
}

} // namespace D3D11