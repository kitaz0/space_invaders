#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

namespace PicoFrontend {
inline constexpr int displayWidth = 640;
inline constexpr int displayHeight = 480;
inline constexpr int gameWidth = 224;
inline constexpr int gameHeight = 256;

// Native portrait image, centered. The caller clears the surrounding border once.
// Rotate the arcade's 256x224 bitmapped scanout 90 degrees counterclockwise.
inline void render(std::span<const uint8_t> source, std::span<uint8_t> destination) {
    if (source.size() < 7168 || destination.size() < displayWidth * displayHeight)
        return;
    constexpr int left = (displayWidth - gameWidth) / 2;
    constexpr int top = (displayHeight - gameHeight) / 2;
    for (int x = 0; x < gameWidth; ++x) {
        for (int y = 0; y < gameHeight; ++y) {
            const int bit = gameHeight - 1 - y;
            const uint8_t packed = source[x * 32 + bit / 8];
            destination[(top + y) * displayWidth + left + x] =
                (packed & (1u << (bit % 8))) ? 0xff : 0x00;
        }
    }
}
} // namespace PicoFrontend
