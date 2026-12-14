#pragma once

#include <chrono>
#include <cstdint>

namespace Common {

class Timer {
  public:
    Timer();

    bool isPaused() const {
        return m_isPaused;
    }

    /*
     * @returns the deltaTime between update calls in seconds
     */
    [[nodiscard]] float getDeltaTime() const {
        return m_deltaTime;
    }

    /*
     * @returns the total time the stopwatch was awake in seconds
     */
    [[nodiscard]] float getTotalTime();

    void update();

    void pause() {
        m_isPaused = true;
    }

    void resume();
    void reset();

  private:
    bool m_isPaused;
    float m_deltaTime; // deltaTime between frames

    using TimePoint = std::chrono::steady_clock::time_point;
    TimePoint m_baseTime; // starting or reference point of the stop watch
    TimePoint m_prevTime; // stores previous query result in hardware counts
    TimePoint m_currTime; // stores the latest query result in hardware counts
    using DurationNs = std::chrono::nanoseconds;
    using Duration = std::chrono::duration<float>;

    // Explanation: For example, consider timepoints A, B, C
    // Let's say the stopwatch is paused in A and C.
    //
    // m_currStopDuration keeps track of the stop time in C (since we do
    // not know how long the pause will be until calling wake())
    //
    // m_pauseDuration is the sum of the paused duration in A (we know how long it took)
    // and C (we have to update m_curStopDuration before the sum)
    DurationNs m_currStopDuration; // the duration of the current pause
    DurationNs m_pauseDuration;    // the total duration the stopwatch has spent in paused state
};

} // namespace Common

#include <chrono>
#include <iostream>
#include <thread>
