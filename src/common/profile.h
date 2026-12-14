#pragma once

#if defined(TRACY_ENABLE)
#include <tracy/Tracy.hpp>
#include <tracy/TracyD3D11.hpp>

// Workaround: constexpr auto line = __LINE__; should work according to spec, but doesn't with msvc
// https://stackoverflow.com/questions/57137351/line-is-not-constexpr-in-msvc
#define CAT(X, Y) CAT2(X, Y)
#define CAT2(X, Y) X##Y

#define USABLE_LINE CAT(__LINE__, U)
// Workaround: Here, we apply the workaround mentioned above
#pragma warning(push)
#pragma warning(disable : 4005) // macro redefinition (intended here as hotfix)
#define TracyLine USABLE_LINE
#pragma warning(pop)
#endif

// Switch to 'Profile' to enable PROFILING
//
// Enable/ Disable Tracy (in VS22)
// Project > (make sure you are editing 'PROFILE', e.g not 'Release') > Properties > C/C++ >
// Preprocessor > Preprocessor Definitions Add/ Remove entry 'TRACY_ENABLE'

#if defined(TRACY_ENABLE)
// using the tracy lib
#define PROFILE_BEGIN_SESSION(name)
#define PROFILE_END_SESSION()
#define PROFILE_FUNCTION() ZoneScoped
#define PROFILE_SCOPE(name) ZoneScopedN(name)
#define PROFILE_FRAME_MARK() FrameMark

#define PROFILE_D3D11_INIT(profileCtx, device, deviceCtx)                                          \
    (profileCtx) = TracyD3D11Context(device, deviceCtx)
#define PROFILE_D3D11_CLEAN(profileCtx) TracyD3D11Destroy(profileCtx)
#define PROFILE_D3D11_POLL_EVENTS(profileCtx) TracyD3D11Collect(profileCtx)
#define PROFILE_D3D11_SCOPE(profileCtx, name) TracyD3D11Zone(profileCtx, name)

#define PROFILE_SET_THREAD_NAME(name) tracy::SetThreadName(name)
#define PROFILE_LOCKABLE(type, varname) TracyLockable(type, varname)
#define PROFILE_LOCKABLE_BASE(type) LockableBase(type)

// overwrite new and delete for memory profiling
void* operator new(std::size_t count);
void operator delete(void* ptr) noexcept;

#else
#define PROFILE_BEGIN_SESSION(name)
#define PROFILE_END_SESSION()
#define PROFILE_SCOPE(name)
#define PROFILE_FUNCTION()
#define PROFILE_FRAME_MARK()

#define PROFILE_D3D11_INIT(profileCtx, device, deviceCtx)
#define PROFILE_D3D11_CLEAN(profileCtx)
#define PROFILE_D3D11_POLL_EVENTS(profileCtx)
#define PROFILE_D3D11_SCOPE(profileCtx, name)

#define PROFILE_SET_THREAD_NAME(name)
#define PROFILE_LOCKABLE(type, varname) type varname
#define PROFILE_LOCKABLE_BASE(type) type
#endif