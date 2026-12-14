#pragma once

#include "timer.h"

namespace Common {

class Stopwatch {

  public:
    Stopwatch();

    void start();

    /*
     * @returns the duration between the last start call and this stop call in seconds
     * doesn't count paused time though
     */
    float stop();

    /*
     * @param threshhold in seconds
     *
     * @returns true if the total time the timer was up without any reset is greater than or equals
     * @param thresshold
     */
    bool hasElapsed(float threshhold);
    bool isPaused() const;

    void pause();

    void resume();

  private:
    Timer m_timer;
};

} // namespace Common
