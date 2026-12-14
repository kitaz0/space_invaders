#pragma once

#include <string>
#include <windows.h>

namespace D3D11 {

void handleHr(HRESULT hr, const char* at, const char* file, const char* func, long line);
void handleD3DErr(const char* details);
std::wstring getErrMessage(const char* at, const char* file, const char* func, long line,
                           const char* details);

} // namespace D3D11

#if defined(DEBUG) | defined(_DEBUG)

#ifndef HR
#define HR(x) ::D3D11::handleHr(x, #x, __FILE__, __FUNCTION__, __LINE__)
#ifndef ERR
#define ERR(details) ::D3D11::handleD3DErr(details)
#endif

#endif
#else
#ifndef HR
#define HR(x) (x)
#endif
#ifndef ERR
#define ERR(details)
#endif
#endif