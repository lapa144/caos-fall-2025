#pragma once

#include <atomic>
#include <cerrno>
#include <climits>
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
            for (int spin = 0; spin < kSpin; ++spin) {
                if (writers_waiting_.load(std::memory_order_acquire) == 0) {
                    int s = state_.load(std::memory_order_acquire);
                    if (s >= 0 &&
                        writers_waiting_.load(std::memory_order_acquire) == 0) {
                        int expected = s;
                        if (state_.compare_exchange_weak(
                                expected, s + 1, std::memory_order_acquire,
                                std::memory_order_relaxed)) {
                            return;
                        }
                    }
                }
                Relax();
            }

            int seq = readers_seq_.load(std::memory_order_relaxed);
            if (writers_waiting_.load(std::memory_order_acquire) == 0 &&
                state_.load(std::memory_order_acquire) >= 0) {
                continue;
            }

            readers_sleeping_.fetch_add(1, std::memory_order_acq_rel);
            seq = readers_seq_.load(std::memory_order_relaxed);
            if (writers_waiting_.load(std::memory_order_acquire) == 0 &&
                state_.load(std::memory_order_acquire) >= 0) {
                readers_sleeping_.fetch_sub(1, std::memory_order_acq_rel);
                continue;
            }

            FutexWait(&readers_seq_, seq);
            readers_sleeping_.fetch_sub(1, std::memory_order_acq_rel);
        }
    }

    void WriteLock() {
        writers_waiting_.fetch_add(1, std::memory_order_acq_rel);

        for (;;) {
            for (int spin = 0; spin < kSpin; ++spin) {
                int expected = 0;
                if (state_.compare_exchange_weak(expected, -1,
                                                 std::memory_order_acquire,
                                                 std::memory_order_relaxed)) {
                    writers_waiting_.fetch_sub(1, std::memory_order_acq_rel);
                    return;
                }
                Relax();
            }

            int seq = writers_seq_.load(std::memory_order_relaxed);
            if (state_.load(std::memory_order_acquire) == 0) {
                continue;
            }

            writers_sleeping_.fetch_add(1, std::memory_order_acq_rel);
            seq = writers_seq_.load(std::memory_order_relaxed);
            if (state_.load(std::memory_order_acquire) == 0) {
                writers_sleeping_.fetch_sub(1, std::memory_order_acq_rel);
                continue;
            }

            FutexWait(&writers_seq_, seq);
            writers_sleeping_.fetch_sub(1, std::memory_order_acq_rel);
        }
    }

    bool ReadTryLock() {
        if (writers_waiting_.load(std::memory_order_acquire) != 0) {
            return false;
        }
        int s = state_.load(std::memory_order_acquire);
        while (s >= 0 &&
               writers_waiting_.load(std::memory_order_acquire) == 0) {
            int expected = s;
            if (state_.compare_exchange_weak(expected, s + 1,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
                return true;
            }
            s = expected;
        }
        return false;
    }

    bool WriteTryLock() {
        int expected = 0;
        return state_.compare_exchange_strong(
            expected, -1, std::memory_order_acquire, std::memory_order_relaxed);
    }

    void WriteUnlock() {
        state_.store(0, std::memory_order_release);

        if (writers_waiting_.load(std::memory_order_acquire) > 0) {
            writers_seq_.fetch_add(1, std::memory_order_release);
            if (writers_sleeping_.load(std::memory_order_acquire) > 0) {
                FutexWake(&writers_seq_, 1);
            }
        } else {
            readers_seq_.fetch_add(1, std::memory_order_release);
            if (readers_sleeping_.load(std::memory_order_acquire) > 0) {
                FutexWake(&readers_seq_, INT_MAX);
            }
        }
    }

    void ReadUnlock() {
        int prev = state_.fetch_sub(1, std::memory_order_release);
        if (prev != 1) {
            return;
        }

        if (writers_waiting_.load(std::memory_order_acquire) > 0) {
            writers_seq_.fetch_add(1, std::memory_order_release);
            if (writers_sleeping_.load(std::memory_order_acquire) > 0) {
                FutexWake(&writers_seq_, 1);
            }
        }
    }

  private:
    static constexpr int kSpin = 200;

    static inline void Relax() {
#if defined(__x86_64__) || defined(__i386__)
        asm volatile("pause" ::: "memory");
#else
        asm volatile("" ::: "memory");
#endif
    }

    static int FutexWait(std::atomic<int>* addr, int expected) {
        for (;;) {
            int rc = (int)syscall(SYS_futex, (int*)addr, FUTEX_WAIT_PRIVATE,
                                  expected, nullptr, nullptr, 0);
            if (rc == 0) {
                return 0;
            }
            if (errno == EAGAIN) {
                return 0;
            }
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
    }

    static int FutexWake(std::atomic<int>* addr, int count) {
        return (int)syscall(SYS_futex, (int*)addr, FUTEX_WAKE_PRIVATE, count,
                            nullptr, nullptr, 0);
    }

    std::atomic<int> state_{0};
    std::atomic<int> writers_waiting_{0};
    std::atomic<int> readers_seq_{0};
    std::atomic<int> writers_seq_{0};
    std::atomic<int> readers_sleeping_{0};
    std::atomic<int> writers_sleeping_{0};
};
