#include "storage.hpp"

#include <cstddef>
#include <cstdint>

namespace {

constexpr size_t kCap = (1u << 20) + 4096;

alignas(64) thread_local unsigned char arena[kCap];
thread_local size_t off = 0;
thread_local Stat* st = nullptr;

static inline size_t AlignUp(size_t x, size_t a) {
    return (x + (a - 1)) & ~(a - 1);
}

}  // namespace

void* Alloc(size_t size, size_t alignment) {
    if (size == 0) {
        return nullptr;
    }

    if (alignment == 0) {
        alignment = 1;
    }

    size_t p = (alignment == 1) ? off : AlignUp(off, alignment);

    if (p + size > kCap) {
        return nullptr;
    }

    off = p + size;

    if (st) {
        ++st->allocation_num;
        st->bytes_allocated += size;
    }

    return arena + p;
}

void Dealloc() {
    off = 0;
    if (st) {
        st->allocation_num = 0;
        st->bytes_allocated = 0;
    }
}

void OnThreadStart(Stat* stat) {
    st = stat;
    Dealloc();
}

void OnThreadStop() {
    st = nullptr;
    off = 0;
}
