#include "allocator.hpp"
#include <syscalls.hpp>
#include <type_traits>
#include <unused.hpp>

static constexpr size_t kPageSize = 1 << 12;

namespace {

struct Header {
    uint64_t size_given;
    uint64_t big_flag;
};

static inline size_t Align16(size_t x) {
    return (x + 15u) & ~size_t(15u);
}

static inline int ClassIndex(size_t need) {
    static const size_t cls[7] = {32, 64, 128, 256, 512, 1024, 2048};
    for (int i = 0; i < 7; ++i) {
        if (need <= cls[i]) {
            return i;
        }
    }
    return -1;
}

static inline size_t ClassSize(int idx) {
    static const size_t cls[7] = {32, 64, 128, 256, 512, 1024, 2048};
    return cls[idx];
}

struct FreeNode {
    FreeNode* next;
};

}  // namespace

struct AllocatorState {
    FreeNode* free_[7];

    AllocatorState()
        : free_{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr} {
    }

    void* Allocate(size_t size) {
        if (size == 0) {
            size = 16;
        }
        size = Align16(size);
        int ci = ClassIndex(size);
        if (ci < 0) {
            size_t total = sizeof(Header) + size;
            void* p = mmap(nullptr, total, PROT_READ | PROT_WRITE,
                           MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (p == MAP_FAILED) {
                return nullptr;
            }
            auto* h = (Header*)p;
            h->size_given = size;
            h->big_flag = 1;
            return (void*)((char*)p + sizeof(Header));
        }
        if (!free_[ci]) {
            size_t payload = ClassSize(ci);
            size_t chunk = sizeof(Header) + payload;
            size_t per = kPageSize / chunk;
            if (per == 0) {
                per = 1;
            }
            size_t total = per * chunk;
            void* page = mmap(nullptr, total, PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (page == MAP_FAILED) {
                return nullptr;
            }
            char* cur = (char*)page;
            for (size_t i = 0; i < per; ++i) {
                auto* h = (Header*)cur;
                h->size_given = payload;
                h->big_flag = 0;
                void* user = cur + sizeof(Header);
                auto* node = (FreeNode*)user;
                node->next = free_[ci];
                free_[ci] = node;
                cur += chunk;
            }
        }
        auto* node = free_[ci];
        free_[ci] = node->next;
        auto* h = (Header*)((char*)node - sizeof(Header));
        return (void*)node;
    }

    void Deallocate(void* ptr) {
        if (!ptr) {
            return;
        }
        auto* h = (Header*)((char*)ptr - sizeof(Header));
        if (h->big_flag) {
            size_t total = sizeof(Header) + (size_t)h->size_given;
            munmap((void*)h, total);
            return;
        }
        int ci = ClassIndex((size_t)h->size_given);
        auto* node = (FreeNode*)ptr;
        node->next = free_[ci];
        free_[ci] = node;
    }
};

static_assert(std::is_trivially_constructible_v<AllocatorState>);
static AllocatorState allocator;

void* Allocate(size_t size) {
    return allocator.Allocate(size);
}

void Deallocate(void* ptr) {
    allocator.Deallocate(ptr);
}
