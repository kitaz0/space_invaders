#include "common/log.h"
#include "common/string_util.h"
#include "util.h"

#include <dxgi1_6.h>

#include <algorithm>
#include <memory>
#include <sstream>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

std::vector<ComPtr<IDXGIAdapter>> enumerateAdapters(void) {
    ComPtr<IDXGIAdapter> pAdapter;
    std::vector<ComPtr<IDXGIAdapter>> vAdapters;
    IDXGIFactory1* pFactory = NULL;

    // Create a DXGIFactory object.
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&pFactory))) {
        return vAdapters;
    }

    for (UINT i = 0;
         pFactory->EnumAdapters(i, pAdapter.ReleaseAndGetAddressOf()) != DXGI_ERROR_NOT_FOUND;
         ++i) {
        vAdapters.push_back(pAdapter);
    }

    if (pFactory) {
        pFactory->Release();
    }

    return vAdapters;
}

std::string getAdapterDescStr(const DXGI_ADAPTER_DESC& desc) {
    std::stringstream ss;
    ss << "Description: " << Common::wstringToString(desc.Description)
       << "\nVendorId: " << desc.VendorId << "\nDeviceId: " << desc.DeviceId
       << "\nSubSysId: " << desc.SubSysId << "\nRevision: " << desc.Revision
       << "\nDedicatedVideoMemory: " << desc.DedicatedVideoMemory
       << "\nDedicatedSystemMemory: " << desc.DedicatedSystemMemory
       << "\nSharedSystemMemory: " << desc.SharedSystemMemory
       << "\nAdapterLuid: " << (desc.AdapterLuid.HighPart | desc.AdapterLuid.LowPart);

    return ss.str();
}

void printAvailableVideoAdapters(const std::vector<ComPtr<IDXGIAdapter>>& availableAdapters) {
    std::stringstream ss;
    for_each(availableAdapters.begin(), availableAdapters.end(),
             [&ss](ComPtr<IDXGIAdapter> adapter) {
                 auto adapterDescription = DXGI_ADAPTER_DESC();
                 adapter->GetDesc(&adapterDescription);

                 ss << getAdapterDescStr(adapterDescription) << "\n----------\n";
             });
    LOG_INFO(Common::Logger::Class::VideoBackend, "Available video adapters:\n{}", ss.str());
}

IDXGIAdapter* chooseAdapter(const std::vector<ComPtr<IDXGIAdapter>>& availableAdapters) {

    auto numAvailableAdapters = availableAdapters.size();
    if (numAvailableAdapters <= 0) {
        LOG_ERROR(Common::Logger::Class::VideoBackend, "No available video adapters found!");
        return nullptr;
    }

    IDXGIAdapter* bestAdapter = availableAdapters[0].Get();
    auto bestAdapterDescription = DXGI_ADAPTER_DESC();
    bestAdapter->GetDesc(&bestAdapterDescription);

    // choose adapter that provides the most VRAM
    for (auto i = 0; i < numAvailableAdapters; i++) {
        auto curAdapterDescription = DXGI_ADAPTER_DESC();
        IDXGIAdapter* curAdapter = availableAdapters[i].Get();
        curAdapter->GetDesc(&curAdapterDescription);

        if (curAdapterDescription.DedicatedVideoMemory >
            bestAdapterDescription.DedicatedVideoMemory) {

            bestAdapter = curAdapter;
            bestAdapterDescription = curAdapterDescription;
        }
    }

    LOG_INFO(Common::Logger::Class::VideoBackend, "Chosen video adapter is\n{}",
             getAdapterDescStr(bestAdapterDescription));

    return bestAdapter;
}

const wchar_t* getWinErrorStr(HRESULT hr) {

    // Only common HRESULT values
    // https://learn.microsoft.com/en-us/windows/win32/seccrypto/common-hresult-values
    // https://learn.microsoft.com/en-us/windows/uwp/gaming/handling-device-lost-scenarios

    switch (hr) {
    case 0x00000000:
        return L"S_OK";
    case 0x80004004:
        return L"E_ABORT";
    case 0x80070005:
        return L"E_ACCESSDENIED";
    case 0x80004005:
        return L"E_FAIL";
    case 0x80070006:
        return L"E_HANDLE";
    case 0x80070057:
        return L"E_INVALIDARG";
    case 0x80004002:
        return L"E_NOINTERFACE";
    case 0x80004001:
        return L"E_NOTIMPL";
    case 0x8007000E:
        return L"E_OUTOFMEMORY";
    case 0x80004003:
        return L"E_POINTER";
    case 0x8000FFFF:
        return L"E_UNEXPECTED";
    case DXGI_ERROR_DEVICE_REMOVED:
        return L"DXGI_ERROR_DEVICE_REMOVED";
    case DXGI_ERROR_DEVICE_RESET:
        return L"DXGI_ERROR_DEVICE_RESET";
    }

    return L"Something unusual has happened";
}

} // namespace D3D11
