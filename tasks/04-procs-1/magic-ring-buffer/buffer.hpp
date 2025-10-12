#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

#include <sys/errno.h>
#include <sys/mman.h>
#include <unused.hpp>  // TODO: remove before flight.

struct RingBuffer {
    using ElementType = int64_t;
    static constexpr size_t kPageSize = 1 << 12;

    static size_t CeilToPage(size_t n) {
        return (n + kPageSize - 1) & ~(kPageSize - 1);
    }

    static std::variant<RingBuffer, int> Create(size_t capacity) {
        if (capacity == 0) {
            return int(EINVAL);
        }

        RingBuffer rb;

        rb.map_size_ = CeilToPage(capacity * sizeof(ElementType));
        rb.cap_ = rb.map_size_ / sizeof(ElementType);
        rb.start_ = 0;
        rb.count_ = 0;

        void* reserve = mmap(nullptr, rb.map_size_ * 2, PROT_NONE,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (reserve == MAP_FAILED) {
            return int(errno);
        }

        void* first = mmap(reserve, rb.map_size_, PROT_READ | PROT_WRITE,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        if (first == MAP_FAILED) {
            int e = errno;
            munmap(reserve, rb.map_size_ * 2);
            return int(e);
        }

        rb.base_ = static_cast<ElementType*>(first);

        void* second_addr = (char*)rb.base_ + rb.map_size_;

        void* second = mremap(rb.base_, rb.map_size_, rb.map_size_,
                              MREMAP_MAYMOVE | MREMAP_DONTUNMAP | MREMAP_FIXED,
                              second_addr);
        if (second == MAP_FAILED) {
            int e = errno;
            munmap(rb.base_, rb.map_size_);
            munmap(reserve, rb.map_size_ * 2);
            return int(e);
        }

        return rb;
    }

    size_t Capacity() const {
        return cap_;
    }

    void PushBack(ElementType value) {
        base_[(start_ + count_) % cap_] = value;
        ++count_;
    }

    void PopBack() {
        --count_;
    }

    void PushFront(ElementType value) {
        start_ = (start_ + cap_ - 1) % cap_;
        base_[start_] = value;
        ++count_;
    }

    void PopFront() {
        start_ = (start_ + 1) % cap_;
        --count_;
    }

    std::span<ElementType> Data() {
        return std::span<ElementType>(base_ + start_, count_);
    }

  private:
    ElementType* base_;
    size_t map_size_;
    size_t cap_;
    size_t start_;
    size_t count_;
};
