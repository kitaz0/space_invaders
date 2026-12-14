#include "graphics_pipeline_cache.h"

#include "err.h"

#include <d3d11.h>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

FixedPipeline* FixedPipelineCache::get(const FixedPipelineKey& key, ID3DBlob* vsByteCode) {
    auto it = m_fixedPipelineCache.find(key);
    if (it != m_fixedPipelineCache.end())
        return it->second.get();

    auto pipeline = std::make_unique<FixedPipeline>();
    pipeline->topology = get(key.topology);
    pipeline->inputLayout = get(key.vertexFormat, vsByteCode);
    pipeline->rasterizerState = get(key.rs);
    pipeline->blendState = get(key.bs);
    pipeline->depthState = get(key.ds);
    pipeline->samplerState = get(key.ss);

    auto result = m_fixedPipelineCache.emplace(key, std::move(pipeline));
    return result.first->second.get();
}

D3D11_PRIMITIVE_TOPOLOGY FixedPipelineCache::get(FIXED_PIPELINE_STATE_TOPOLOGY topology) {
    D3D11_PRIMITIVE_TOPOLOGY topologies[] = {D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST,
                                             D3D11_PRIMITIVE_TOPOLOGY_LINELIST};

    return topologies[topology];
}

ComPtr<ID3D11InputLayout> FixedPipelineCache::get(int vertexFormat, ID3DBlob* vsByteCode) {
    auto it = m_ilCache.find(vertexFormat);
    if (it != m_ilCache.end())
        return it->second;

    ComPtr<ID3D11InputLayout> inputLayout;
    auto desc = parseVertexFormat(vertexFormat);
    HR(m_device->CreateInputLayout(desc.data(), static_cast<UINT>(desc.size()),
                                   vsByteCode->GetBufferPointer(), vsByteCode->GetBufferSize(),
                                   inputLayout.ReleaseAndGetAddressOf()));

    m_ilCache.emplace(vertexFormat, inputLayout);
    return inputLayout;
}

ComPtr<ID3D11RasterizerState> FixedPipelineCache::get(RasterizerState state) {

    auto it = m_rsCache.find(state.hex);
    if (it != m_rsCache.end()) {
        return it->second;
    }

    // default settings
    D3D11_RASTERIZER_DESC rDesc;
    // rDesc.FillMode = D3D11_FILL_SOLID;
    // rDesc.CullMode = D3D11_CULL_BACK;
    // rDesc.FrontCounterClockwise = false;
    rDesc.DepthBias = 0;
    rDesc.DepthBiasClamp = 0.0f;
    rDesc.SlopeScaledDepthBias = 0.0f;
    rDesc.DepthClipEnable = true;
    rDesc.ScissorEnable = false;
    rDesc.MultisampleEnable = false;
    rDesc.AntialiasedLineEnable = false;

    D3D11_CULL_MODE cullModes[] = {D3D11_CULL_NONE, D3D11_CULL_FRONT, D3D11_CULL_BACK};
    rDesc.FillMode = state.fillMode ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;
    rDesc.CullMode = cullModes[state.cullMode];
    rDesc.FrontCounterClockwise = state.frontCcw;

    ComPtr<ID3D11RasterizerState> tmp;
    HR(m_device->CreateRasterizerState(&rDesc, tmp.ReleaseAndGetAddressOf()));

    m_rsCache.emplace(state.hex, tmp);

    return tmp;
}

