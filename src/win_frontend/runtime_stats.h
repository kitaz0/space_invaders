#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
namespace Desktop {
using StatsClock = std::chrono::steady_clock;
struct RuntimeStats {
    double elapsed = 0, frameSum = 0, frameMax = 0, workSum = 0, workMax = 0;
    unsigned loops = 0, games = 0;
    double gameFps = 0, averageMs = 0, worstMs = 0, emulationAverageMs = 0, emulationWorstMs = 0;
    void sample(double dt, unsigned completed, double workMs) {
        elapsed += dt;
        frameSum += dt;
        frameMax = std::max(frameMax, dt);
        ++loops;
        games += completed;
        workSum += workMs;
        workMax = std::max(workMax, workMs);
        if (elapsed < 1.0)
            return;
        gameFps = games / elapsed;
        averageMs = 1000.0 * frameSum / loops;
        worstMs = 1000.0 * frameMax;
        emulationAverageMs = workSum / loops;
        emulationWorstMs = workMax;
        elapsed = frameSum = frameMax = workSum = workMax = 0;
        loops = games = 0;
    }
};
inline RuntimeStats runtimeStats;
} // namespace Desktop
