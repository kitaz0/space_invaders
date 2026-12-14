#include "err.h"
#include "util.h"

#include "common/log.h"
#include "common/string_util.h"

#include <sstream>

namespace D3D11 {
void handleHr(HRESULT hr, const char* at, const char* file, const char* func, long line) {
    if (FAILED(hr)) {
        LPWSTR details;
        FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS |
                          FORMAT_MESSAGE_ALLOCATE_BUFFER,
                      NULL, hr, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&details, 0,
                      NULL);
        std::wstringstream errMessage;
        errMessage << L"VideoCore Init error\n\n"
                   << L"[Error Code] 0x" << std::hex << std::uppercase << hr << L" ("
                   << ::D3D11::getWinErrorStr(hr) << L")\n\n"
                   << getErrMessage(at, file, func, line,
                                    ::Common::wstringToString(details).c_str());
        LOG_ERROR(Common::Logger::Class::VideoBackend, "{}",
                  ::Common::wstringToString(errMessage.str()));
        MessageBox(NULL, errMessage.str().c_str(), L"VideoCore Init error", MB_OK | MB_ICONWARNING);
    }
}

void handleD3DErr(const char* details) {
    std::wstringstream errMessage;
    errMessage << L"VideoCore Runtime error\n\n" << L"[Details]\n" << details;
    LOG_ERROR(Common::Logger::Class::VideoBackend, "{}",
              ::Common::wstringToString(errMessage.str()));
    MessageBox(NULL, errMessage.str().c_str(), L"VideoCore Runtime error", MB_OK | MB_ICONWARNING);
}

std::wstring getErrMessage(const char* at, const char* file, const char* func, long line,
                           const char* details) {
    std::wstringstream wss;
    wss << L"[Details]\n"
        << details << L"\n\n[@] \t" << at << L"\n"
        << L"[in] \t" << func << L"\n"
        << L"[File] \t" << file << L"\n"
        << L"[Line] \t" << std::dec << line << L"\n";

    return wss.str();
}

} // namespace D3D11