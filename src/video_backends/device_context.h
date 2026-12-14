#pragma once

#include "state_manager.h"

#include <d3d11.h>
#include <imgui/imgui.h>
#include <wrl/client.h>

#include <array>
#include <memory>
#include <vector>

class BufferBase;
class Texture2DBufferBase;
class RenderTargetBase;

class DeviceContextBase {
  public:
    virtual ~DeviceContextBase() = default;

    virtual void setBufferData(BufferBase* buffer, std::span<uint8_t> data) = 0;
    virtual void setTextureData(Texture2DBufferBase* texture, std::span<uint8_t> data) = 0;
    virtual std::unique_ptr<Texture2DBufferBase>
    loadTextureFromFile(const std::filesystem::path& path, bool generateMips) = 0;
    virtual void generateMips(Texture2DBufferBase* texture) = 0;
    virtual void copyTexture(Texture2DBufferBase* src, Texture2DBufferBase* dst) = 0;

    virtual void clearRenderTarget(RenderTargetBase* const renderTarget) = 0;

    virtual void bindVertexBuffers(const std::array<BufferBase*, 32>& vertexBuffers,
                                   const std::array<uint32_t, 32>& strides,
                                   const std::array<uint32_t, 32>& offsets) = 0;

    virtual void bindIndexBuffer(BufferBase* indexBuffer, uint32_t offset) = 0;

    virtual void bindRenderTarget(RenderTargetBase* renderTarget) = 0;

    virtual void bindPipeline(GraphicsPipelineKey* key) = 0;

    virtual void bindTexture(uint32_t slot, Texture2DBufferBase* texture) = 0;

    virtual void bindVSConstantBuffer(uint32_t slot, BufferBase* buffer) = 0;

    virtual void bindPSConstantBuffer(uint32_t slot, BufferBase* buffer) = 0;

    virtual void drawIndexed(uint32_t numIndices, uint32_t startIndexLocation,
                             uint32_t baseVertexLocation = 0) = 0;

    virtual void draw(uint32_t vertexCount, uint32_t startVertexLocation = 0) = 0;

    virtual void drawImGui(ImDrawData* pDrawData) = 0;

    virtual void flush() = 0;
};

namespace D3D11 {

constexpr size_t numBuffers = 2;

class DeviceContext : public DeviceContextBase {
  public:
    DeviceContext(Microsoft::WRL::ComPtr<ID3D11Device> device,
                  Microsoft::WRL::ComPtr<ID3D11DeviceContext> ctx)
        : m_device(device), m_ctx(ctx), m_stateManager(device.Get(), ctx.Get()), m_writeIndex(0) {}

    // ID3D11DeviceContext* getHandle() const {
    //     return m_ctx.Get();
    // }

    virtual void setBufferData(BufferBase* buffer, std::span<uint8_t> data) override {
        auto cmd = std::make_unique<SetBufferDataCommand>();
        cmd->buffer = buffer;
        cmd->data = data;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.setBufferData(cmd.get());
    }

    virtual void setTextureData(Texture2DBufferBase* texture, std::span<uint8_t> data) override {
        auto cmd = std::make_unique<SetTextureDataCommand>();
        cmd->texture = texture;
        cmd->data = data;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.setTextureData(cmd.get());
    }

    virtual std::unique_ptr<Texture2DBufferBase>
    loadTextureFromFile(const std::filesystem::path& path, bool generateMips) override {
        auto cmd = std::make_unique<LoadTextureFromFileCommand>();
        cmd->path = path;
        cmd->generateMips = generateMips;

        // TODO: maybe move to device ...
        // m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        return m_stateManager.loadTextureFromFile(cmd.get());
        // return nullptr;
    }

    virtual void generateMips(Texture2DBufferBase* texture) override {
        auto cmd = std::make_unique<GenerateMipsCommand>();
        cmd->texture = texture;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.generateMips(cmd.get());
    }

