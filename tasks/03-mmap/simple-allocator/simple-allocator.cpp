#include "simple-allocator.hpp"
#include <cstddef>
#include <sys/mman.h>
#include <syscalls.hpp>
#include <type_traits>

struct AllocatorState {
    static constexpr size_t kBlockSize = 16;
    static constexpr size_t kPageSize = 1 << 12;
    static constexpr size_t kBlocksPerPage = kPageSize / kBlockSize;

    void* free_head;

    void* Allocate16() {
        if (free_head) {
            void* blk = free_head;
            free_head = *reinterpret_cast<void**>(free_head);
            return blk;
        }
        void* page = mmap(nullptr, kPageSize, PROT_READ | PROT_WRITE,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (page == MAP_FAILED) {
            return nullptr;
        }
        char* start = static_cast<char*>(page);
        for (size_t i = 0; i < kBlocksPerPage; ++i) {
            char* now = start + i * kBlockSize;
            char* next = (i + 1 < kBlocksPerPage)
                             ? (start + (i + 1) * kBlockSize)
                             : nullptr;
            *reinterpret_cast<void**>(now) = next;
        }
        free_head = page;
        void* blk = free_head;
        free_head = *reinterpret_cast<void**>(free_head);
        return blk;
    }

    void Deallocate(void* ptr) {
        if (!ptr) {
            return;
        }
        *reinterpret_cast<void**>(ptr) = free_head;
        free_head = ptr;
    }
};

static AllocatorState allocator_state_;
static_assert(std::is_trivially_constructible_v<AllocatorState>);

void* Allocate16() {
    return allocator_state_.Allocate16();
}

void Deallocate16(void* ptr) {
    allocator_state_.Deallocate(ptr);
}