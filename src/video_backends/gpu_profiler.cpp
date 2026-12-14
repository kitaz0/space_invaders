#include "gpu_profiler.h"

namespace D3D11 {

GpuProfiler::GpuProfiler() : m_frameQuery(0), m_frameCollect(-1) {}

void GpuProfiler::init(ID3D11Device* pDevice) {

    // for each frame (double buffering pattern)
    for (auto frame = 0; frame < SwapChain::NUM_FRAMEBUFFERS; frame++) {

        // create a disjoint timestamp query
        D3D11_QUERY_DESC tsDisjointDesc{};
        tsDisjointDesc.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
        tsDisjointDesc.MiscFlags = 0;
        HR(pDevice->CreateQuery(&tsDisjointDesc,
                                m_tsDisjointQuery[frame].ReleaseAndGetAddressOf()));

        // create a timestamp query for each gts
        for (auto gts = GTS_BeginFrame; gts < GTS_Max; gts = GTS(gts + 1)) {
            D3D11_QUERY_DESC tsDesc{};
            tsDesc.Query = D3D11_QUERY_TIMESTAMP;
            tsDesc.MiscFlags = 0;
            HR(pDevice->CreateQuery(&tsDesc, m_tsQueries[frame][gts].ReleaseAndGetAddressOf()));
        }
    }
}

void GpuProfiler::beginFrame(ID3D11DeviceContext* pDeviceContext) {
    pDeviceContext->Begin(m_tsDisjointQuery[m_frameQuery].Get());
}

void GpuProfiler::timestamp(ID3D11DeviceContext* pDeviceContext, GTS gts) {
    pDeviceContext->End(m_tsQueries[m_frameQuery][gts].Get());
}

void GpuProfiler::endFrame(ID3D11DeviceContext* pDeviceContext) {
    pDeviceContext->End(m_tsDisjointQuery[m_frameQuery].Get());
    // toggle between 0 and 1
    ++m_frameQuery &= 1;
}

void GpuProfiler::waitAndCollectQueryResults(ID3D11DeviceContext* pDeviceContext) {

    if (m_frameCollect < 0) {
        // no queries to collect yet, thus return
        m_frameCollect = 0;
        return;
    }

    int frameCollect = m_frameCollect;
    // toggle between 0 and 1
    ++m_frameCollect &= 1;

    // wait until the result of the disjoint timestamp query
    while (S_OK != pDeviceContext->GetData(m_tsDisjointQuery[frameCollect].Get(), nullptr, 0, 0)) {
    }
    // now get results of the async queries

    // get disjoint timestamp result
    pDeviceContext->GetData(m_tsDisjointQuery[frameCollect].Get(), &m_tsDisjointData[frameCollect],
                            sizeof(D3D11_QUERY_DATA_TIMESTAMP_DISJOINT), 0);

    // get all timestamp query results
    for (auto gts = GTS_BeginFrame; gts < GTS_Max; gts = GTS(gts + 1)) {
        pDeviceContext->GetData(m_tsQueries[frameCollect][gts].Get(), &m_tsData[frameCollect][gts],
                                sizeof(UINT64), 0);

        // convert to real time
        m_queryResults[gts] =
            float(m_tsData[frameCollect][gts] - m_tsData[frameCollect][GTS_BeginFrame]) /
            float(m_tsDisjointData[frameCollect].Frequency) * 1000.0f;
    }
}
} // namespace D3D11