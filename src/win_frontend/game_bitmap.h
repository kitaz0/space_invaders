#pragma once
#include <cstdint>
#include <span>
namespace Desktop {
inline constexpr int gameWidth = 224, gameHeight = 256;
inline void decodeBitmap(std::span<const uint8_t> source, std::span<uint8_t> pixels) {
    if (source.size() < 7168 || pixels.size() < gameWidth * gameHeight)
        return;
    for (int y = 0; y < gameHeight; ++y) {
        const int bit = gameHeight - 1 - y;
        for (int x = 0; x < gameWidth; ++x)
            pixels[y * gameWidth + x] = (source[x * 32 + bit / 8] & (1u << (bit % 8))) ? 255 : 0;
    }
}
} // namespace Desktop
