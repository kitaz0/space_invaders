#pragma once

#include "common/string_util.h"

#include <cstdint>
#include <dxgi1_6.h>
#include <windows.h>
#include <wrl/client.h>

namespace Core {
class Application;
} // namespace Core

using Microsoft::WRL::ComPtr;

namespace Core {

class Window {
  public:
    Window(Core::Application* app, HINSTANCE hInstance, const char* name = "Unnamed",
           unsigned int width = CW_USEDEFAULT, unsigned int height = CW_USEDEFAULT)
        : m_app(app), m_name(name), m_windowWidth(width), m_windowHeight(height),
          m_clientRectWidth(0u), m_clientRectHeight(0u), m_aspectRatio(0.0f), m_isMinimized(false) {
        create(hInstance);
    }

    ~Window() = default;

    Window(Window& other) = delete;
    Window(Window&& other) = delete;

    Window& operator=(Window& other) = delete;
    Window& operator=(Window&& other) = delete;

    void processMessage(MSG* msg) {
        while (PeekMessage(msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(msg);
            DispatchMessage(msg);
        }
    }

    void clean() {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }

    HWND getHandle() const {
        return m_hwnd;
    }
    const char* getName() const {
        return m_name;
    }

    void setWindowText(const char* text) const {
        SetWindowTextA(m_hwnd, text);
    }

    // only call this after D3D, the window and the swapchain have been successfully initialized
    // otherwise, the app will likely crash
    void show(int nCmdShow) const {
        ShowWindow(m_hwnd, nCmdShow);
    }

    unsigned int getWindowWidth() const {
        return m_windowWidth;
    }
    unsigned int getWindowHeight() const {
        return m_windowHeight;
    }
    unsigned int getClientRectWidth() const {
        return m_clientRectWidth;
    }
    unsigned int getClientRectHeight() const {
        return m_clientRectHeight;
    }
    float getAspectRatio() const {
        return m_aspectRatio;
    }
    bool isMinimized() const {
        return m_isMinimized;
    }

  private:
    void create(HINSTANCE hInstance) {
        const wchar_t CLASS_NAME[] = L"Sample Window Class";

        WNDCLASS windowClass{};
        windowClass.lpfnWndProc = Window::windowProc;
        windowClass.hInstance = hInstance;
        windowClass.lpszClassName = CLASS_NAME;

        RegisterClass(&windowClass);

        // Create the window

        m_hwnd = CreateWindowEx(0,                                       // Optional window styles
                                CLASS_NAME,                              // Window class name
                                Common::stringToWString(m_name).c_str(), // Window name
                                WS_OVERLAPPEDWINDOW,                     // Window style

                                // Size and position
                                CW_USEDEFAULT, CW_USEDEFAULT, m_windowWidth, m_windowHeight,

                                NULL,      // Parent window
                                NULL,      // Menu
                                hInstance, // Instance handle
                                NULL       // Additional application data
        );

        if (m_hwnd == NULL) {
            MessageBoxA(m_hwnd, "Failed to create window", "Error", 0);
        }

        // Set user data so we can call methods there ...
        SetWindowLongPtr(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    }

    void onSize(unsigned int clientRectWidth, unsigned int clientRectHeight, bool isMinimized);

    void onMouseButtonDown(uint8_t keyCode, int posX, int posY);
    void onMouseButtonUp(uint8_t keyCode, int posX, int posY);
    void onMouseMove(int posX, int posY);
    void onMouseWheel(float offsetX, float offsetY, int posX, int posY);

    void onKeyDown(uint8_t keyCode, uint16_t repeatCount);
    void onKeyUp(uint8_t keyCode);

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

  private:
    Core::Application* m_app;
    HWND m_hwnd;
    const char* m_name;
    unsigned int m_windowWidth;
    unsigned int m_windowHeight;

    unsigned int m_clientRectWidth;
    unsigned int m_clientRectHeight;

    float m_aspectRatio;
    bool m_isMinimized;
};

} // namespace Core