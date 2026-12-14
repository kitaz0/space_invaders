#include "device_context.h"

// #include "staging_buffer.h"
// #include "staging_texture.h"

namespace D3D11 {

// void DeviceContext::setBufferData(BufferBase* buffer, std::span<uint8_t> data) {
//     auto* pDevice = m_device.Get();
//     auto* pCtx = m_ctx.Get();
//     auto byteSize = data.size_bytes();
//     auto stagingBuffer = std::make_unique<StagingBuffer>(pDevice, pCtx, byteSize);
//     stagingBuffer->setData(data);
//
//     auto* d3d11Buffer = buffer->as<Buffer>();
//     stagingBuffer->copyTo(d3d11Buffer->getHandle());
// }
//
// void DeviceContext::setTextureData(Texture2DBufferBase* texture, std::span<uint8_t> data) {
//     auto* pDevice = m_device.Get();
//     auto* pCtx = m_ctx.Get();
//     auto byteSize = data.size_bytes();
//
//     auto* d3d11Texture = texture->as<Texture2DBuffer>();
//     auto width = d3d11Texture->getWidth();
//     auto height = d3d11Texture->getHeight();
//     auto stagingTexture =
//         std::make_unique<StagingTexture>(pDevice, pCtx, width, height,
//         DXGI_FORMAT_R8G8B8A8_UNORM);
//     stagingTexture->setData(data, width, height, width);
//
//     stagingTexture->copyTo(d3d11Texture->getHandle());
// }
//
// std::unique_ptr<Texture2DBufferBase> DeviceContext::loadTextureFromFile(
//     const std::filesystem::path& path, bool generateMips) {
//     // TODO: Do this inside a staging texture pool
//
//     auto* pDevice = m_device.Get();
//     auto* pCtx = m_ctx.Get();
//
//     return StagingTexture::loadFromFile(pDevice, pCtx, path);
// }
//
// void DeviceContext::generateMips(Texture2DBufferBase* texture) {
//     auto* d3d11Texture = texture->as<Texture2DBuffer>();
//     auto* srv = d3d11Texture->getSRV();
//     m_ctx->GenerateMips(srv);
// }
//
// void DeviceContext::copyTexture(Texture2DBufferBase* src, Texture2DBufferBase* dst) {
//     auto* d3d11Src = src->as<StagingTexture>();
//     auto* d3d11Dst = dst->as<Texture2DBuffer>();
//
//     m_ctx->CopySubresourceRegion(d3d11Dst->getHandle(), 0, 0, 0, 0, d3d11Src->getHandle(), 0,
//                                  nullptr);
// }

} // namespace D3D11
