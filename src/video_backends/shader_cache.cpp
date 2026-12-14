#include "shader_cache.h"

#include "common/string_util.h"
#include "err.h"

#include <d3dcompiler.h>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

void Shader::createShaderFromFile(const std::filesystem::path& srcFile,
                                  const std::vector<Define>& defines) {
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(DEBUG) || defined(_DEBUG)
    flags |= D3DCOMPILE_DEBUG;
#endif
    std::vector<D3D_SHADER_MACRO> d3dDefines;
    d3dDefines.reserve(defines.size() + 2);
    for (const auto& define : defines) {
        d3dDefines.emplace_back(define.name.c_str(), define.value.c_str());
    }
    d3dDefines.emplace_back(D3D_SHADER_MACRO(NULL, NULL));

    auto srcFileW = Common::stringToWString(srcFile.string());

    ComPtr<ID3DBlob> errorBlob = nullptr;
    switch (m_stage) {
    case STAGE::VERTEX: {
        LPCSTR profile =
            (m_device->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0) ? "vs_5_0" : "vs_4_0";
        LPCSTR entryPoint = "vs_main";
        HR(D3DCompileFromFile(srcFileW.c_str(), d3dDefines.data(),
                              D3D_COMPILE_STANDARD_FILE_INCLUDE, entryPoint, profile, flags, 0,
                              m_byteCode.ReleaseAndGetAddressOf(),
                              errorBlob.ReleaseAndGetAddressOf()));
        break;
    }
    case STAGE::PIXEL: {
        LPCSTR profile =
            (m_device->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0) ? "ps_5_0" : "ps_4_0";
        LPCSTR entryPoint = "ps_main";
        HR(D3DCompileFromFile(srcFileW.c_str(), d3dDefines.data(),
                              D3D_COMPILE_STANDARD_FILE_INCLUDE, entryPoint, profile, flags, 0,
                              m_byteCode.ReleaseAndGetAddressOf(),
                              errorBlob.ReleaseAndGetAddressOf()));
        break;
    }
    case STAGE::COMPUTE: {
        LPCSTR profile =
            (m_device->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0) ? "cs_5_0" : "cs_4_0";
        LPCSTR entryPoint = "cs_main";
        HR(D3DCompileFromFile(srcFileW.c_str(), d3dDefines.data(),
                              D3D_COMPILE_STANDARD_FILE_INCLUDE, entryPoint, profile, flags, 0,
                              m_byteCode.ReleaseAndGetAddressOf(),
                              errorBlob.ReleaseAndGetAddressOf()));
        break;
    }
    default:
        break;
    } // switch (m_stage)

    if (errorBlob) {
        const char* errorMessage = static_cast<const char*>(errorBlob->GetBufferPointer());
        OutputDebugStringA(errorMessage);
    }

    createShaderFromByteCode();
}

void Shader::createShaderFromByteCode() {
    switch (m_stage) {
    case STAGE::VERTEX: {
        HR(m_device->CreateVertexShader(m_byteCode->GetBufferPointer(), m_byteCode->GetBufferSize(),
                                        nullptr, m_vertexShader.ReleaseAndGetAddressOf()));
        break;
    }
    case STAGE::PIXEL: {
        HR(m_device->CreatePixelShader(m_byteCode->GetBufferPointer(), m_byteCode->GetBufferSize(),
                                       nullptr, m_pixelShader.ReleaseAndGetAddressOf()));
        break;
    }
    case STAGE::COMPUTE: {
        HR(m_device->CreateComputeShader(m_byteCode->GetBufferPointer(),
                                         m_byteCode->GetBufferSize(), nullptr,
                                         m_computeShader.ReleaseAndGetAddressOf()));
        break;
    }
    default:
        break;
    } // switch (m_stage)
}

Shader* ShaderCache::get(const ShaderDescriptor& desc) {
    auto it = m_cache.find(desc);
    if (it != m_cache.end()) {
        return it->second.get();
    }

    auto shader = std::make_unique<Shader>(m_device, desc.stage);
    shader->createShaderFromFile(desc.path, desc.defines);

    auto result = m_cache.emplace(desc, std::move(shader));
    return result.first->second.get();
}

} // namespace D3D11