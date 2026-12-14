#pragma once

#include <d3d11.h>
#include <dxgi1_6.h>
#include <windows.h>
#include <wrl/client.h>

#include <vector>

struct IDXGIAdapter;
using Microsoft::WRL::ComPtr;

namespace D3D11 {

std::vector<ComPtr<IDXGIAdapter>> enumerateAdapters();
void printAvailableVideoAdapters(const std::vector<ComPtr<IDXGIAdapter>>& availableAdapters);
IDXGIAdapter* chooseAdapter(const std::vector<ComPtr<IDXGIAdapter>>& availableAdapters);
const wchar_t* getWinErrorStr(HRESULT hr);
} // namespace D3D11
