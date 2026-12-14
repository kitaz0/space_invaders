#include "logger_backends.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace Common::Logger {

std::string formatTimestamp(std::chrono::nanoseconds timestamp) {
    // format the duration
    auto hours = std::chrono::duration_cast<std::chrono::hours>(timestamp);
    timestamp -= hours;

    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(timestamp);
    timestamp -= minutes;

    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(timestamp);
    timestamp -= seconds;

    auto milliSeconds = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp);

    return std::format("{:02}:{:02}:{:02}.{:03}", hours.count(), minutes.count(), seconds.count(),
                       milliSeconds.count());
}

void ColorConsoleBackend::write(const Entry& entry) {
    auto timestamp = formatTimestamp(entry.timestamp);
    auto& msg = entry.msg;
    auto logLevel = getLogLevelName(entry.logLevel);
    auto logClass = getLogClassName(entry.logClass);
    auto* filename = entry.filename;
    auto* function = entry.function;
    auto& lineNumber = entry.lineNumber;

    auto result = std::format("{} <{}>\t {} {}:{}:{} {}\n", timestamp.c_str(), logLevel, logClass,
                              filename, function, lineNumber, msg.c_str());

#ifdef _WIN32
    HANDLE console_handle = GetStdHandle(STD_ERROR_HANDLE);
    if (console_handle == INVALID_HANDLE_VALUE) {
        return;
    }

    CONSOLE_SCREEN_BUFFER_INFO original_info = {};
    GetConsoleScreenBufferInfo(console_handle, &original_info);

    WORD color = 0;
    switch (entry.logLevel) {
    case Level::Trace: // Grey
        color = FOREGROUND_INTENSITY;
        break;
    case Level::Debug: // Cyan
        color = FOREGROUND_GREEN | FOREGROUND_BLUE;
        break;
    case Level::Info: // Bright gray
        color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
        break;
    case Level::Warning: // Bright yellow
        color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        break;
    case Level::Error: // Bright red
        color = FOREGROUND_RED | FOREGROUND_INTENSITY;
        break;
    case Level::Critical: // Bright magenta
        color = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        break;
    case Level::Count:
        break;
    }

    SetConsoleTextAttribute(console_handle, color);
#else
    // set color
    const char* color = "";
    switch (entry.logLevel) {
    case Level::Trace: // Grey
        color = "\x1b[1;30m";
        break;
    case Level::Debug: // Cyan
        color = "\x1b[0;36m";
        break;
    case Level::Info: // Bright gray
        color = "\x1b[0;37m";
        break;
    case Level::Warning: // Bright yellow
        color = "\x1b[1;33m";
        break;
    case Level::Error: // Bright red
        color = "\x1b[1;31m";
        break;
    case Level::Critical: // Bright magenta
        color = "\x1b[1;35m";
        break;
    case Level::Count:
        break;
    }
    fputs(color, stderr);
#endif
    // print message
    fputs(result.c_str(), stdout);
}

} // namespace Common::Logger