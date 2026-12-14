#pragma once

#include "device_object.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <map>
#include <memory>
#include <span>

enum USAGE : uint32_t {
    USAGE_DEFAULT = 0,
    // Doesn't make sense in an object pool since it can't bee reused once initialized
    USAGE_IMMUTABLE = 1,
    USAGE_DYNAMIC = 2,
    USAGE_STAGING = 3
};

enum BIND_FLAG : uint32_t {
    BIND_VERTEX_BUFFER = 0x1L,
    BIND_INDEX_BUFFER = 0x2L,
    BIND_CONSTANT_BUFFER = 0x4L,
    BIND_SHADER_RESOURCE = 0x8L,
    BIND_STREAM_OUTPUT = 0x10L,
    BIND_RENDER_TARGET = 0x20L,
    BIND_DEPTH_STENCIL = 0x40L,
    BIND_UNORDERED_ACCESS = 0x80L,
    BIND_DECODER = 0x200L,
    BIND_VIDEO_ENCODER = 0x400L
};

enum CPU_ACCESS_FLAG : uint32_t {
    CPU_ACCESS_NONE = 0x0,
    CPU_ACCESS_WRITE = 0x10000L,
    CPU_ACCESS_READ = 0x20000L
};

struct StagingBufferDescriptor {
    uint32_t byteWidth = 0;
    uint32_t usage = 0;
    uint32_t bindFlags = 0;
    uint32_t cpuAccessFlags = 0;
    uint32_t miscFlags = 0;
    uint32_t structureByteStride = 0;

    bool operator<(const StagingBufferDescriptor& other) const {
        return byteWidth < other.byteWidth;
    }
};

class BufferBase : public DeviceObjectBase {
  public:
};

namespace D3D11 {

class Buffer : public BufferBase {
  public:
    static std::unique_ptr<Buffer> create(ID3D11Device* pDevice, uint32_t bindFlags,
                                          uint32_t miscFlags, uint32_t cpuAccessFlags, USAGE usage,
                                          uint32_t byteWidth);

    static std::unique_ptr<Buffer> createImmutable(ID3D11Device* pDevice, uint32_t bindFlags,
                                                   uint32_t miscFlags,
                                                   std::span<uint8_t> initalData);

    ID3D11Buffer* getHandle() const {
        return m_buffer.Get();
    }

    uint32_t getBindFlags() const {
        return m_bindFlags;
    }

    uint32_t getMiscFlags() const {
        return m_miscFlags;
    }

    uint32_t getCpuAccessFlags() const {
        return m_cpuAccessFlags;
    }

    USAGE getUsage() const {
        return m_usage;
    }

    uint32_t getByteWidth() const {
        return m_byteWidth;
    }

  private:
    uint32_t m_bindFlags;
    uint32_t m_miscFlags;
    uint32_t m_cpuAccessFlags;
    USAGE m_usage;
    uint32_t m_byteWidth;

    ID3D11Device* m_device;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_buffer;
};

//// TODO: Rewrite StagingBufferPool to use Buffer instead of custom struct
//// Forward declaration
// struct StagingBuffer;
//
// class StagingBufferPool : public std::enable_shared_from_this<StagingBufferPool> {
// public:
//     StagingBufferPool(ID3D11Device* pDevice) : m_device(pDevice) {}
//
//     auto acquire(const StagingBufferDescriptor& desc);
//
// private:
//     void add(StagingBuffer* resource);
//     bool matches(const StagingBufferDescriptor& requirement,
//                  const StagingBufferDescriptor& candidate);
//     void deleteResource(StagingBuffer* ptr);
//
// private:
//     ID3D11Device* m_device;
//     std::multimap<StagingBufferDescriptor, std::unique_ptr<StagingBuffer>> m_pool;
// };
//
// struct StagingBuffer {
//     StagingBuffer(std::shared_ptr<StagingBufferPool> _pool,
//                   const StagingBufferDescriptor& _descriptor,
//                   Microsoft::WRL::ComPtr<ID3D11Buffer> _buffer)
//         : pool(_pool), descriptor(_descriptor), buffer(_buffer) {}
//
//     Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
//
//     std::weak_ptr<StagingBufferPool> pool;
//     StagingBufferDescriptor descriptor;
// };
} // namespace D3D11
