#pragma once

#include <atomic>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

class RWLock {
  public:
    RWLock() = default;

    RWLock(const RWLock&) = delete;
    RWLock& operator=(const RWLock&) = delete;

    RWLock(RWLock&&) = delete;
    RWLock& operator=(RWLock&&) = delete;

    void ReadLock() {
        for (;;) {
            uint32_t s = state_.load(std::memory_order_acquire);
            if ((s & (kW | kWW)) == 0) {
                if (state_.compare_exchange_weak(s, s + 1,
                                                 std::memory_order_acquire,
                                                 std::memory_order_relaxed)) {
                    return;
                }
                continue;
            }
            FutexWait(s);
        }
    }

    void WriteLock() {
        wwait_.fetch_add(1, std::memory_order_acq_rel);
        state_.fetch_or(kWW, std::memory_order_acq_rel);

        for (;;) {
            uint32_t s = state_.load(std::memory_order_acquire);
            if ((s & (kRMask | kW)) == 0) {
                uint32_t desired = (s | kW);
                if (state_.compare_exchange_weak(s, desired,
                                                 std::memory_order_acquire,
                                                 std::memory_order_relaxed)) {
                    break;
                }
                continue;
            }
            FutexWait(s);
        }

        int left = wwait_.fetch_sub(1, std::memory_order_acq_rel) - 1;
        if (left == 0) {
            state_.fetch_and(~kWW, std::memory_order_release);
        }
    }

    bool ReadTryLock() {
        uint32_t s = state_.load(std::memory_order_acquire);
        while ((s & (kW | kWW)) == 0) {
            if (state_.compare_exchange_weak(s, s + 1,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
                return true;
            }
        }
        return false;
    }

    bool WriteTryLock() {
        uint32_t s = state_.load(std::memory_order_acquire);
        if ((s & (kRMask | kW | kWW)) != 0) {
            return false;
        }
        return state_.compare_exchange_strong(s, kW, std::memory_order_acquire,
                                              std::memory_order_relaxed);
    }

    void WriteUnlock() {
        int wc = wwait_.load(std::memory_order_acquire);
        uint32_t next = (wc > 0) ? kWW : 0;
        state_.store(next, std::memory_order_release);

        if (wc > 0) {
            FutexWake(1);
        } else {
            FutexWake(INT_MAX);
        }
    }

    void ReadUnlock() {
        uint32_t prev = state_.fetch_sub(1, std::memory_order_release);
        uint32_t now = prev - 1;
        if ((now & kRMask) == 0) {
            FutexWake(1);
        }
    }

  private:
    static constexpr uint32_t kRMask = (1u << 30) - 1;
    static constexpr uint32_t kW = 1u << 30;
    static constexpr uint32_t kWW = 1u << 31;

    void FutexWait(uint32_t expected) {
        for (;;) {
            int rc =
                (int)syscall(SYS_futex, (int*)(&state_), FUTEX_WAIT_PRIVATE,
                             (int)expected, nullptr, nullptr, 0);
            if (rc == 0) {
                return;
            }
            if (errno == EAGAIN) {
                return;
            }
            if (errno == EINTR) {
                continue;
            }
            return;
        }
    }

    void FutexWake(int count) {
        syscall(SYS_futex, (int*)(&state_), FUTEX_WAKE_PRIVATE, count, nullptr,
                nullptr, 0);
    }

    std::atomic<uint32_t> state_{0};
    std::atomic<int> wwait_{0};
};
