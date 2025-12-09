#include "implication.hpp"

#include <thread>
#include <vector>

bool impl(bool a, bool b) {
    return !a || b;
}

struct FuncForcast {
    bool f0;
    bool f1;
};

void ComputeBlock(const std::vector<bool>& a, std::size_t start,
                  std::size_t end, FuncForcast& out) {
    bool x0 = false;
    bool x1 = true;

    for (std::size_t i = start; i < end; ++i) {
        x0 = impl(x0, a[i]);
        x1 = impl(x1, a[i]);
    }

    out.f0 = x0;
    out.f1 = x1;
}

bool Implication(const std::vector<bool>& input) {
    const std::size_t n = input.size();
    if (n == 0) {
        return true;
    }
    if (n == 1) {
        return input[0];
    }

    bool x = impl(input[0], input[1]);
    if (n == 2) {
        return x;
    }

    const std::size_t tail_start = 2;
    const std::size_t tail_len = n - tail_start;

    const std::size_t max_threads = 4;
    std::size_t blocks = std::min(max_threads, tail_len);

    std::vector<FuncForcast> funcs(blocks);
    std::vector<std::thread> threads;
    threads.reserve(blocks);

    std::size_t base = tail_len / blocks;
    std::size_t rem = tail_len % blocks;

    std::size_t cur = tail_start;
    for (std::size_t i = 0; i < blocks; ++i) {
        std::size_t block_size = base + (i < rem ? 1 : 0);
        std::size_t start = cur;
        std::size_t end = start + block_size;
        cur = end;

        threads.emplace_back(ComputeBlock, std::cref(input), start, end,
                             std::ref(funcs[i]));
    }

    for (auto& t : threads) {
        t.join();
    }

    bool res = x;
    for (std::size_t i = 0; i < blocks; ++i) {
        res = res ? funcs[i].f1 : funcs[i].f0;
    }

    return res;
}
