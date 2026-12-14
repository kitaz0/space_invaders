#pragma once

#include "logger_types.h"

#include <chrono>
#include <cstdint>
#include <string>

namespace Common::Logger {

struct Entry {
    std::chrono::nanoseconds timestamp;
    Level logLevel;
    Class logClass;
    const char* filename;
    const char* function;
    uint32_t lineNumber;
    std::string msg;
};

} // namespace Common::Logger