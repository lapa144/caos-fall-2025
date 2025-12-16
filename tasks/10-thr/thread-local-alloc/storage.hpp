#pragma once

#include <cstddef>

struct alignas(64) Stat {
    size_t allocation_num{0};
    size_t bytes_allocated{0};
    unsigned char _pad[64 - 2 * sizeof(size_t)]{};

    void Record(size_t size) {
        ++allocation_num;
        bytes_allocated += size;
    }
};

static_assert(sizeof(Stat) == 64);

void* Alloc(size_t size, size_t alignment = alignof(std::max_align_t));
void Dealloc();

void OnThreadStart(Stat* stat);
void OnThreadStop();
