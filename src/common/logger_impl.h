#pragma once

#include "bounded_queue_mt.h"
#include "logger_backends.h"
#include "logger_entry.h"

#include <thread>

namespace Common::Logger {

class LoggerImpl {
  public:
    static LoggerImpl& getInstance() {
        static LoggerImpl logger;
        return logger;
    }

    ~LoggerImpl() = default;
    LoggerImpl(const LoggerImpl& other) = delete;
    LoggerImpl(const LoggerImpl&& other) = delete;
    LoggerImpl& operator=(const LoggerImpl& other) = delete;
    LoggerImpl& operator=(const LoggerImpl&& other) = delete;

    void start();

    void stop();

    void pushEntry(Level logLevel, Class logClass, const char* filename, const char* function,
                   uint32_t lineNumber, const std::string& msg, std::format_args&& args);

  private:
    LoggerImpl() = default;

  private:
    std::chrono::time_point<std::chrono::steady_clock> m_startTimepoint =
        std::chrono::steady_clock::now();
    ColorConsoleBackend m_colorConsolebackend;
    Common::MPSCQueue<Entry> m_queue;
    std::jthread m_backendThread;
};

} // namespace Common::Logger