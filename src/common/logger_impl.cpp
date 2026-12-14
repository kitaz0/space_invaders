#include "logger_impl.h"

namespace Common::Logger {

void LoggerImpl::start() {

    auto run = [this](std::stop_token stopToken) {
        fputs("Start logger thread\n", stdout);
        Entry entry;
        while (!stopToken.stop_requested()) {
            if (m_queue.pop(entry))
                m_colorConsolebackend.write(entry);
        }
        fputs("End logger thread", stdout);
    };

    m_backendThread = std::jthread(run);
}

void LoggerImpl::stop() {
    m_backendThread.request_stop();
}

void LoggerImpl::pushEntry(Level logLevel, Class logClass, const char* filename,
                           const char* function, uint32_t lineNumber, const std::string& msg,
                           std::format_args&& args) {
    auto now = std::chrono::steady_clock::now();
    m_queue.emplace(now - m_startTimepoint, logLevel, logClass, filename, function, lineNumber,
                    std::vformat(msg, args));
}

} // namespace Common::Logger