#include "polish-compiler.hpp"

#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <sys/mman.h>
#include <type_traits>
#include <unistd.h>
#include <variant>
#include <vector>

using EvalFunc = uint64_t (*)(const PolishOp*, size_t, size_t, const uint64_t*);

static uint64_t EvalPolish(const PolishOp* program, size_t prog_len,
                           size_t nargs, const uint64_t* args) {
    std::vector<uint64_t> st;
    st.reserve(nargs + prog_len);

    for (size_t i = 0; i < nargs; ++i) {
        st.push_back(args[i]);
    }

    for (size_t i = 0; i < prog_len; ++i) {
        const PolishOp& op = program[i];
        std::visit(
            [&](auto const& insn) {
                using T = std::decay_t<decltype(insn)>;

                if constexpr (std::is_same_v<T, Push>) {
                    st.push_back(static_cast<uint64_t>(insn.value));
                } else if constexpr (std::is_same_v<T, Pop>) {
                    st.pop_back();
                } else if constexpr (std::is_same_v<T, Swap>) {
                    auto n = st.size();
                    std::swap(st[n - 1], st[n - 2]);
                } else if constexpr (std::is_same_v<T, Duplicate>) {
                    size_t n = st.size();
                    size_t idx = n - 1 - insn.from;
                    st.push_back(st[idx]);
                } else if constexpr (std::is_same_v<T, BinaryOp>) {
                    uint64_t rhs = st.back();
                    st.pop_back();
                    uint64_t lhs = st.back();
                    st.pop_back();
                    uint64_t res = 0;
                    switch (insn.kind) {
                    case BinaryOp::Add:
                        res = lhs + rhs;
                        break;
                    case BinaryOp::Sub:
                        res = lhs - rhs;
                        break;
                    case BinaryOp::Mult:
                        res = lhs * rhs;
                        break;
                    default:
                        break;
                    }

                    st.push_back(res);
                } else if constexpr (std::is_same_v<T, TraceElement>) {
                    size_t n = st.size();
                    size_t idx = n - 1 - insn.index;
                    uint64_t v = st[idx];
                    insn.trace_fn(insn.data, v);
                }
            },
            op);
    }

    return st.back();
}

struct PolishCompiler::Impl {
    std::vector<std::vector<PolishOp>> stored;

    static std::optional<long> validate(std::span<const PolishOp> program,
                                        size_t nargs) {
        long depth = static_cast<long>(nargs);

        for (const auto& op : program) {
            bool error = false;

            std::visit(
                [&](auto const& insn) {
                    using T = std::decay_t<decltype(insn)>;
                    if constexpr (std::is_same_v<T, Push>) {
                        ++depth;
                    } else if constexpr (std::is_same_v<T, Pop>) {
                        --depth;
                    } else if constexpr (std::is_same_v<T, Swap>) {
                        if (depth < 2) {
                            error = true;
                        }
                    } else if constexpr (std::is_same_v<T, Duplicate>) {
                        if (insn.from >= static_cast<size_t>(depth)) {
                            error = true;
                        } else {
                            ++depth;
                        }
                    } else if constexpr (std::is_same_v<T, BinaryOp>) {
                        if (depth < 2) {
                            error = true;
                        } else {
                            --depth;
                        }
                    } else if constexpr (std::is_same_v<T, TraceElement>) {
                        if (insn.index >= static_cast<size_t>(depth)) {
                            error = true;
                        }
                    }
                },
                op);

            if (error || depth < 0) {
                return std::nullopt;
            }
        }

        if (depth != 1) {
            return std::nullopt;
        }
        return depth;
    }

    void* Compile(std::span<const PolishOp> program, size_t nargs) {
        if (nargs > 6) {
            return nullptr;
        }

        auto ok = validate(program, nargs);
        if (!ok.has_value()) {
            return nullptr;
        }

        stored.emplace_back(program.begin(), program.end());
        auto& prog_copy = stored.back();
        const PolishOp* prog_ptr = prog_copy.data();
        size_t prog_len = prog_copy.size();

        std::vector<uint8_t> code;
        code.reserve(128);

        auto emit8 = [&](uint8_t b) { code.push_back(b); };
        auto emit64 = [&](uint64_t v) {
            for (int i = 0; i < 8; ++i) {
                emit8(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
            }
        };

        emit8(0x48);
        emit8(0x83);
        emit8(0xEC);
        emit8(56);

        emit8(0x48);
        emit8(0x89);
        emit8(0x3C);
        emit8(0x24);

        emit8(0x48);
        emit8(0x89);
        emit8(0x74);
        emit8(0x24);
        emit8(8);

        emit8(0x48);
        emit8(0x89);
        emit8(0x54);
        emit8(0x24);
        emit8(16);

        emit8(0x48);
        emit8(0x89);
        emit8(0x4C);
        emit8(0x24);
        emit8(24);

        emit8(0x4C);
        emit8(0x89);
        emit8(0x44);
        emit8(0x24);
        emit8(32);

        emit8(0x4C);
        emit8(0x89);
        emit8(0x4C);
        emit8(0x24);
        emit8(40);

        emit8(0x48);
        emit8(0xBF);
        emit64(reinterpret_cast<uint64_t>(prog_ptr));

        emit8(0x48);
        emit8(0xBE);
        emit64(static_cast<uint64_t>(prog_len));

        emit8(0x48);
        emit8(0xBA);
        emit64(static_cast<uint64_t>(nargs));

        emit8(0x48);
        emit8(0x89);
        emit8(0xE1);

        EvalFunc eval = &EvalPolish;

        emit8(0x48);
        emit8(0xB8);
        emit64(reinterpret_cast<uint64_t>(eval));

        emit8(0xFF);
        emit8(0xD0);

        emit8(0x48);
        emit8(0x83);
        emit8(0xC4);
        emit8(56);

        emit8(0xC3);

        long page = sysconf(_SC_PAGESIZE);
        if (page <= 0) {
            return nullptr;
        }

        size_t sz = code.size();
        size_t pagesize = static_cast<size_t>(page);
        size_t alloc = (sz + pagesize - 1) / pagesize * pagesize;

        void* mem = mmap(nullptr, alloc, PROT_READ | PROT_WRITE | PROT_EXEC,
                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (mem == MAP_FAILED) {
            return nullptr;
        }

        std::memcpy(mem, code.data(), sz);
        return mem;
    }
};

PolishCompiler::PolishCompiler() : impl_(std::make_unique<Impl>()) {
}

PolishCompiler::~PolishCompiler() = default;

void* PolishCompiler::Compile(std::span<const PolishOp> program, size_t nargs) {
    try {
        return impl_->Compile(program, nargs);
    } catch (...) {
        return nullptr;
    }
}
