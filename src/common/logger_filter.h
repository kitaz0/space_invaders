#pragma once

#include "logger_types.h"

#define ALL_LOG_CLASSES() caseCls(Core) caseCls(VideoBackend) caseCls(Interpreter) caseCls(Log)

namespace Common::Logger {

const char* getLogLevelName(Level lvl);
const char* getLogClassName(Class cls);

} // namespace Common::Logger