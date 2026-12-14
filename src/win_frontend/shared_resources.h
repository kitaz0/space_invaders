#pragma once

#include <mutex>

struct SharedResources {
    bool processed = false;
    bool ready = false;
    std::mutex mtx;
    std::condition_variable cv;
};