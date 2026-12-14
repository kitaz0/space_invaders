#include "common/log.h"
#include "application.h"
#include "key_event.h"
#include "mouse_event.h"
#include "window.h"
#include "window_event.h"

#include <imgui/imgui_impl_win32.h>
#include <windowsx.h> // for GET_X_LPARAM and GET_Y_PARAM

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam,
                                                             LPARAM lParam);

namespace Core {

static uint8_t getMouseXButton(WPARAM wParam) {
    uint16_t result = HIWORD(wParam);
    if (result == 0x0001)
        return VK_XBUTTON1;
    else
        return VK_XBUTTON2;
}
static void extractMousePosition(LPARAM lParam, int& inposX, int& inposY) {
    // https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousemove
    // do not use HIWORD and LOWORD here!

    inposX = GET_X_LPARAM(lParam);
    inposY = GET_Y_LPARAM(lParam);
}

void Window::onSize(unsigned int clientRectWidth, unsigned int clientRectHeight, bool isMinimized) {
    RECT rect;
    GetWindowRect(m_hwnd, &rect);
    m_windowWidth = static_cast<unsigned int>(rect.right - rect.left);
    m_windowHeight = static_cast<unsigned int>(rect.bottom - rect.top);

    m_clientRectWidth = clientRectWidth;
    m_clientRectHeight = clientRectHeight;

    m_isMinimized = isMinimized;

    if (!m_isMinimized && m_clientRectHeight > 0)
        m_aspectRatio = static_cast<float>(m_clientRectWidth) / m_clientRectHeight;

    Core::WindowSizeEvent event(clientRectWidth, clientRectHeight, isMinimized);
    m_app->onEvent(event);
}

void Window::onKeyDown(uint8_t keyCode, uint16_t repeatCount) {
    Core::KeyDownEvent event = Core::KeyDownEvent(keyCode, repeatCount);
    m_app->onEvent(event);
}

void Window::onKeyUp(uint8_t keyCode) {
    Core::KeyUpEvent event = Core::KeyUpEvent(keyCode);
    m_app->onEvent(event);
}

void Window::onMouseButtonDown(uint8_t keyCode, int posX, int posY) {
    Core::MouseButtonDownEvent event = Core::MouseButtonDownEvent(keyCode, posX, posY);
    m_app->onEvent(event);
}

void Window::onMouseButtonUp(uint8_t keyCode, int posX, int posY) {
    Core::MouseButtonUpEvent event = Core::MouseButtonUpEvent(keyCode, posX, posY);
    m_app->onEvent(event);
}

void Window::onMouseMove(int posX, int posY) {
    Core::MouseMoveEvent event = Core::MouseMoveEvent(posX, posY);
    LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
    m_app->onEvent(event);
}

void Window::onMouseWheel(float offsetX, float offsetY, int posX, int posY) {
    Core::MouseWheelEvent event = Core::MouseWheelEvent(offsetX, offsetY, posX, posY);
    LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
    m_app->onEvent(event);
}

LRESULT Window::windowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    Window* that = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam))
        return true;

    switch (uMsg) {
    case WM_DESTROY:
        LOG_INFO(Common::Logger::Class::Core, "Window: Quit");
        PostQuitMessage(0);
        return 0;

    case WM_CLOSE: {
        Core::WindowCloseEvent event;
        that->m_app->onEvent(event);
        return 0;
    }

    case WM_SIZE: {
        unsigned int clientRectWidth = LOWORD(lParam);
        unsigned int clientRectHeight = HIWORD(lParam);
        bool isMinimized = wParam == 1 ? true : false;
        that->onSize(clientRectWidth, clientRectHeight, isMinimized);
        return 0;
    }

    case WM_SETCURSOR: {
        // Determine the type of cursor to set based on the position or hit-test area
        int hitTest = LOWORD(lParam);
        if (hitTest == HTCLIENT) {
            // Set the cursor to the default when in the client area
            SetCursor(LoadCursor(NULL, IDC_ARROW));
            return TRUE;
        }
        break;
    }

    case WM_SETFOCUS: {
        Core::WindowSetFocusEvent event;
        that->m_app->onEvent(event);
        return 0;
    }

    case WM_KILLFOCUS: {
        Core::WindowKillFocusEvent event;
        that->m_app->onEvent(event);
        return 0;
    }

    case WM_KEYDOWN: {
        uint8_t virtualKeyCode = static_cast<uint8_t>(wParam);
        uint16_t repeatCount = static_cast<uint16_t>(lParam & 0xFFFF);
        that->onKeyDown(virtualKeyCode, repeatCount);
        return 0;
    }

    case WM_KEYUP: {
        that->onKeyUp(static_cast<uint8_t>(wParam));
        return 0;
    }

    case WM_CHAR: {
        wchar_t characterCode = static_cast<wchar_t>(wParam);
        uint16_t repeatCount = static_cast<uint16_t>(lParam & 0xFFFF);
        Core::TextInputEvent event(characterCode, repeatCount);
        LOG_TRACE(Common::Logger::Class::Core, "{}", event.toString());
        that->m_app->onEvent(event);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonDown(VK_LBUTTON, posX, posY);
        return 0;
    }

    case WM_RBUTTONDOWN: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonDown(VK_RBUTTON, posX, posY);
        return 0;
    }

    case WM_MBUTTONDOWN: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonDown(VK_MBUTTON, posX, posY);
        return 0;
    }

    case WM_XBUTTONDOWN: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonDown(getMouseXButton(wParam), posX, posY);
        return 0;
    }

    case WM_LBUTTONUP: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonUp(VK_LBUTTON, posX, posY);
        ;
        return 0;
    }

    case WM_RBUTTONUP: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonUp(VK_RBUTTON, posX, posY);
        ;
        return 0;
    }

    case WM_MBUTTONUP: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonUp(VK_MBUTTON, posX, posY);
        ;
        return 0;
    }

    case WM_XBUTTONUP: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseButtonUp(getMouseXButton(wParam), posX, posY);
        ;
        return 0;
    }

    case WM_MOUSEMOVE: {
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);
        that->onMouseMove(posX, posY);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        // the position is relative to the entire screen, unlike all other mouse input cases aboth,
        // where the position is relative to the client area of the window
        // https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousewheel
        int posX;
        int posY;
        extractMousePosition(lParam, posX, posY);

        /// convert coordinates to client area
        POINT mousePos;
        mousePos.x = posX;
        mousePos.y = posY;
        ScreenToClient(that->m_hwnd, &mousePos);

        int wheelData = GET_WHEEL_DELTA_WPARAM(wParam);
        float offsetX = 0.0f; // mouse only scrolls vertically ...
        float offsetY = wheelData / static_cast<float>(WHEEL_DELTA);

        that->onMouseWheel(offsetX, offsetY, static_cast<int>(mousePos.x),
                           static_cast<int>(mousePos.y));
        return 0;
    }

    } // switch (uMsg)

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

} // namespace Core