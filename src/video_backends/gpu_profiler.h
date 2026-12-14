#pragma once

#include "err.h"
#include "swap_chain.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <array>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

enum GTS : int {
    GTS_BeginFrame,
    GTS_EndFrame,
    GTS_Layer1,
    GTS_Layer2,
    GTS_LineRendererStart,
    GTS_LineRendererEnd,
    GTS_Max
}; // enum GTS

class GpuProfiler {
  public:
    GpuProfiler();

    void init(ID3D11Device* pDevice);

    void beginFrame(ID3D11DeviceContext* pDeviceContext);
    void timestamp(ID3D11DeviceContext* pDeviceContext, GTS gts);
    void endFrame(ID3D11DeviceContext* pDeviceContext);

    void waitAndCollectQueryResults(ID3D11DeviceContext* pDeviceContext);

    float dt(GTS gts) {
        return m_queryResults[gts];
    }

  private:
    // for keeping track of double buffering
    int m_frameQuery;
    int m_frameCollect;

    // query objects
    std::array<ComPtr<ID3D11Query>, SwapChain::NUM_FRAMEBUFFERS> m_tsDisjointQuery{};
    std::array<std::array<ComPtr<ID3D11Query>, GTS_Max>, SwapChain::NUM_FRAMEBUFFERS> m_tsQueries{};

    // data, result of the queries
    std::array<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT, SwapChain::NUM_FRAMEBUFFERS> m_tsDisjointData{};
    std::array<std::array<UINT64, GTS_Max>, SwapChain::NUM_FRAMEBUFFERS> m_tsData{};

    std::array<float, GTS_Max> m_queryResults{};
}; // class GpuProfiler

} // namespace D3D11