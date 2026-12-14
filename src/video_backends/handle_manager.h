// #pragma once
//
// #include "graphics_pipeline_cache.h"
//
// #include <cstdint>
// #include <map>
// #include <queue>
//
//
// using PipelineHandle = uint32_t;
// using BufferHandle = uint32_t;
// using TextureHandle = uint32_t;
//
// template <typename Resource, typename Handle>
// class ResourceHandleManager {
// public:
//     [[nodiscard]] Handle get(Resource* resource) {
//         auto it = m_handleMap.find(*key);
//         if (it != m_handleMap.end()) {
//             return it->second;
//         }
//
//         // create the graphics command
//         Handle value;
//         if (m_freeList.empty()) {
//             value = m_next;
//             m_next++;
//         } else {
//             value = m_freeList.front();
//             m_freeList.pop();
//         }
//
//         it = m_handleMap.emplace(*key, value);
//
//         return it.first->second;
//     }
//
//     void release(Handle handle) {
//         auto it = findHandle(handle);
//         // do nothing if the handle isn't valid
//         if (it == m_handleMap.end()) {
//             return;
//         }
//
//         // erase the handle from the map
//         it = m_handleMap.erase(it);
//
//         // store handle in free list, to be used again
//         m_freeList.push(it->second);
//     }
//
//     [[nodiscard]] std::map<Resource, Handle>::iterator findHandle(Handle handle) {
//         for (auto it = m_handleMap.begin(); it != m_handleMap.end(), it++) {
//             if (it->second == handle) {
//                 return it
//             }
//         }
//
//         return m_handleMap.end();
//     }
//
// private:
//     Handle m_next;
//     std::map<Resource, Handle> m_handleMap;
//     std::queue<Handle> m_freeList;
// };
//
// class HandleManager {
// public:
//     [[nodiscard]] PipelineHandle getPipelineHandle(GraphicsPipelineKey* key) {
//         m_pipelineHandleManager.get(key);
//     }
//
// private:
//     ResourceHandleManager<GraphicsPipelineKey, PipelineHandle> m_pipelineHandleManager;
// };