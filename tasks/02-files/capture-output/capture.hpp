#pragma once
#include <cerrno>
#include <cstdio>
#include <string>
#include <string_view>
#include <unistd.h>
#include <utility>
#include <variant>

template <class F>
std::variant<std::pair<std::string, std::string>, int>
CaptureOutput(F&& f, std::string_view input) {
    int s0 = dup(0), s1 = dup(1), s2 = dup(2);
    if (s0 < 0 || s1 < 0 || s2 < 0) {
        int e = errno;
        if (s0 >= 0) {
            close(s0);
        }
        if (s1 >= 0) {
            close(s1);
        }
        if (s2 >= 0) {
            close(s2);
        }
        return e;
    }

    int in[2]{-1, -1}, out[2]{-1, -1}, errp[2]{-1, -1};

    if (pipe(in) == -1 || pipe(out) == -1 || pipe(errp) == -1) {
        int e = errno;

        if (in[0] != -1) {
            close(in[0]);
            close(in[1]);
        }
        if (out[0] != -1) {
            close(out[0]);
            close(out[1]);
        }
        if (errp[0] != -1) {
            close(errp[0]);
            close(errp[1]);
        }

        close(s0);
        close(s1);
        close(s2);
        return e;
    }

    const char* p = input.data();
    size_t left = input.size();

    while (left) {
        ssize_t w = write(in[1], p, left);
        if (w < 0) {
            int e = errno;
            close(in[0]);
            close(in[1]);
            close(out[0]);
            close(out[1]);
            close(errp[0]);
            close(errp[1]);
            close(s0);
            close(s1);
            close(s2);
            return e;
        }
        p += size_t(w);
        left -= size_t(w);
    }
    close(in[1]);

    if (dup2(in[0], 0) < 0 || dup2(out[1], 1) < 0 || dup2(errp[1], 2) < 0) {
        int e = errno;
        close(in[0]);
        if (out[1] >= 0) {
            close(out[1]);
        }
        if (errp[1] >= 0) {
            close(errp[1]);
        }
        close(out[0]);
        close(errp[0]);
        close(s0);
        close(s1);
        close(s2);
        return e;
    }
    close(in[0]);
    close(out[1]);
    close(errp[1]);

    std::forward<F>(f)();
    fflush(nullptr);

    int er = 0;
    if (dup2(s0, 0) < 0) {
        er = errno;
    }
    if (dup2(s1, 1) < 0 && !er) {
        er = errno;
    }
    if (dup2(s2, 2) < 0 && !er) {
        er = errno;
    }
    close(s0);
    close(s1);
    close(s2);
    if (er) {
        close(out[0]);
        close(errp[0]);
        return er;
    }

    auto read_all = [&](int fd) -> std::variant<std::string, int> {
        std::string s;
        s.reserve(65536);
        char b[4096];
        for (;;) {
            ssize_t r = read(fd, b, sizeof b);
            if (r > 0) {
                s.append(b, b + r);
            } else if (r == 0) {
                break;
            } else {
                return errno;
            }
        }
        return s;
    };

    auto so = read_all(out[0]);
    close(out[0]);
    auto se = read_all(errp[0]);
    close(errp[0]);
    if (std::holds_alternative<int>(so)) {
        return std::get<int>(so);
    }
    if (std::holds_alternative<int>(se)) {
        return std::get<int>(se);
    }
    return std::make_pair(std::move(std::get<std::string>(so)),
                          std::move(std::get<std::string>(se)));
}