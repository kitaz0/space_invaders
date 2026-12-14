#pragma once

#include "common/hash.h"

#include <d3d11.h>

namespace D3D11 {

struct TextureViewDescriptor {
    size_t hash;

    TextureViewDescriptor(const D3D11_SHADER_RESOURCE_VIEW_DESC& desc) {
        calculateHash(desc);
    }

    TextureViewDescriptor(const D3D11_DEPTH_STENCIL_VIEW_DESC& desc) {
        calculateHash(desc);
    }

    TextureViewDescriptor(const D3D11_RENDER_TARGET_VIEW_DESC& desc) {
        calculateHash(desc);
    }

    TextureViewDescriptor(const D3D11_UNORDERED_ACCESS_VIEW_DESC& desc) {
        calculateHash(desc);
    }

    void calculateHash(const D3D11_SHADER_RESOURCE_VIEW_DESC& desc) {
        hash = 0;
        Common::hash_combine(hash, desc.Format);
        Common::hash_combine(hash, desc.Texture2D.MipLevels);
        Common::hash_combine(hash, desc.Texture2D.MostDetailedMip);
    }
    void calculateHash(const D3D11_DEPTH_STENCIL_VIEW_DESC& desc) {
        hash = 0;
        Common::hash_combine(hash, desc.Format);
        Common::hash_combine(hash, desc.Texture2D.MipSlice);
    }
    void calculateHash(const D3D11_RENDER_TARGET_VIEW_DESC& desc) {
        hash = 0;
        Common::hash_combine(hash, desc.Format);
        Common::hash_combine(hash, desc.Texture2D.MipSlice);
    }
    void calculateHash(const D3D11_UNORDERED_ACCESS_VIEW_DESC& desc) {
        hash = 0;
        Common::hash_combine(hash, desc.Format);
        Common::hash_combine(hash, desc.Texture2D.MipSlice);
    }

    bool operator==(const TextureViewDescriptor& key) const {
        return hash == key.hash;
    }
    struct Hash {
        size_t operator()(const TextureViewDescriptor& key) const {
            return key.hash;
        }
    };
};
} // namespace D3D11