#pragma once

#include <memory>
#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace D3D11 {
class Texture2DBuffer;

class SwapChain {
  public:
    static constexpr unsigned int NUM_FRAMEBUFFERS = 2u;

  public:
    SwapChain(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx);
    ~SwapChain();

    SwapChain(SwapChain& other) = delete;
    SwapChain& operator=(SwapChain& other) = delete;

    SwapChain(SwapChain&& other) = delete;
    SwapChain& operator=(SwapChain&& other) = delete;

    void onSize(unsigned int reqWidth, unsigned int reqHeight);

    void present();

    void create(HWND hwnd, unsigned int reqWidth, unsigned int reqHeight);

    std::unique_ptr<Texture2DBuffer> getBuffer();

  private:
    ComPtr<IDXGISwapChain1> m_swapChain;
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_ctx;
};

} // namespace D3D11
