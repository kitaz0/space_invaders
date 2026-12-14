#pragma once

#include "logger_entry.h"
#include "logger_filter.h"

namespace Common::Logger {

std::string formatTimestamp(std::chrono::nanoseconds timestamp);

class LogBackend {
  public:
    virtual void write(const Entry& entry) {};
};

class ColorConsoleBackend : public LogBackend {
  public:
    virtual void write(const Entry& entry) override;
};

} // namespace Common::Logger