#pragma once

#include <memory>

struct SetBufferDataCommand;
struct SetTextureDataCommand;
struct LoadTextureFromFileCommand;
struct GenerateMipsCommand;
struct CopyTextureCommand;
struct ClearRenderTargetCommand;
struct BindVertexBuffersCommand;
struct BindIndexBufferCommand;
struct BindRenderTargetCommand;
struct BindPipelineCommand;
struct BindTextureCommand;
struct BindVSConstantBufferCommand;
struct BindPSConstantBufferCommand;
struct DrawCommand;
struct DrawIndexedCommand;
struct DrawImGuiCommand;

class Texture2DBufferBase;

class RendererBase {
  public:
    virtual ~RendererBase() = default;

    virtual void setBufferData(SetBufferDataCommand* cmd) = 0;
    virtual void setTextureData(SetTextureDataCommand* cmd) = 0;
    virtual std::unique_ptr<Texture2DBufferBase>
    loadTextureFromFile(LoadTextureFromFileCommand* cmd) = 0;
    virtual void generateMips(GenerateMipsCommand* cmd) = 0;
    virtual void copyTexture(CopyTextureCommand* cmd) = 0;

    virtual void clearRenderTarget(ClearRenderTargetCommand* cmd) = 0;

    virtual void bindVertexBuffers(BindVertexBuffersCommand* cmd) = 0;

    virtual void bindIndexBuffer(BindIndexBufferCommand* cmd) = 0;

    virtual void bindRenderTarget(BindRenderTargetCommand* cmd) = 0;

    virtual void bindPipeline(BindPipelineCommand* cmd) = 0;

    virtual void bindTexture(BindTextureCommand* cmd) = 0;

    virtual void bindVSConstantBuffer(BindVSConstantBufferCommand* cmd) = 0;

    virtual void bindPSConstantBuffer(BindPSConstantBufferCommand* cmd) = 0;

    virtual void drawIndexed(DrawIndexedCommand* cmd) = 0;

    virtual void draw(DrawCommand* cmd) = 0;

    virtual void drawImGui(DrawImGuiCommand* cmd) = 0;
};