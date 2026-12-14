#include "state_manager.h"

#include "staging_buffer.h"
#include "staging_texture.h"

namespace D3D11 {

void StateManager::setBufferData(SetBufferDataCommand* cmd) {
    auto* pDevice = m_device;
    auto* pCtx = m_ctx;
    auto byteSize = cmd->data.size_bytes();
    auto stagingBuffer = std::make_unique<StagingBuffer>(pDevice, pCtx, byteSize);
    stagingBuffer->setData(cmd->data);

    auto* d3d11Buffer = cmd->buffer->as<Buffer>();
    stagingBuffer->copyTo(d3d11Buffer->getHandle());
}

void StateManager::setTextureData(SetTextureDataCommand* cmd) {
    auto* pDevice = m_device;
    auto* pCtx = m_ctx;
    auto byteSize = cmd->data.size_bytes();

    auto* d3d11Texture = cmd->texture->as<Texture2DBuffer>();
    auto width = d3d11Texture->getWidth();
    auto height = d3d11Texture->getHeight();
    auto stagingTexture = std::make_unique<StagingTexture>(
        pDevice, pCtx, width, height, /*DXGI_FORMAT_R8G8B8A8_UNORM*/ DXGI_FORMAT_R8_UNORM);
    stagingTexture->setData(cmd->data, width, height, width);

    stagingTexture->copyTo(d3d11Texture->getHandle());
}

std::unique_ptr<Texture2DBufferBase>
StateManager::loadTextureFromFile(LoadTextureFromFileCommand* cmd) {
    // TODO: Do this inside a staging texture pool

    auto* pDevice = m_device;
    auto* pCtx = m_ctx;

    return StagingTexture::loadFromFile(pDevice, pCtx, cmd->path);
}

void StateManager::generateMips(GenerateMipsCommand* cmd) {
    auto* d3d11Texture = cmd->texture->as<Texture2DBuffer>();
    auto* srv = d3d11Texture->getSRV();
    m_ctx->GenerateMips(srv);
}

void StateManager::copyTexture(CopyTextureCommand* cmd) {
    auto* d3d11Src = cmd->src->as<StagingTexture>();
    auto* d3d11Dst = cmd->dst->as<Texture2DBuffer>();

    m_ctx->CopySubresourceRegion(d3d11Dst->getHandle(), 0, 0, 0, 0, d3d11Src->getHandle(), 0,
                                 nullptr);
}

void StateManager::clearRenderTarget(ClearRenderTargetCommand* cmd) {
    auto* d3d11RenderTarget = cmd->renderTarget->as<RenderTarget>();

    for (auto& rtv : d3d11RenderTarget->getRenderTargetViews())
        m_ctx->ClearRenderTargetView(rtv, d3d11RenderTarget->getClearColor().data());

    if (d3d11RenderTarget->hasDepthStencilView())
        m_ctx->ClearDepthStencilView(d3d11RenderTarget->getDepthStencilView(),
                                     D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void StateManager::bindPipeline(BindPipelineCommand* cmd) {
    auto pipeline = m_gfxPipelineCache.get(cmd->key);
    m_current.vsShader = pipeline.pVertexShader->getVertexShader();
    m_current.psShader = pipeline.pPixelShader->getPixelShader();

    auto* pFixedPipeline = pipeline.pFixedPipeline;
    m_current.rasterizerState = pFixedPipeline->rasterizerState.Get();
    m_current.depthStencilState = pFixedPipeline->depthState.Get();
    m_current.blendState = pFixedPipeline->blendState.Get();
    m_current.inputLayout = pFixedPipeline->inputLayout.Get();
    m_current.topology = pFixedPipeline->topology;

    // TODO: support more than 1 sampler
    m_current.psSamplerState[0] = pFixedPipeline->samplerState.Get();
}

void StateManager::apply(const Resources& currentState) {
    // input assembly stage
    m_ctx->IASetInputLayout(currentState.inputLayout);
    m_ctx->IASetPrimitiveTopology(currentState.topology);
    m_ctx->IASetVertexBuffers(0, 1, currentState.vertexBuffers.data(), currentState.vStrides.data(),
                              currentState.vOffsets.data());
    m_ctx->IASetIndexBuffer(currentState.indexBuffer, DXGI_FORMAT_R32_UINT, currentState.iOffset);

    // vertex shader stage
    /**
     * @todo: fix constant buffer setup
     */
    m_ctx->VSSetConstantBuffers(0, 2, currentState.vsConstantBuffers.data());
    // m_ctx->VSSetShaderResources(0, 1, currentState.vsSrvs.data());
    // m_ctx->VSSetSamplers(0, 1, currentState.vsSamplerStates.data());
    m_ctx->VSSetShader(currentState.vsShader, nullptr, 0);

    // hull shader stage

    // tesselator stage

    // domain shader stage

    // geometry shader stage

    // Stream output stage

    // Rasterizer stage
    // pCtx->RSSetScissorRects();
    auto* rt = currentState.renderTarget;
    D3D11_VIEWPORT viewport;
    viewport.Width = static_cast<FLOAT>(rt->getWidth());
    viewport.Height = static_cast<FLOAT>(rt->getHeight());
    viewport.MaxDepth = 1.0f;
    viewport.MinDepth = 0.0f;
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    m_ctx->RSSetViewports(1, &viewport);
    m_ctx->RSSetState(currentState.rasterizerState);

    // pixel shader stage
    m_ctx->PSSetConstantBuffers(0, 1, currentState.psConstantBuffers.data());
    auto numSrvs = static_cast<UINT>(currentState.psSrvs.max_size());
    m_ctx->PSSetShaderResources(0, numSrvs, currentState.psSrvs.data());

    m_ctx->PSSetSamplers(0, static_cast<UINT>(currentState.psSamplerState.size()),
                         currentState.psSamplerState.data());
    m_ctx->PSSetShader(currentState.psShader, nullptr, 0);

    // output merger stage

    auto& rtvs = rt->getRenderTargetViews();
    auto* dsv = rt->getDepthStencilView();

    auto numRtvs = static_cast<UINT>(rtvs.size());
    if (rtvs.empty()) {
        ID3D11RenderTargetView* emptyRtv[1] = {0};
        m_ctx->OMSetRenderTargets(1, emptyRtv, dsv);
    } else {
        m_ctx->OMSetRenderTargets(numRtvs, rtvs.data(), dsv);
    }

    // TODO
    // m_ctx->OMSetRenderTargetsAndUnorderedAccessViews();
    m_ctx->OMSetDepthStencilState(currentState.depthStencilState, 0u);
    float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    m_ctx->OMSetBlendState(currentState.blendState, blendFactor, 0xFFFFFFFF);
}
} // namespace D3D11