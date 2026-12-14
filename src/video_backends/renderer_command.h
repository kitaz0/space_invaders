#pragma once

#include "renderer_base.h"

#include <array>
#include <filesystem>
#include <span>

class BufferBase;
class Texture2DBufferBase;
class RenderTargetBase;
class GraphicsPipelineKey;
struct ImDrawData;

class RendererCommand {
  public:
    virtual ~RendererCommand() = default;

    virtual void execute(RendererBase* renderer) = 0;
};

struct SetBufferDataCommand : public RendererCommand {
    BufferBase* buffer;
    std::span<uint8_t> data;

    virtual void execute(RendererBase* renderer) override {
        renderer->setBufferData(this);
    }
};

struct SetTextureDataCommand : public RendererCommand {
    Texture2DBufferBase* texture;
    std::span<uint8_t> data;

    virtual void execute(RendererBase* renderer) override {
        renderer->setTextureData(this);
    }
};

struct LoadTextureFromFileCommand : public RendererCommand {
    std::filesystem::path path;
    bool generateMips;

    virtual void execute(RendererBase* renderer) override {
        renderer->loadTextureFromFile(this);
    }
};

struct GenerateMipsCommand : public RendererCommand {
    Texture2DBufferBase* texture;

    virtual void execute(RendererBase* renderer) override {
        renderer->generateMips(this);
    }
};

struct CopyTextureCommand : public RendererCommand {
    Texture2DBufferBase* src;
    Texture2DBufferBase* dst;

    virtual void execute(RendererBase* renderer) override {
        renderer->copyTexture(this);
    }
};

struct ClearRenderTargetCommand : public RendererCommand {
    RenderTargetBase* renderTarget;

    virtual void execute(RendererBase* renderer) override {
        renderer->clearRenderTarget(this);
    }
};

struct BindVertexBuffersCommand : public RendererCommand {
    std::array<BufferBase*, 32> vertexBuffers;
    std::array<uint32_t, 32> strides;
    std::array<uint32_t, 32> offsets;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindVertexBuffers(this);
    }
};

struct BindIndexBufferCommand : public RendererCommand {
    BufferBase* indexBuffer;
    uint32_t offset;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindIndexBuffer(this);
    }
};

struct BindRenderTargetCommand : public RendererCommand {
    RenderTargetBase* renderTarget;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindRenderTarget(this);
    }
};

struct BindPipelineCommand : public RendererCommand {
    GraphicsPipelineKey* key;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindPipeline(this);
    }
};

struct BindTextureCommand : public RendererCommand {
    uint32_t slot;
    Texture2DBufferBase* texture;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindTexture(this);
    }
};

struct BindVSConstantBufferCommand : public RendererCommand {
    uint32_t slot;
    BufferBase* buffer;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindVSConstantBuffer(this);
    }
};

struct BindPSConstantBufferCommand : public RendererCommand {
    uint32_t slot;
    BufferBase* buffer;

    virtual void execute(RendererBase* renderer) override {
        renderer->bindPSConstantBuffer(this);
    }
};

struct DrawCommand : public RendererCommand {
    uint32_t vertexCount;
    uint32_t startVertexLocation = 0;

    virtual void execute(RendererBase* renderer) override {
        renderer->draw(this);
    }
};

struct DrawIndexedCommand : public RendererCommand {
    uint32_t numIndices;
    uint32_t startIndexLocation;
    uint32_t baseVertexLocation = 0;

    virtual void execute(RendererBase* renderer) override {
        renderer->drawIndexed(this);
    }
};

struct DrawImGuiCommand : public RendererCommand {
    ImDrawData* drawData;

    virtual void execute(RendererBase* renderer) override {
        renderer->drawImGui(this);
    }
};