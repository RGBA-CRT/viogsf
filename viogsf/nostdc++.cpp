#include <stdlib.h>
#include <new>

#if __cplusplus >= 201103L
#define __NOEXCEPT noexcept
#else
#define __NOEXCEPT
#endif

void* operator new(size_t size) {
    return malloc(size);
}

// void* operator new(unsigned int size) {
//     return malloc(size);
// }

void operator delete(void* ptr) __NOEXCEPT {
    free(ptr);
}

void* operator new[](size_t size) {
    return malloc(size);
}

void* operator new[](size_t size, const std::nothrow_t&) __NOEXCEPT{
    return malloc(size);
}

// void* operator new[](unsigned int size) {
//     return malloc(size);
// }

void operator delete[](void* ptr) __NOEXCEPT {
    free(ptr);
}

// C++14
void operator delete(void* ptr, size_t size) __NOEXCEPT {
    free(ptr);
}

void operator delete[](void* ptr, size_t size) __NOEXCEPT {
    free(ptr);
}