    virtual void copyTexture(Texture2DBufferBase* src, Texture2DBufferBase* dst) override {
        auto cmd = std::make_unique<CopyTextureCommand>();
        cmd->src = src;
        cmd->dst = dst;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.copyTexture(cmd.get());
    }

    virtual void clearRenderTarget(RenderTargetBase* const renderTarget) override {
        auto cmd = std::make_unique<ClearRenderTargetCommand>();
        cmd->renderTarget = renderTarget;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.clearRenderTarget(cmd.get());
    }

    virtual void bindVertexBuffers(const std::array<BufferBase*, 32>& vertexBuffers,
                                   const std::array<uint32_t, 32>& strides,
                                   const std::array<uint32_t, 32>& offsets) override {

        auto cmd = std::make_unique<BindVertexBuffersCommand>();
        cmd->vertexBuffers = vertexBuffers;
        cmd->strides = strides;
        cmd->offsets = offsets;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindVertexBuffers(cmd.get());
    }

    virtual void bindIndexBuffer(BufferBase* indexBuffer, uint32_t offset) override {
        auto cmd = std::make_unique<BindIndexBufferCommand>();
        cmd->indexBuffer = indexBuffer;
        cmd->offset = offset;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindIndexBuffer(cmd.get());
    }

    virtual void bindRenderTarget(RenderTargetBase* renderTarget) override {
        auto cmd = std::make_unique<BindRenderTargetCommand>();
        cmd->renderTarget = renderTarget;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindRenderTarget(cmd.get());
    }

    virtual void bindPipeline(GraphicsPipelineKey* key) override {
        auto cmd = std::make_unique<BindPipelineCommand>();
        cmd->key = key;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindPipeline(cmd.get());
    }

    virtual void bindTexture(uint32_t slot, Texture2DBufferBase* texture) override {
        auto cmd = std::make_unique<BindTextureCommand>();
        cmd->texture = texture;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindTexture(cmd.get());
    }

    virtual void bindVSConstantBuffer(uint32_t slot, BufferBase* buffer) override {
        auto cmd = std::make_unique<BindVSConstantBufferCommand>();
        cmd->slot = slot;
        cmd->buffer = buffer;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindVSConstantBuffer(cmd.get());
    }

    virtual void bindPSConstantBuffer(uint32_t slot, BufferBase* buffer) override {
        auto cmd = std::make_unique<BindPSConstantBufferCommand>();
        cmd->slot = slot;
        cmd->buffer = buffer;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.bindPSConstantBuffer(cmd.get());
    }

    virtual void drawIndexed(uint32_t numIndices, uint32_t startIndexLocation = 0,
                             uint32_t baseVertexLocation = 0) override {
        auto cmd = std::make_unique<DrawIndexedCommand>();
        cmd->numIndices = numIndices;
        cmd->startIndexLocation = startIndexLocation;
        cmd->baseVertexLocation = baseVertexLocation;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.drawIndexed(cmd.get());
    }

    virtual void draw(uint32_t vertexCount, uint32_t startVertexLocation = 0) override {
        auto cmd = std::make_unique<DrawCommand>();
        cmd->vertexCount = vertexCount;
        cmd->startVertexLocation = startVertexLocation;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
        // m_stateManager.draw(cmd.get());
    }

    virtual void drawImGui(ImDrawData* pDrawData) override {
        auto cmd = std::make_unique<DrawImGuiCommand>();
        cmd->drawData = pDrawData;
        m_commandBuffer[m_writeIndex].push_back(std::move(cmd));
    }

    virtual void flush() override {
        for (auto& cmd : m_commandBuffer[m_writeIndex]) {
            cmd->execute(&m_stateManager);
        }
        // swap
        m_writeIndex = (m_writeIndex + 1) % numBuffers;
        // clear the next command buffer
        m_commandBuffer[m_writeIndex].clear();
    }

  private:
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_ctx;
    StateManager m_stateManager;

    // double buffered
    std::array<std::vector<std::unique_ptr<RendererCommand>>, numBuffers> m_commandBuffer;
    size_t m_writeIndex;
}; // namespace D3D11

} // namespace D3D11