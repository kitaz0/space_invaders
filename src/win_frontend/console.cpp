#include "console.h"

#include <iostream>

namespace Console {

BOOL WINAPI consoleCtrlHandler(DWORD ctrlType);

void RequestConsole() {
    // #if defined(DEBUG) || defined(_DEBUG)
    if (AllocConsole()) {
        FILE* fpOut = nullptr;
        FILE* fpErr = nullptr;
        FILE* fpIn = nullptr;
        // Allocation successful
        freopen_s(&fpOut, "CONOUT$", "w", stdout);
        freopen_s(&fpErr, "CONOUT$", "w", stderr);
        // You may also want to redirect standard input if you plan to use `std::cin`
        freopen_s(&fpIn, "CONIN$", "r", stdin);
        std::cout << "console allocated" << std::endl;
        std::cerr << "the font is funny" << std::endl;

        // Set the console control handler
        if (!SetConsoleCtrlHandler(consoleCtrlHandler, TRUE)) {
            std::cerr << "Failed to set console control handler." << std::endl;
        }
    }
    // #endif
}

void Clean() {
    // #if defined(DEBUG) || defined(_DEBUG)
    std::cout << "\nPress enter to close this window . . ." << std::endl;
    std::cout << "(Sorry mate, it doesn't seem like "
              << "there is an easy and portable way to press any key to close this window, so "
                 "press enter : )"
              << std::endl;
    std::cin.ignore();
    BOOL free = FreeConsole();
    // #endif
}

/**
 * Callback function to handle console control events
 *
 * @todo Clean up app properly. Currently, tracy leaks memory when closing the console directly
 */
BOOL WINAPI consoleCtrlHandler(DWORD ctrlType) {
    // if (g_pApp)
    //    delete g_pApp;

    switch (ctrlType) {

    case CTRL_CLOSE_EVENT: {
        BOOL free = FreeConsole();
        ExitProcess(0);
        return TRUE;
    }

    case CTRL_C_EVENT: {
        BOOL free = FreeConsole();
        return TRUE;
    }

    case CTRL_BREAK_EVENT: {
        BOOL free = FreeConsole();
        return TRUE;
    }

        // Handle other console control events here if needed
    default:
        return FALSE;
    }
}

} // namespace Console