#include "common/profile.h"

#if defined(TRACY_ENABLE)
void* operator new(std::size_t count) {
    auto ptr = malloc(count);
    TracyAllocN(ptr, count, "heap");
    return ptr;
}

void operator delete(void* ptr) noexcept {
    TracyFreeN(ptr, "heap");
    free(ptr);
}
#endif