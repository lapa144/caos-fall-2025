#pragma once

#include <cstdint>
#include <numeric>
#include <ranges>
#include <sys/errno.h>
#include <unistd.h>
#include <unused.hpp>  // TODO: remove before flight.

template <class F>
uint64_t ReduceSeq(uint64_t from, uint64_t to, uint64_t init, F&& f) {
    int64_t acc = init;

    for (uint64_t x = from; x < to; ++x) {
        acc = f(acc, x);
    }
    return acc;
}

template <class F>
uint64_t ComputeChunk(uint64_t L, uint64_t R, F&& f) {
    if (L >= R) {
        return 0;
    }
    uint64_t res = L;
    for (uint64_t x = L + 1; x < R; ++x) {
        res = f(res, x);
    }
    return res;
}

inline std::pair<uint64_t, uint64_t> ChunkBounds(uint64_t from, uint64_t to,
                                                 size_t p, size_t i) {
    uint64_t n = (to > from) ? (to - from) : 0;
    uint64_t base = (p ? n / p : 0);
    uint64_t rem = (p ? n % p : 0);
    uint64_t start_off = i * base + (i < rem ? i : rem);
    uint64_t len = base + (i < rem ? 1 : 0);
    uint64_t L = from + start_off;
    uint64_t R = L + len;
    return {L, R};
}

template <class T>
bool WriteAll(int fd, const T& v) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
    size_t left = sizeof(T);
    while (left) {
        ssize_t w = std::write(fd, p, left);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        p += w;
        left -= (size_t)w;
    }
    return true;
}

template <class T>
bool ReadAll(int fd, T& v) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&v);
    size_t left = sizeof(T);
    while (left) {
        ssize_t r = std::read(fd, p, left);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (r == 0) {
            return false;
        }
        p += r;
        left -= (size_t)r;
    }
    return true;
}

uint64_t Reduce(uint64_t from, uint64_t to, uint64_t init, F&& f,
                size_t max_parallelism) {
    auto r = std::views::iota(from, to);
    uint64_t n = (to > from) ? (to - from) : 0;
    if (n == 0) {
        return init;
    }
    int p = std::min<uint64_t>(max_parallelism ? max_parallelism : 1, n);
    uint64_t acc = init;

    std::vector<int> rfd(p, -1), wfd(p, -1);
    std::vector<pid_t> pids;
    pids.reserve(p);

    for (size_t i = 0; i < p; ++i) {
        int fds[2];
        if (pipe(fds) < 0) {
            for (size_t j = 0; j < i; ++j) {
                if (rfd[j] != -1) {
                    close(rfd[j]);
                }
                if (wfd[j] != -1) {
                    close(wfd[j]);
                }
            }
            for (pid_t pid : pids) {
                int st;
                while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
                }
            }
            return ReduceSeq(from, to, init, f);
        }
        rfd[i] = fds[0];
        wfd[i] = fds[1];

        pid_t pid = fork();
        if (pid < 0) {
            close(rfd[i]);
            close(wfd[i]);
            for (size_t j = 0; j < i; ++j) {
                if (rfd[j] != -1) {
                    close(rfd[j]);
                }
                if (wfd[j] != -1) {
                    close(wfd[j]);
                }
            }
            for (pid_t pid2 : pids) {
                int st;
                while (waitpid(pid2, &st, 0) < 0 && errno == EINTR) {
                }
            }
            return ReduceSeq(from, to, init, f);
        }

        if (pid == 0) {
            for (size_t k = 0; k < i; ++k) {
                if (rfd[k] != -1) {
                    close(rfd[k]);
                }
                if (wfd[k] != -1) {
                    close(wfd[k]);
                }
            }

            auto [L, R] = ChunkBounds(from, to, p, i);
            uint64_t val = 0;
            bool has = (L < R);
            if (has) {
                val = ComputeChunk(L, R, f);
            }

            uint8_t flag = has ? 1u : 0u;
            bool ok = WriteAll<uint8_t>(wfd[i], flag) &&
                      (!has || WriteAll<uint64_t>(wfd[i], val));
            close(wfd[i]);
            _exit(ok ? 0 : 1);
        } else {
            pids.push_back(pid);

            close(wfd[i]);
            wfd[i] = -1;
        }
    }

    uint64_t acc = init;
    for (size_t i = 0; i < p; ++i) {
        uint8_t flag = 0;
        bool ok = ReadAll<uint8_t>(rfd[i], flag);
        uint64_t part = 0;
        if (ok && flag) {
            ok = ReadAll<uint64_t>(rfd[i], part);
        }
        close(rfd[i]);
        rfd[i] = -1;

        if (!ok) {

            for (size_t j = i + 1; j < p; ++j) {
                if (rfd[j] != -1) {
                    close(rfd[j]);
                }
            }
            for (pid_t pid : pids) {
                int st;
                while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
                }
            }
            return ReduceSeq(from, to, init, f);
        }
        if (flag) {
            acc = f(acc, part);
        }
    }

    for (pid_t pid : pids) {
        int st;
        while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
        }
    }
    return acc;
}
