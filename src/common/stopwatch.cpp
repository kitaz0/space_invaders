#include "stopwatch.h"

namespace Common {
Stopwatch::Stopwatch() : m_timer() {}

void Stopwatch::start() {
    m_timer.reset();
}

float Stopwatch::stop() {
    return m_timer.getTotalTime();
}

bool Stopwatch::hasElapsed(float threshhold) {
    return m_timer.getTotalTime() >= threshhold;
}

bool Stopwatch::isPaused() const {
    return m_timer.isPaused();
}

void Stopwatch::pause() {
    // updated required for correct calculation
    m_timer.update();
    m_timer.pause();
}

void Stopwatch::resume() {
    m_timer.resume();
}
} // namespace Common