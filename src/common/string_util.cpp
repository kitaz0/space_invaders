#include "string_util.h"

#include <iostream>
#include <vector>
#include <windows.h>

namespace Common {

std::string wstringToString(const std::wstring& wstr) {
    int strSize = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), NULL,
                                      0, NULL, NULL);

    // TODO: proper error handling
    if (strSize <= 0) {
        std::wcout << L"Attempt to convert " << L"L\"" << wstr << L"\"" << L"to " << "\"" << wstr
                   << "\"" << L" has failed" << std::endl;
        return "";
    }

    std::vector<char> str;
    str.resize(strSize);

    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), str.data(),
                        strSize, NULL, NULL);

    std::string res(str.data(), strSize);

    return res;
}

std::wstring stringToWString(const std::string& str) {
    // https://learn.microsoft.com/en-us/cpp/text/how-to-convert-between-various-string-types?view=msvc-170
    int wstrSize =
        MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), NULL, 0);

    // TODO: proper error handling
    if (wstrSize <= 0) {
        std::cout << "Attempt to convert "
                  << "\"" << str << "\""
                  << "to "
                  << "L\"" << str << "\""
                  << " has failed" << std::endl;
        return L"";
    }

    std::vector<wchar_t> wstr;
    wstr.resize(wstrSize);

    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), wstr.data(),
                        wstrSize);

    std::wstring res(wstr.data(), wstrSize);

    return res;
}

} // namespace Common