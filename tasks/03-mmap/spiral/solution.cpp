#include <__fwd/string.h>
#include <cstdint>
#include <string>
#include <sys/fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <unused.hpp>  // TODO: remove before flight.

using DataType = int32_t;

int main(int argc, char* argv[]) {
    if (argc != 4) {
        return -1;
    }
    const char* path = argv[1];

    int rows_l = argv[2];
    int cols_l = argv[3];

    size_t rows = (size_t)rows_l;
    size_t cols = (size_t)cols_l;

    size_t cells;
    size_t bytes;

    int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (fd == -1) {
        return 5;
    }
    if (ftruncate(fd, (off_t)bytes) == -1) {
        close(fd);
        return 6;
    }

    void* mem = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mem == MAP_FAILED) {
        close(fd);
        return 7;
    }

    int32_t* a = (int32_t*)mem;

    size_t top = 0, bottom = rows - 1, left = 0, right = cols - 1;
    int32_t v = 1;

    while (left <= right && top <= bottom) {
        for (size_t j = left; j <= right; ++j) {
            a[top * cols + j] = v++;
        }
        if (++top > bottom) {
            break;
        }

        for (size_t i = top; i <= bottom; ++i) {
            a[i * cols + right] = v++;
        }
        if (right-- == 0 || left > right) {
            break;
        }

        for (size_t j = right + 1; j-- > left;) {
            a[bottom * cols + j] = v++;
        }
        if (bottom-- == 0 || top > bottom) {
            break;
        }

        for (size_t i = bottom + 1; i-- > top;) {
            a[i * cols + left] = v++;
        }
        if (++left > right) {
            break;
        }
    }

    msync(mem, bytes, MS_SYNC);
    munmap(mem, bytes);
    close(fd);
    return 0;
}
