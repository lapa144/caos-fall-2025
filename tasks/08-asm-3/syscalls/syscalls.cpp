#include "syscalls.hpp"

#include <errno.h>
#include <sys/mman.h>

int Pipe2(int* pipes, int flags) {
    long ret;
    long flags64 = flags;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(293), "D"(pipes), "S"(flags64)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (int)ret;
}

int Open(const char* filename, int flags, mode_t mode) {
    long ret;
    long flags64 = flags;
    long mode64 = mode;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(2), "D"(filename), "S"(flags64), "d"(mode64)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (int)ret;
}

int Close(int fd) {
    long ret;
    long fd64 = fd;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(3), "D"(fd64)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (int)ret;
}

ssize_t Write(int fd, const char* buf, size_t count) {
    long ret;
    long fd64 = fd;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(1), "D"(fd64), "S"(buf), "d"(count)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (ssize_t)ret;
}

ssize_t Read(int fd, char* buf, size_t count) {
    long ret;
    long fd64 = fd;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(0), "D"(fd64), "S"(buf), "d"(count)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (ssize_t)ret;
}

void* MMap(void* mem, size_t len, int prot, int flags, int fd, off_t offset) {
    long ret;
    long prot64 = prot;
    long flags64 = flags;
    long fd64 = fd;
    long off64 = offset;

    register long r10_reg asm("r10") = flags64;
    register long r8_reg asm("r8") = fd64;
    register long r9_reg asm("r9") = off64;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(9), "D"(mem), "S"(len), "d"(prot64), "r"(r10_reg),
                   "r"(r8_reg), "r"(r9_reg)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return MAP_FAILED;
    }

    return (void*)ret;
}

int MUnMap(void* mem, size_t len) {
    long ret;

    asm volatile("syscall"
                 : "=a"(ret)
                 : "0"(11), "D"(mem), "S"(len)
                 : "rcx", "r11", "memory");

    if (ret < 0) {
        errno = -ret;
        return -1;
    }

    return (int)ret;
}
