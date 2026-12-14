#pragma once
#include <algorithm>
#include <cmath>
namespace Desktop {
// Midway master clock 19.968 MHz; CPU /10, pixel /4, total raster 320x262.
inline constexpr unsigned cpuFrequency = 1996800, cyclesPerFrame = 33536;
inline constexpr double gameFrequency = double(cpuFrequency) / cyclesPerFrame;
inline constexpr double frameSeconds = 1.0 / gameFrequency;
class FramePacer {
    double pending = 0;
    bool wasRunning = false, wasLimited = true;

  public:
    void reset() {
        pending = 0;
        wasRunning = false;
    }
    unsigned framesDue(double elapsed, bool running, bool limited) {
        if (!running) {
            pending = 0;
            wasRunning = false;
            return 0;
        }
        if (!limited) {
            pending = 0;
            wasRunning = true;
            wasLimited = false;
            return 1;
        }
        if (!wasRunning || !wasLimited)
            elapsed = 0;
        wasRunning = wasLimited = true;
        // Bound catch-up after breakpoints, resize and long OS stalls.
        if (std::isfinite(elapsed))
            pending += std::clamp(elapsed, 0.0, 0.1);
        auto frames = static_cast<unsigned>((pending + 1e-10) / frameSeconds);
        pending = std::max(0.0, pending - frames * frameSeconds);
        return frames;
    }
};
} // namespace Desktop
