#pragma once

#include "buffer.h"
#include "graphics_pipeline_cache.h"
#include "render_target.h"
#include "renderer_command.h"

#include <d3d11.h>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_dx11.h>

#include <array>

namespace D3D11 {

struct Resources {
    // input assembly stage
    D3D11_PRIMITIVE_TOPOLOGY topology;
    std::array<UINT, 32> vStrides;
    std::array<UINT, 32> vOffsets;
    UINT iOffset;
    ID3D11InputLayout* inputLayout;

    // vertex shader stage
    std::array<ID3D11Buffer*, 32> vertexBuffers;
    ID3D11Buffer* indexBuffer;
    std::array<ID3D11Buffer*, 15> vsConstantBuffers;
    std::array<ID3D11ShaderResourceView*, 128> vsSrvs;
    std::array<ID3D11SamplerState*, 16> vsSamplerStates;
    ID3D11VertexShader* vsShader;

    // hull shader stage

    // tesselator stage

    // domain shader stage

    // geometry shader stage

    // stream output stage

    // rasterizer stage
    // D3D11_VIEWPORT viewport; // covered by render target
    ID3D11RasterizerState* rasterizerState;

    // fragment shader stage
    std::array<ID3D11Buffer*, 15> psConstantBuffers;
    std::array<ID3D11ShaderResourceView*, 128> psSrvs;
    std::array<ID3D11SamplerState*, 16> psSamplerState;
    ID3D11PixelShader* psShader;

    // output merger state
    // std::array<ID3D11RenderTargetView*, 8> rtvs; // covered by render target
    // ID3D11DepthStencilView* dsv; // covered by render target
    std::array<float, 4> blendFactor;
    ID3D11DepthStencilState* depthStencilState;
    ID3D11BlendState* blendState;

    RenderTarget* renderTarget;
};

class StateManager : public RendererBase {
  public:
    StateManager(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx)
        : m_device(pDevice), m_ctx(pCtx), m_current(), m_gfxPipelineCache(pDevice) {}

    virtual void setBufferData(SetBufferDataCommand* cmd) override;
    virtual void setTextureData(SetTextureDataCommand* cmd) override;
    virtual std::unique_ptr<Texture2DBufferBase>
    loadTextureFromFile(LoadTextureFromFileCommand* cmd) override;
    virtual void generateMips(GenerateMipsCommand* cmd) override;
    virtual void copyTexture(CopyTextureCommand* cmd) override;

    virtual void clearRenderTarget(ClearRenderTargetCommand* cmd) override;

    virtual void bindVertexBuffers(BindVertexBuffersCommand* cmd) override {
        std::array<ID3D11Buffer*, 32> tmp;
        for (auto i = 0; i < cmd->vertexBuffers.size(); i++) {
            if (cmd->vertexBuffers[i]) {
                tmp[i] = cmd->vertexBuffers[i]->as<Buffer>()->getHandle();
            }
        }

        m_current.vertexBuffers = tmp;
        m_current.vStrides = cmd->strides;
        m_current.vOffsets = cmd->offsets;
    }

    virtual void bindIndexBuffer(BindIndexBufferCommand* cmd) override {
        m_current.indexBuffer = cmd->indexBuffer->as<Buffer>()->getHandle();
        m_current.iOffset = cmd->offset;
    }

    virtual void bindRenderTarget(BindRenderTargetCommand* cmd) override {
        auto* d3d11RenderTarget = cmd->renderTarget->as<RenderTarget>();

        if (!d3d11RenderTarget)
            return;

        m_current.renderTarget = d3d11RenderTarget;
    }

    virtual void bindPipeline(BindPipelineCommand* cmd) override;

    virtual void bindTexture(BindTextureCommand* cmd) override {
        m_current.psSrvs[cmd->slot] = cmd->texture->as<Texture2DBuffer>()->getSRV();
    }

    virtual void bindVSConstantBuffer(BindVSConstantBufferCommand* cmd) override {
        m_current.vsConstantBuffers[cmd->slot] = cmd->buffer->as<Buffer>()->getHandle();
    }

    virtual void bindPSConstantBuffer(BindPSConstantBufferCommand* cmd) override {
        m_current.psConstantBuffers[cmd->slot] = cmd->buffer->as<Buffer>()->getHandle();
    }

    void apply(const Resources& state);

    virtual void drawIndexed(DrawIndexedCommand* cmd) override {
        apply(m_current);
        m_ctx->DrawIndexed(cmd->numIndices, cmd->startIndexLocation, cmd->baseVertexLocation);
    }

    virtual void draw(DrawCommand* cmd) override {
        apply(m_current);
        m_ctx->Draw(cmd->vertexCount, cmd->startVertexLocation);
    }

    virtual void drawImGui(DrawImGuiCommand* cmd) override {
        ImGui_ImplDX11_RenderDrawData(cmd->drawData);
    }

  private:
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_ctx;

    GraphicsPipelineCache m_gfxPipelineCache;
    Resources m_current;
};

} // namespace D3D11