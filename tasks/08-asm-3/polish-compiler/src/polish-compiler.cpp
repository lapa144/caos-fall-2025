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

struct PolishCompiler::Impl {
    struct ValidateResult {
        long max_depth;
        std::vector<long> depth_before;
    };

    static std::optional<ValidateResult>
    validate(std::span<const PolishOp> program, size_t nargs) {
        long depth = static_cast<long>(nargs);
        long max_depth = depth;
        std::vector<long> depth_before;
        depth_before.reserve(program.size());
        for (const auto& op : program) {
            depth_before.push_back(depth);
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
            if (depth > max_depth) {
                max_depth = depth;
            }
        }
        if (depth != 1) {
            return std::nullopt;
        }
        ValidateResult res{max_depth, std::move(depth_before)};
        return res;
    }

    void* Compile(std::span<const PolishOp> program, size_t nargs) {
        if (nargs > 6) {
            return nullptr;
        }

        auto v = validate(program, nargs);
        if (!v.has_value()) {
            return nullptr;
        }
        long max_depth = v->max_depth;
        const auto& depth_before = v->depth_before;

        if (max_depth < 1) {
            max_depth = 1;
        }

        uint32_t locals_bytes = static_cast<uint32_t>(max_depth * 8);
        uint32_t frame = (locals_bytes + 15u) & ~15u;

        std::vector<uint8_t> code;
        code.reserve(128 + program.size() * 16);

        auto emit8 = [&](uint8_t b) { code.push_back(b); };
        auto emit32 = [&](uint32_t v32) {
            for (int i = 0; i < 4; ++i) {
                emit8(static_cast<uint8_t>((v32 >> (i * 8)) & 0xFF));
            }
        };
        auto emit64 = [&](uint64_t v64) {
            for (int i = 0; i < 8; ++i) {
                emit8(static_cast<uint8_t>((v64 >> (i * 8)) & 0xFF));
            }
        };
        auto mov_rax_mrsp = [&](uint32_t off) {
            if (off == 0) {
                emit8(0x48);
                emit8(0x8B);
                emit8(0x04);
                emit8(0x24);
            } else {
                emit8(0x48);
                emit8(0x8B);
                emit8(0x84);
                emit8(0x24);
                emit32(off);
            }
        };
        auto mov_mrsp_rax = [&](uint32_t off) {
            if (off == 0) {
                emit8(0x48);
                emit8(0x89);
                emit8(0x04);
                emit8(0x24);
            } else {
                emit8(0x48);
                emit8(0x89);
                emit8(0x84);
                emit8(0x24);
                emit32(off);
            }
        };
        auto mov_rdx_mrsp = [&](uint32_t off) {
            if (off == 0) {
                emit8(0x48);
                emit8(0x8B);
                emit8(0x14);
                emit8(0x24);
            } else {
                emit8(0x48);
                emit8(0x8B);
                emit8(0x94);
                emit8(0x24);
                emit32(off);
            }
        };
        auto mov_mrsp_rdx = [&](uint32_t off) {
            if (off == 0) {
                emit8(0x48);
                emit8(0x89);
                emit8(0x14);
                emit8(0x24);
            } else {
                emit8(0x48);
                emit8(0x89);
                emit8(0x94);
                emit8(0x24);
                emit32(off);
            }
        };

        emit8(0x48);
        emit8(0x81);
        emit8(0xEC);
        emit32(frame);

        if (nargs > 0) {
            emit8(0x48);
            emit8(0x89);
            emit8(0x3C);
            emit8(0x24);
        }
        if (nargs > 1) {
            emit8(0x48);
            emit8(0x89);
            emit8(0x74);
            emit8(0x24);
            emit8(0x08);
        }
        if (nargs > 2) {
            emit8(0x48);
            emit8(0x89);
            emit8(0x54);
            emit8(0x24);
            emit8(0x10);
        }
        if (nargs > 3) {
            emit8(0x48);
            emit8(0x89);
            emit8(0x4C);
            emit8(0x24);
            emit8(0x18);
        }
        if (nargs > 4) {
            emit8(0x4C);
            emit8(0x89);
            emit8(0x44);
            emit8(0x24);
            emit8(0x20);
        }
        if (nargs > 5) {
            emit8(0x4C);
            emit8(0x89);
            emit8(0x4C);
            emit8(0x24);
            emit8(0x28);
        }

        for (size_t i = 0; i < program.size(); ++i) {
            const auto& op = program[i];
            long depth = depth_before[i];
            std::visit(
                [&](auto const& insn) {
                    using T = std::decay_t<decltype(insn)>;
                    if constexpr (std::is_same_v<T, Push>) {
                        uint32_t off = static_cast<uint32_t>(depth * 8);
                        emit8(0xB8);
                        emit32(insn.value);
                        mov_mrsp_rax(off);
                    } else if constexpr (std::is_same_v<T, Pop>) {
                    } else if constexpr (std::is_same_v<T, Swap>) {
                        uint32_t off_top =
                            static_cast<uint32_t>((depth - 1) * 8);
                        uint32_t off_prev =
                            static_cast<uint32_t>((depth - 2) * 8);
                        mov_rax_mrsp(off_top);
                        mov_rdx_mrsp(off_prev);
                        mov_mrsp_rax(off_prev);
                        mov_mrsp_rdx(off_top);
                    } else if constexpr (std::is_same_v<T, Duplicate>) {
                        uint32_t src_off =
                            static_cast<uint32_t>((depth - 1 - insn.from) * 8);
                        uint32_t dst_off = static_cast<uint32_t>(depth * 8);
                        mov_rax_mrsp(src_off);
                        mov_mrsp_rax(dst_off);
                    } else if constexpr (std::is_same_v<T, BinaryOp>) {
                        uint32_t lhs_off =
                            static_cast<uint32_t>((depth - 2) * 8);
                        uint32_t rhs_off =
                            static_cast<uint32_t>((depth - 1) * 8);
                        mov_rax_mrsp(lhs_off);
                        mov_rdx_mrsp(rhs_off);
                        switch (insn.kind) {
                        case BinaryOp::Add:
                            emit8(0x48);
                            emit8(0x01);
                            emit8(0xD0);
                            break;
                        case BinaryOp::Sub:
                            emit8(0x48);
                            emit8(0x29);
                            emit8(0xD0);
                            break;
                        case BinaryOp::Mult:
                            emit8(0x48);
                            emit8(0x0F);
                            emit8(0xAF);
                            emit8(0xC2);
                            break;
                        default:;
                        }
                        mov_mrsp_rax(lhs_off);
                    } else if constexpr (std::is_same_v<T, TraceElement>) {
                        uint32_t off =
                            static_cast<uint32_t>((depth - 1 - insn.index) * 8);
                        mov_rax_mrsp(off);
                        emit8(0x48);
                        emit8(0x89);
                        emit8(0xC6);
                        emit8(0x48);
                        emit8(0xBF);
                        emit64(reinterpret_cast<uint64_t>(insn.data));
                        emit8(0x48);
                        emit8(0xB8);
                        emit64(reinterpret_cast<uint64_t>(insn.trace_fn));
                        emit8(0xFF);
                        emit8(0xD0);
                    }
                },
                op);
        }

        mov_rax_mrsp(0);

        emit8(0x48);
        emit8(0x81);
        emit8(0xC4);
        emit32(frame);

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
