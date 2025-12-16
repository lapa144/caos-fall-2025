#include "storage.hpp"

#include <cstddef>
#include <cstdint>

#include <sys/mman.h>

namespace {

constexpr size_t kArena = 1u << 20;
constexpr size_t kRaw = kArena * 2;

thread_local unsigned char* raw_ptr = nullptr;
thread_local size_t raw_size = 0;

thread_local unsigned char* begin_ptr = nullptr;
thread_local unsigned char* cur_ptr = nullptr;
thread_local unsigned char* end_ptr = nullptr;

thread_local Stat* stat_ptr = nullptr;

static uintptr_t AlignUp(uintptr_t x, size_t a) {
    return (x + (a - 1)) & ~(uintptr_t)(a - 1);
}

static void EnsureArena() {
    if (raw_ptr) {
        return;
    }
    void* p = ::mmap(nullptr, kRaw, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        raw_ptr = nullptr;
        raw_size = 0;
        begin_ptr = nullptr;
        cur_ptr = nullptr;
        end_ptr = nullptr;
        return;
    }
    raw_ptr = reinterpret_cast<unsigned char*>(p);
    raw_size = kRaw;

    uintptr_t raw_addr = reinterpret_cast<uintptr_t>(raw_ptr);
    uintptr_t arena_addr = AlignUp(raw_addr, kArena);
    begin_ptr = reinterpret_cast<unsigned char*>(arena_addr);
    cur_ptr = begin_ptr;
    end_ptr = begin_ptr + kArena;
}

}  // namespace

void* Alloc(size_t size, size_t alignment) {
    if (size == 0) {
        return nullptr;
    }

    if (!begin_ptr) {
        EnsureArena();
    }
    if (!begin_ptr) {
        return nullptr;
    }

    uintptr_t cur = reinterpret_cast<uintptr_t>(cur_ptr);
    uintptr_t aligned = AlignUp(cur, alignment);
    unsigned char* p = reinterpret_cast<unsigned char*>(aligned);

    if (p + size > end_ptr) {
        return nullptr;
    }

    cur_ptr = p + size;

    if (stat_ptr) {
        ++stat_ptr->allocation_num;
        stat_ptr->bytes_allocated += size;
    }

    return p;
}

void Dealloc() {
    if (begin_ptr) {
        cur_ptr = begin_ptr;
    }
    if (stat_ptr) {
        stat_ptr->allocation_num = 0;
        stat_ptr->bytes_allocated = 0;
    }
}

void OnThreadStart(Stat* stat) {
    stat_ptr = stat;
    if (stat_ptr) {
        stat_ptr->allocation_num = 0;
        stat_ptr->bytes_allocated = 0;
    }
    EnsureArena();
    if (begin_ptr) {
        cur_ptr = begin_ptr;
    }
}

void OnThreadStop() {
    if (raw_ptr) {
        ::munmap(raw_ptr, raw_size);
    }
    raw_ptr = nullptr;
    raw_size = 0;
    begin_ptr = nullptr;
    cur_ptr = nullptr;
    end_ptr = nullptr;
    stat_ptr = nullptr;
}
