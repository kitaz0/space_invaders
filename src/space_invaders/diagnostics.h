#pragma once
#if defined(I8080_EMBEDDED)
#include <cstdio>
namespace i8080 {
template <typename... Args> void embeddedError(const char* message, Args...) {
    // Avoid the desktop logger's thread, Windows API and std::format dependency.
    std::printf("8080 error: %s\n", message);
}
} // namespace i8080
#define LOG_ERROR(category, ...) ::i8080::embeddedError(__VA_ARGS__)
// Input-port tracing is far too expensive in the instruction loop on a MCU.
#define LOG_CRITICAL(...) ((void)0)
#else
#include "common/log.h"
#endif
