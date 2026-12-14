#include "timer.h"

namespace Common {

Timer::Timer()
    : m_isPaused(false), m_deltaTime(0.0f), m_baseTime(), m_prevTime(), m_currTime(),
      m_currStopDuration(0LL), m_pauseDuration(0LL) {
    reset();
}

float Timer::getTotalTime() {
    m_currTime = std::chrono::steady_clock::now();
    auto diff = m_currTime - m_pauseDuration - m_baseTime;

    // this is necessary, because pausedTime only gets updated when calling wake
    // we have to query the current stop time, because if the timer is currently paused, we have
    // not retrieve the current stoppedTime yet!
    if (m_isPaused) {
        auto stopTimePoint = std::chrono::steady_clock::now();
        m_currStopDuration = stopTimePoint - m_prevTime;
        diff -= m_currStopDuration;
    }

    float result = static_cast<float>(std::chrono::duration_cast<Duration>(diff).count());
    return result;
}

void Timer::update() {
    if (m_isPaused) {
        m_deltaTime = 0.0f;
        return;
    }

    m_currTime = std::chrono::steady_clock::now();
    auto deltaCount =
        std::chrono::duration_cast<Duration>(m_currTime - m_currStopDuration - m_prevTime).count();

    // deltaCount < 0 can happen, e.g. when processor goes in power save mode
    m_deltaTime = std::max(deltaCount, 0.0f);

    m_prevTime = m_currTime;

    // reset currStopDuration
    m_currStopDuration = std::chrono::nanoseconds(0LL);
}

void Timer::resume() {
    if (!m_isPaused)
        return;

    m_isPaused = false;
    auto stopTimePoint = std::chrono::steady_clock::now();
    m_currStopDuration = stopTimePoint - m_prevTime;

    // accumulate the m_currStopDuration for total pause duration
    m_pauseDuration += m_currStopDuration;
}

void Timer::reset() {
    m_baseTime = std::chrono::steady_clock::now();
    m_prevTime = m_baseTime;
    m_currTime = m_baseTime;
    m_currStopDuration = std::chrono::nanoseconds(0LL);
    m_pauseDuration = std::chrono::nanoseconds(0LL);
    m_deltaTime = 0.0f;
}

} // namespace Common