ComPtr<ID3D11BlendState> FixedPipelineCache::get(BlendState state) {

    auto it = m_bsCache.find(state.hex);
    if (it != m_bsCache.end()) {
        return it->second;
    }

    // default settings
    D3D11_BLEND_DESC bDesc;
    bDesc.AlphaToCoverageEnable = false;
    bDesc.IndependentBlendEnable = false;

    // bDesc.RenderTarget[0].BlendEnable = false;

    // bDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    // bDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    // bDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;

    // bDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    // bDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    // bDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;

    // bDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    D3D11_BLEND blends[] = {D3D11_BLEND_ZERO,
                            D3D11_BLEND_ONE,
                            D3D11_BLEND_SRC_COLOR,
                            D3D11_BLEND_INV_SRC_COLOR,
                            D3D11_BLEND_SRC_ALPHA,
                            D3D11_BLEND_INV_SRC_ALPHA,
                            D3D11_BLEND_DEST_ALPHA,
                            D3D11_BLEND_INV_DEST_ALPHA,
                            D3D11_BLEND_DEST_COLOR,
                            D3D11_BLEND_INV_DEST_COLOR,
                            D3D11_BLEND_SRC_ALPHA_SAT,
                            D3D11_BLEND_BLEND_FACTOR,
                            D3D11_BLEND_INV_BLEND_FACTOR,
                            D3D11_BLEND_SRC1_COLOR,
                            D3D11_BLEND_INV_SRC1_COLOR,
                            D3D11_BLEND_SRC1_ALPHA,
                            D3D11_BLEND_INV_SRC1_ALPHA};

    D3D11_BLEND_OP ops[] = {D3D11_BLEND_OP_ADD, D3D11_BLEND_OP_SUBTRACT,
                            D3D11_BLEND_OP_REV_SUBTRACT, D3D11_BLEND_OP_MIN, D3D11_BLEND_OP_MAX};

    bDesc.RenderTarget[0].BlendEnable = state.blendEnable;

    bDesc.RenderTarget[0].SrcBlend = blends[state.srcBlend];
    bDesc.RenderTarget[0].DestBlend = blends[state.destBlend];
    bDesc.RenderTarget[0].BlendOp = ops[state.blendOp];

    bDesc.RenderTarget[0].SrcBlendAlpha = blends[state.srcBlendAlpha];
    bDesc.RenderTarget[0].DestBlendAlpha = blends[state.destBlendAlpha];
    bDesc.RenderTarget[0].BlendOpAlpha = ops[state.blendOpAlpha];

    bDesc.RenderTarget[0].RenderTargetWriteMask = state.colorMask;

    ComPtr<ID3D11BlendState> tmp;
    HR(m_device->CreateBlendState(&bDesc, tmp.ReleaseAndGetAddressOf()));

    m_bsCache.emplace(state.hex, tmp);

    return tmp;
}

ComPtr<ID3D11DepthStencilState> FixedPipelineCache::get(DepthStencilState state) {

    auto it = m_dsCache.find(state.hex);
    if (it != m_dsCache.end()) {
        return it->second;
    }

    // default settings
    D3D11_DEPTH_STENCIL_DESC dDesc;
    // dDesc.DepthEnable = true;
    // dDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    // dDesc.DepthFunc = D3D11_COMPARISON_LESS;
    // dDesc.StencilEnable = false;
    // dDesc.StencilReadMask = D3D11_DEFAULT_STENCIL_READ_MASK;
    // dDesc.StencilWriteMask = D3D11_DEFAULT_STENCIL_WRITE_MASK;

    // dDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

    // dDesc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    // dDesc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

    D3D11_STENCIL_OP ops[] = {D3D11_STENCIL_OP_KEEP,     D3D11_STENCIL_OP_ZERO,
                              D3D11_STENCIL_OP_REPLACE,  D3D11_STENCIL_OP_INCR_SAT,
                              D3D11_STENCIL_OP_DECR_SAT, D3D11_STENCIL_OP_INVERT,
                              D3D11_STENCIL_OP_INCR,     D3D11_STENCIL_OP_DECR};

    D3D11_COMPARISON_FUNC funcs[] = {D3D11_COMPARISON_NEVER,         D3D11_COMPARISON_LESS,
                                     D3D11_COMPARISON_EQUAL,         D3D11_COMPARISON_LESS_EQUAL,
                                     D3D11_COMPARISON_GREATER,       D3D11_COMPARISON_NOT_EQUAL,
                                     D3D11_COMPARISON_GREATER_EQUAL, D3D11_COMPARISON_ALWAYS};

    dDesc.DepthEnable = !state.depthEnable;
    dDesc.DepthWriteMask =
        state.depthWriteMask ? D3D11_DEPTH_WRITE_MASK_ZERO : D3D11_DEPTH_WRITE_MASK_ALL;
    dDesc.DepthFunc = funcs[state.depthFunc];
    dDesc.StencilEnable = state.stencilEnable;
    dDesc.StencilReadMask = state.stencilReadMask;
    dDesc.StencilWriteMask = state.stencilWriteMask;

    dDesc.FrontFace.StencilFailOp = ops[state.frontFaceStencilFailOp];
    dDesc.FrontFace.StencilDepthFailOp = ops[state.frontFaceStencilDepthFailOp];
    dDesc.FrontFace.StencilPassOp = ops[state.frontFaceStencilPassOp];
    dDesc.FrontFace.StencilFunc = funcs[state.frontFaceStencilFunc];

    dDesc.BackFace.StencilFailOp = ops[state.backFaceStencilFailOp];
    dDesc.BackFace.StencilDepthFailOp = ops[state.backFaceStencilDepthFailOp];
    dDesc.BackFace.StencilPassOp = ops[state.backFaceStencilPassOp];
    dDesc.BackFace.StencilFunc = funcs[state.backFaceStencilFunc];

    ComPtr<ID3D11DepthStencilState> tmp;
    HR(m_device->CreateDepthStencilState(&dDesc, tmp.ReleaseAndGetAddressOf()));

    m_dsCache.emplace(state.hex, tmp);

    return tmp;
}

