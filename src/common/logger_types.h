#pragma once

#include <cstdint>

namespace Common::Logger {

enum class Level : uint8_t { Trace, Debug, Info, Warning, Error, Critical, Count };

enum class Class : uint8_t { Core, VideoBackend, Interpreter, Log, Count };

} // namespace Common::Logger