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
        return ValidateResult{max_depth, std::move(depth_before)};
    }

    void* Compile(std::span<const PolishOp> program, size_t nargs) {
        if (nargs > 6) {
            return nullptr;
        }

        auto v = validate(program, nargs);
        if (!v.has_value()) {
            return nullptr;
        }
        const auto& depth_before = v->depth_before;

        std::vector<uint8_t> code;
        code.reserve(128 + program.size() * 8);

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

        auto push_rdi = [&] { emit8(0x57); };
        auto push_rsi = [&] { emit8(0x56); };
        auto push_rdx = [&] { emit8(0x52); };
        auto push_rcx = [&] { emit8(0x51); };
        auto push_r8 = [&] {
            emit8(0x41);
            emit8(0x50);
        };
        auto push_r9 = [&] {
            emit8(0x41);
            emit8(0x51);
        };

        auto push_mem_rsp = [&](uint32_t off) {
            emit8(0xFF);
            if (off == 0) {
                emit8(0x34);
                emit8(0x24);
            } else if (off <= 127) {
                emit8(0x74);
                emit8(0x24);
                emit8(static_cast<uint8_t>(off));
            } else {
                emit8(0xB4);
                emit8(0x24);
                emit32(off);
            }
        };


        auto mov_rsi_mrsp = [&](uint32_t off) {
            emit8(0x48);
            emit8(0x8B);
            if (off == 0) {
                emit8(0x34);
                emit8(0x24);
            } else if (off <= 127) {
                emit8(0x74);
                emit8(0x24);
                emit8(static_cast<uint8_t>(off));
            } else {
                emit8(0xB4);
                emit8(0x24);
                emit32(off);
            }
        };

        if (nargs >= 1) {
            push_rdi();
        }
        if (nargs >= 2) {
            push_rsi();
        }
        if (nargs >= 3) {
            push_rdx();
        }
        if (nargs >= 4) {
            push_rcx();
        }
        if (nargs >= 5) {
            push_r8();
        }
        if (nargs >= 6) {
            push_r9();
        }

        for (size_t i = 0; i < program.size(); ++i) {
            const auto& op = program[i];
            long depth = depth_before[i];

            std::visit(
                [&](auto const& insn) {
                    using T = std::decay_t<decltype(insn)>;
                    if constexpr (std::is_same_v<T, Push>) {
                        emit8(0xB8);
                        emit32(insn.value);
                        emit8(0x50);
                    } else if constexpr (std::is_same_v<T, Pop>) {
                        emit8(0x58);
                    } else if constexpr (std::is_same_v<T, Swap>) {
                        emit8(0x58);
                        emit8(0x5A);
                        emit8(0x50);
                        emit8(0x52);
                    } else if constexpr (std::is_same_v<T, Duplicate>) {
                        uint32_t off = static_cast<uint32_t>(insn.from * 8);
                        push_mem_rsp(off);
                    } else if constexpr (std::is_same_v<T, BinaryOp>) {
                        emit8(0x5A);
                        emit8(0x58);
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
                        }
                        emit8(0x50);
                    } else if constexpr (std::is_same_v<T, TraceElement>) {
                        uint32_t off = static_cast<uint32_t>(insn.index * 8);
                        mov_rsi_mrsp(off);
                        emit8(0x48);
                        emit8(0xBF);
                        emit64(reinterpret_cast<uint64_t>(insn.data));

                        bool depth_even = (depth % 2 == 0);
                        if (depth_even) {
                            emit8(0x48);
                            emit8(0x83);
                            emit8(0xEC);
                            emit8(8);
                        }

                        emit8(0x48);
                        emit8(0xB8);
                        emit64(reinterpret_cast<uint64_t>(insn.trace_fn));
                        emit8(0xFF);
                        emit8(0xD0);

                        if (depth_even) {
                            emit8(0x48);
                            emit8(0x83);
                            emit8(0xC4);
                            emit8(8);
                        }
                    }
                },
                op);
        }

        emit8(0x58);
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
