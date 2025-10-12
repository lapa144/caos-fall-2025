#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <unistd.h>
#include <variant>

#include <cstdio>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001
#endif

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

        int fd = memfd_create("magic-ring", MFD_CLOEXEC);
        if (fd < 0) {
            char name[64];
            std::snprintf(name, sizeof(name), "/magic_ring_%d_%p", getpid(),
                          (void*)&rb);
            fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
            if (fd < 0) {
                return int(errno);
            }
            shm_unlink(name);
        }
        if (ftruncate(fd, rb.map_size_) < 0) {
            int e = errno;
            close(fd);
            return int(e);
        }

        void* reserve = mmap(nullptr, rb.map_size_ * 2, PROT_NONE,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (reserve == MAP_FAILED) {
            int e = errno;
            close(fd);
            return int(e);
        }

        void* first = mmap(reserve, rb.map_size_, PROT_READ | PROT_WRITE,
                           MAP_SHARED | MAP_FIXED, fd, 0);
        if (first == MAP_FAILED) {
            int e = errno;
            munmap(reserve, rb.map_size_ * 2);
            close(fd);
            return int(e);
        }

        void* second =
            mmap(static_cast<char*>(reserve) + rb.map_size_, rb.map_size_,
                 PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        if (second == MAP_FAILED) {
            int e = errno;
            munmap(first, rb.map_size_);
            munmap(reserve, rb.map_size_ * 2);
            close(fd);
            return int(e);
        }

        close(fd);
        rb.base_ = static_cast<ElementType*>(first);
        return rb;
    }

    ~RingBuffer() {
        if (base_) {
            munmap(static_cast<void*>(base_), map_size_ * 2);
            base_ = nullptr;
        }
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
    ElementType* base_ = nullptr;
    size_t map_size_ = 0;
    size_t cap_ = 0;
    size_t start_ = 0;
    size_t count_ = 0;
};