ComPtr<ID3D11SamplerState> FixedPipelineCache::get(SamplerState state) {

    auto it = m_ssCache.find(state.hex);
    if (it != m_ssCache.end()) {
        return it->second;
    }

    // default settings
    D3D11_SAMPLER_DESC sDesc;
    // sDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    // sDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    // sDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    // sDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sDesc.MinLOD = -D3D11_FLOAT32_MAX;
    sDesc.MaxLOD = D3D11_FLOAT32_MAX;
    sDesc.MipLODBias = 0.0f;
    sDesc.MaxAnisotropy = 1;
    // sDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sDesc.BorderColor[0] = 1.0f;
    sDesc.BorderColor[1] = 1.0f;
    sDesc.BorderColor[2] = 1.0f;
    sDesc.BorderColor[3] = 1.0f;

    D3D11_TEXTURE_ADDRESS_MODE addressModes[] = {
        D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_MIRROR, D3D11_TEXTURE_ADDRESS_CLAMP,
        D3D11_TEXTURE_ADDRESS_BORDER, D3D11_TEXTURE_ADDRESS_MIRROR_ONCE};

    D3D11_FILTER filters[] = {D3D11_FILTER_MIN_MAG_MIP_POINT,
                              D3D11_FILTER_MIN_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MIN_POINT_MAG_MIP_LINEAR,
                              D3D11_FILTER_MIN_LINEAR_MAG_MIP_POINT,
                              D3D11_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MIN_MAG_MIP_LINEAR,
                              D3D11_FILTER_ANISOTROPIC,
                              D3D11_FILTER_COMPARISON_MIN_MAG_MIP_POINT,
                              D3D11_FILTER_COMPARISON_MIN_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_COMPARISON_MIN_POINT_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_COMPARISON_MIN_POINT_MAG_MIP_LINEAR,
                              D3D11_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT,
                              D3D11_FILTER_COMPARISON_MIN_LINEAR_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR,
                              D3D11_FILTER_COMPARISON_ANISOTROPIC,
                              D3D11_FILTER_MINIMUM_MIN_MAG_MIP_POINT,
                              D3D11_FILTER_MINIMUM_MIN_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MINIMUM_MIN_POINT_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MINIMUM_MIN_POINT_MAG_MIP_LINEAR,
                              D3D11_FILTER_MINIMUM_MIN_LINEAR_MAG_MIP_POINT,
                              D3D11_FILTER_MINIMUM_MIN_LINEAR_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MINIMUM_MIN_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MINIMUM_MIN_MAG_MIP_LINEAR,
                              D3D11_FILTER_MINIMUM_ANISOTROPIC,
                              D3D11_FILTER_MAXIMUM_MIN_MAG_MIP_POINT,
                              D3D11_FILTER_MAXIMUM_MIN_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MAXIMUM_MIN_POINT_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MAXIMUM_MIN_POINT_MAG_MIP_LINEAR,
                              D3D11_FILTER_MAXIMUM_MIN_LINEAR_MAG_MIP_POINT,
                              D3D11_FILTER_MAXIMUM_MIN_LINEAR_MAG_POINT_MIP_LINEAR,
                              D3D11_FILTER_MAXIMUM_MIN_MAG_LINEAR_MIP_POINT,
                              D3D11_FILTER_MAXIMUM_MIN_MAG_MIP_LINEAR,
                              D3D11_FILTER_MAXIMUM_ANISOTROPIC};

    D3D11_COMPARISON_FUNC funcs[] = {D3D11_COMPARISON_NEVER,         D3D11_COMPARISON_LESS,
                                     D3D11_COMPARISON_EQUAL,         D3D11_COMPARISON_LESS_EQUAL,
                                     D3D11_COMPARISON_GREATER,       D3D11_COMPARISON_NOT_EQUAL,
                                     D3D11_COMPARISON_GREATER_EQUAL, D3D11_COMPARISON_ALWAYS};

    sDesc.AddressU = addressModes[state.addressU];
    sDesc.AddressV = addressModes[state.addressV];
    sDesc.AddressW = addressModes[state.addressW];
    sDesc.Filter = filters[state.filter];
    sDesc.ComparisonFunc = funcs[state.comparisonFunc];

    ComPtr<ID3D11SamplerState> tmp;
    HR(m_device->CreateSamplerState(&sDesc, tmp.ReleaseAndGetAddressOf()));

    m_ssCache.emplace(state.hex, tmp);

    return tmp;
}

