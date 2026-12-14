#pragma once

#include <array>
#include <atomic>
#include <mutex>

namespace Common {
constexpr size_t defaultSize = 0x1000;

template <typename T, size_t capacity = defaultSize> class SPSCQueue {
  public:
    SPSCQueue() : m_readIndex(0), m_writeIndex(0), m_queue() {
        // important for correctness to handle integer overflow (when m_writeIndex overflows)
        // optimized mod possible
        static_assert((capacity & (capacity - 1)) == 0, "Capacity must be power of 2");
    }

    template <typename... Args> bool emplace(Args&&... args) {
        size_t writeIndex = m_writeIndex.load(std::memory_order_relaxed);

        // memory_order_acquire ensures that all prior writes to m_queue by other threads
        // are visible before the check is performed.
        if (writeIndex - m_readIndex.load(std::memory_order_acquire) == capacity) {
            // full
            return false;
        }

        size_t index = mapBufferRange(writeIndex);
        std::construct_at(std::addressof(m_queue[index]), std::forward<Args>(args)...);

        // memory_order_release ensures that all prior writes to m_queue are visible
        // before the updated m_writeIndex is visible to other threads.
        m_writeIndex.store(writeIndex + 1, std::memory_order_release);

        return true;
    }

    bool pop(T& t) {
        size_t readIndex = m_readIndex.load(std::memory_order_relaxed);

        // memory_order_acquire ensures that all prior writes to m_queue by other threads
        // are visible before the check is performed.
        if (readIndex == m_writeIndex.load(std::memory_order_acquire)) {
            // empty
            return false;
        }

        size_t index = mapBufferRange(readIndex);
        t = m_queue[index];

        // memory_order_release ensures that all prior writes to m_queue are visible
        // before the updated m_readIndex is visible to other threads.
        m_readIndex.store(readIndex + 1, std::memory_order_release);

        return true;
    }

  private:
    /*
     * optimized version of index % capacity
     * which can be exploited thanks to capacity being forced to be a power of 2
     */
    inline size_t mapBufferRange(size_t index) const {
        return index & (capacity - 1);
    }

  private:
    alignas(128) std::atomic_size_t m_readIndex;
    alignas(128) std::atomic_size_t m_writeIndex;
    std::array<T, capacity> m_queue;
};

template <typename T, size_t capacity = defaultSize> class MPSCQueue {
  public:
    template <typename... Args> bool emplace(Args&&... args) {
        std::lock_guard<std::mutex> guard(m_writeMutex);
        return m_queue.emplace(std::forward<Args>(args)...);
    }

    bool pop(T& t) {
        return m_queue.pop(t);
    }

  private:
    SPSCQueue<T, capacity> m_queue;
    std::mutex m_writeMutex;
};
} // namespace Common

#include <iostream>
