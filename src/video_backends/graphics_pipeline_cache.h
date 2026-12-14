#pragma once

#include "common/hash.h"
#include "err.h"

#include "fixed_pipeline_state.h"
#include "shader_cache.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

struct FixedPipelineKey {
    int vertexFormat;
    FIXED_PIPELINE_STATE_TOPOLOGY topology;
    RasterizerState rs;
    BlendState bs;
    DepthStencilState ds;
    SamplerState ss;

    size_t hash;

    FixedPipelineKey() = default;
    FixedPipelineKey(int _vertexFormat, FIXED_PIPELINE_STATE_TOPOLOGY _topology,
                     RasterizerState _rs, BlendState _bs, DepthStencilState _ds, SamplerState _ss)
        : vertexFormat(_vertexFormat), topology(_topology), rs(_rs), bs(_bs), ds(_ds), ss(_ss),
          hash(0) {
        calculateHash();
    }

    void calculateHash() {
        hash = 0;
        Common::hash_combine(hash, vertexFormat);
        Common::hash_combine(hash, topology);
        Common::hash_combine(hash, rs.hex);
        Common::hash_combine(hash, bs.hex);
        Common::hash_combine(hash, ds.hex);
        Common::hash_combine(hash, ss.hex);
    }

    bool operator==(const FixedPipelineKey& key) const {
        return hash == key.hash;
    }

    struct Hash {
        size_t operator()(const FixedPipelineKey& key) const {
            return key.hash;
        }
    };
};

struct GraphicsPipelineDescriptor {
    ShaderDescriptor vertexShader;
    ShaderDescriptor pixelShader;
    FixedPipelineKey fixedPipelineKey;
};

struct GraphicsPipelineKey {
    ShaderDescriptor vertexShader;
    ShaderDescriptor pixelShader;
    FixedPipelineKey fixedPipelineKey;

    GraphicsPipelineKey(const GraphicsPipelineDescriptor& desc)
        : vertexShader(desc.vertexShader), pixelShader(desc.pixelShader),
          fixedPipelineKey(desc.fixedPipelineKey) {
        vertexShader.calculateHash();
        pixelShader.calculateHash();
        fixedPipelineKey.calculateHash();
    }

    // size_t hash;

    // GraphicsPipelineKey(const ShaderDescriptor& _vertexShader, const ShaderDescriptor&
    // _pixelShader,
    //                     const FixedPipelineKey& _fixedPipelineKey)
    //     : vertexShader(_vertexShader), pixelShader(_pixelShader),
    //       fixedPipelineKey(_fixedPipelineKey), hash(0) {
    //     calculateHash();
    // }

    // void calculateHash() {
    //     vertexShader.calculateHash();
    //     pixelShader.calculateHash();
    //     fixedPipelineKey.calculateHash();
    //
    //     hash = 0;
    //     Common::hash_combine(hash, vertexShader.hash);
    //     Common::hash_combine(hash, pixelShader.hash);
    //     Common::hash_combine(hash, fixedPipelineKey.hash);
    // }

    // bool operator==(const GraphicsPipelineKey& key) const {
    //     return hash == key.hash;
    // }

    // struct Hash {
    //     size_t operator()(const GraphicsPipelineKey& key) const {
    //         return key.hash;
    //     }
    // };
};

namespace D3D11 {

struct FixedPipeline {
    D3D11_PRIMITIVE_TOPOLOGY topology;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;
};

class FixedPipelineCache {
  public:
    FixedPipelineCache(ID3D11Device* pDevice) : m_device(pDevice) {}

    [[nodiscard]] FixedPipeline* get(const FixedPipelineKey& key, ID3DBlob* vsByteCode);

    [[nodiscard]] D3D11_PRIMITIVE_TOPOLOGY get(FIXED_PIPELINE_STATE_TOPOLOGY topology);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D11InputLayout> get(int vertexFormat,
                                                                ID3DBlob* vsByteCode);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D11RasterizerState> get(RasterizerState state);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D11BlendState> get(BlendState state);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D11DepthStencilState> get(DepthStencilState state);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D11SamplerState> get(SamplerState state);

  private:
    std::vector<D3D11_INPUT_ELEMENT_DESC> parseVertexFormat(int vertexFormat);

  private:
    std::unordered_map<FixedPipelineKey, std::unique_ptr<FixedPipeline>, FixedPipelineKey::Hash>
        m_fixedPipelineCache;

    std::unordered_map<uint64_t, Microsoft::WRL::ComPtr<ID3D11InputLayout>> m_ilCache;
    std::unordered_map<uint32_t, Microsoft::WRL::ComPtr<ID3D11RasterizerState>> m_rsCache;
    std::unordered_map<uint32_t, Microsoft::WRL::ComPtr<ID3D11BlendState>> m_bsCache;
    std::unordered_map<uint64_t, Microsoft::WRL::ComPtr<ID3D11DepthStencilState>> m_dsCache;
    std::unordered_map<uint64_t, Microsoft::WRL::ComPtr<ID3D11SamplerState>> m_ssCache;

    ID3D11Device* m_device;
};

struct GraphicsPipeline {
    Shader* pVertexShader;
    Shader* pPixelShader;
    FixedPipeline* pFixedPipeline;
};

class GraphicsPipelineCache {
  public:
    GraphicsPipelineCache(ID3D11Device* pDevice)
        : m_shaderCache(pDevice), m_fixedPipelineCache(pDevice) {}

    [[nodiscard]] GraphicsPipeline get(GraphicsPipelineKey* key);

  private:
    // std::unordered_map<GraphicsPipelineKey, std::unique_ptr<GraphicsPipeline>,
    //                    GraphicsPipelineKey::Hash>
    //     m_graphicsPipelineCache;

    ShaderCache m_shaderCache;
    FixedPipelineCache m_fixedPipelineCache;
};

} // namespace D3D11