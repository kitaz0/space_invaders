#pragma once

#include "logger_impl.h"

// void _log(const std::string& msg, std::format_args&& args)
//{
//	auto result = std::vformat(msg, args);
//	fputs(result.c_str(), stdout);
// }
//
// template <typename... Args>
// void log(const std::string& msg, Args... args)
//{
//	_log(msg, std::make_format_args(args...));
// }

namespace Common::Logger {

template <typename... Args>
void log(Level logLevel, Class logClass, const char* filename, const char* function,
         uint32_t lineNumber, const std::string& msg, Args... args) {
    LoggerImpl::getInstance().pushEntry(logLevel, logClass, filename, function, lineNumber, msg,
                                        std::make_format_args(args...));
}
} // namespace Common::Logger

// trims up to and including the last of ../, ..\, src/, src\ in a string
constexpr const char* trimSourcePath(std::string_view source) {
    const auto rfind = [source](const std::string_view match) {
        return source.rfind(match) == source.npos ? 0 : (source.rfind(match) + match.size());
    };
    auto idx = std::max({rfind("src/"), rfind("src\\"), rfind("../"), rfind("..\\")});
    return source.data() + idx;
}

#define LOG_TRACE(className, ...)                                                                  \
    Common::Logger::log(Common::Logger::Level::Trace, className, trimSourcePath(__FILE__),         \
                        __FUNCTION__, __LINE__, __VA_ARGS__)
#define LOG_DEBUG(className, ...)                                                                  \
    Common::Logger::log(Common::Logger::Level::Debug, className, trimSourcePath(__FILE__),         \
                        __FUNCTION__, __LINE__, __VA_ARGS__)
#define LOG_INFO(className, ...)                                                                   \
    Common::Logger::log(Common::Logger::Level::Info, className, trimSourcePath(__FILE__),          \
                        __FUNCTION__, __LINE__, __VA_ARGS__)
#define LOG_WARNING(className, ...)                                                                \
    Common::Logger::log(Common::Logger::Level::Warning, className, trimSourcePath(__FILE__),       \
                        __FUNCTION__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(className, ...)                                                                  \
    Common::Logger::log(Common::Logger::Level::Error, className, trimSourcePath(__FILE__),         \
                        __FUNCTION__, __LINE__, __VA_ARGS__)
#define LOG_CRITICAL(className, ...)                                                               \
    Common::Logger::log(Common::Logger::Level::Critical, className, trimSourcePath(__FILE__),      \
                        __FUNCTION__, __LINE__, __VA_ARGS__)