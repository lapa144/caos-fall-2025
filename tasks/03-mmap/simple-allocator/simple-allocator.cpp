#include "simple-allocator.hpp"

#include <syscalls.hpp>

#include <cstddef>
#include <sys/mman.h>
#include <type_traits>

struct AllocatorState {
    static constexpr size_t kBlockSize = 16;
    static constexpr size_t kPageSize = 1 << 12;
    static constexpr size_t kBlocksPerPage = kPageSize / kBlockSize;

    struct FreeNode {
        FreeNode* next;
    };

    FreeNode* head = nullptr;

    void* Allocate16() {
        if (head) {
            void* blk = head;
            head = head->next;
            return blk;
        }
        void* page = MMap(nullptr, kPageSize, PROT_READ | PROT_WRITE,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (page == MAP_FAILED) {
            return nullptr;
        }
        char* start = static_cast<char*>(page);
        for (size_t i = 0; i < kBlocksPerPage; ++i) {
            auto* now = reinterpret_cast<FreeNode*>(start + i * kBlockSize);
            now->next =
                (i + 1 < kBlocksPerPage)
                    ? reinterpret_cast<FreeNode*>(start + (i + 1) * kBlockSize)
                    : nullptr;
        }
        head = static_cast<FreeNode*>(page);
        void* blk = head;
        head = head->next;
        return blk;
    }

    void Deallocate(void* ptr) {
        if (!ptr) {
            return;
        }
        auto* node = static_cast<FreeNode*>(ptr);
        node->next = head;
        head = node;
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