std::vector<D3D11_INPUT_ELEMENT_DESC> FixedPipelineCache::parseVertexFormat(int vertexFormat) {
    std::vector<D3D11_INPUT_ELEMENT_DESC> result;

    DXGI_FORMAT format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    const unsigned int offsetValue = 4 * sizeof(float);
    unsigned int currentOffset = 0;
    unsigned int positionIndex = 0;

    // always create POSITION0
    result.emplace_back("POSITION", positionIndex, format, 0, currentOffset,
                        D3D11_INPUT_PER_VERTEX_DATA, 0);
    currentOffset += offsetValue;
    positionIndex++;

    for (uint16_t i = 0u; i < 3u; ++i) {

        auto mask = vertexFormat & (1 << i);
        if (mask) {
            result.emplace_back("POSITION", positionIndex, format, 0, currentOffset,
                                D3D11_INPUT_PER_VERTEX_DATA, 0);
            currentOffset += offsetValue;
        }
        positionIndex++;
    }

    if (vertexFormat & HAS_NORMAL0) {
        result.emplace_back("NORMAL", 0, format, 0, currentOffset, D3D11_INPUT_PER_VERTEX_DATA, 0);
        currentOffset += offsetValue;
    }

    if (vertexFormat & HAS_BINORMAL0) {
        result.emplace_back("BINORMAL", 0, format, 0, currentOffset, D3D11_INPUT_PER_VERTEX_DATA,
                            0);
        currentOffset += offsetValue;
    }

    if (vertexFormat & HAS_TANGENT0) {
        result.emplace_back("TANGENT", 0, format, 0, currentOffset, D3D11_INPUT_PER_VERTEX_DATA, 0);
        currentOffset += offsetValue;
    }

    unsigned int colorIndex = 0u;
    for (uint16_t i = 6u; i < 8u; ++i) {

        auto mask = vertexFormat & (1 << i);
        if (mask) {
            result.emplace_back("COLOR", colorIndex, format, 0, currentOffset,
                                D3D11_INPUT_PER_VERTEX_DATA, 0);
            currentOffset += offsetValue;
        }
        colorIndex++;
    }

    unsigned int texCoordIndex = 0u;
    for (uint16_t i = 8u; i < 16u; ++i) {

        auto mask = vertexFormat & (1 << i);
        if (mask) {
            result.emplace_back("TEXCOORD", texCoordIndex, format, 0, currentOffset,
                                D3D11_INPUT_PER_VERTEX_DATA, 0);
            currentOffset += offsetValue;
        }
        texCoordIndex++;
    }

    return result;
}

GraphicsPipeline GraphicsPipelineCache::get(GraphicsPipelineKey* key) {
    auto* pVertexShader = m_shaderCache.get(key->vertexShader);
    auto* pPixelShader = m_shaderCache.get(key->pixelShader);

    auto* vsBlob = pVertexShader->getByteCode();

    auto* pFixedPipeline = m_fixedPipelineCache.get(key->fixedPipelineKey, vsBlob);

    GraphicsPipeline pipeline = {.pVertexShader = pVertexShader,
                                 .pPixelShader = pPixelShader,
                                 .pFixedPipeline = pFixedPipeline};

    return pipeline;
}

} // namespace D3D11