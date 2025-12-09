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
    bool f0 = false;
    bool f1 = true;

    for (std::size_t i = start; i < end; ++i) {
        bool v = a[i];
        bool nf0 = f0 ? v : true;
        bool nf1 = f1 ? v : true;
        f0 = nf0;
        f1 = nf1;
    }

    out.f0 = f0;
    out.f1 = f1;
}

bool Implication(const std::vector<bool>& input) {
    const std::size_t n = input.size();
    if (n == 0) {
        return true;
    }
    if (n == 1) {
        return input[0];
    }

    const std::size_t tail_start = 1;
    const std::size_t tail_len = n - tail_start;

    unsigned hw = std::thread::hardware_concurrency();
    if (hw == 0) {
        hw = 4;
    }
    std::size_t blocks = std::min<std::size_t>(hw, tail_len);

    if (blocks <= 1) {
        bool x = input[0];
        for (std::size_t i = 1; i < n; ++i) {
            x = impl(x, input[i]);
        }
        return x;
    }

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

    bool res = input[0];
    for (std::size_t i = 0; i < blocks; ++i) {
        res = res ? funcs[i].f1 : funcs[i].f0;
    }

    return res;
}
