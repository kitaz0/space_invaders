#pragma once

#include "common/hash.h"

#include <d3d11_4.h>
#include <wrl/client.h>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

enum class STAGE { VERTEX, PIXEL, COMPUTE };

struct Define {
    std::string name;
    std::string value;
};

struct ShaderDescriptor {

    std::filesystem::path path;
    STAGE stage;
    std::vector<Define> defines;

    size_t hash;

    ShaderDescriptor() = default;
    ShaderDescriptor(const std::filesystem::path& _path, STAGE _stage,
                     const std::vector<Define>& _defines)
        : path(_path), stage(_stage), defines(_defines), hash(0) {
        calculateHash();
    }

    void calculateHash() {
        hash = 0;
        Common::hash_combine(hash, path.string());
        Common::hash_combine(hash, stage);
        for (const auto& define : defines) {
            Common::hash_combine(hash, define.name);
            Common::hash_combine(hash, define.value);
        }
    }

    bool operator==(const ShaderDescriptor& other) const {
        return hash == other.hash;
    }

    struct Hash {
        size_t operator()(const ShaderDescriptor& desc) const {
            return desc.hash;
        }
    };
};

namespace D3D11 {

class Shader {
  public:
    Shader(ID3D11Device* pDevice, STAGE stage, Microsoft::WRL::ComPtr<ID3DBlob> byteCode = nullptr)
        : m_device(pDevice), m_stage(stage), m_byteCode(byteCode) {}

    void createShaderFromFile(const std::filesystem::path& srcFile,
                              const std::vector<Define>& defines);

    void createShaderFromByteCode();

    ID3DBlob* getByteCode() const {
        return m_byteCode.Get();
    }

    ID3D11VertexShader* getVertexShader() const {
        return m_vertexShader.Get();
    }

    ID3D11PixelShader* getPixelShader() const {
        return m_pixelShader.Get();
    }

    ID3D11ComputeShader* getComputeShader() const {
        return m_computeShader.Get();
    }

  private:
    ID3D11Device* m_device;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_computeShader;
    STAGE m_stage;
    Microsoft::WRL::ComPtr<ID3DBlob> m_byteCode;
}; // class Shader

class ShaderCache {
  public:
    ShaderCache(ID3D11Device* pDevice) : m_device(pDevice) {}

    [[nodiscard]] Shader* get(const ShaderDescriptor& desc);

  private:
    ID3D11Device* m_device;
    std::unordered_map<ShaderDescriptor, std::unique_ptr<Shader>, ShaderDescriptor::Hash> m_cache;
}; // class ShaderCache

} // namespace D3D11