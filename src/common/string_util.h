#pragma once

#include <string>

namespace Common {

// TODO: cross platform solution ...
// https://learn.microsoft.com/en-us/cpp/text/how-to-convert-between-various-string-types?view=msvc-170
[[nodiscard]] std::string wstringToString(const std::wstring& wstr);
[[nodiscard]] std::wstring stringToWString(const std::string& str);

} // namespace Common