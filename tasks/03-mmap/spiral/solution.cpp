#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <sys/fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

using DataType = int32_t;

int main(int argc, char* argv[]) {
    if (argc != 4) {
        return -1;
    }

    const char* path = argv[1];

    errno = 0;
    char *e1 = nullptr, *e2 = nullptr;
    unsigned long rows_ul = std::strtoul(argv[2], &e1, 10);
    unsigned long cols_ul = std::strtoul(argv[3], &e2, 10);
    if (errno || !e1 || *e1 || !e2 || *e2 || rows_ul == 0 || cols_ul == 0) {
        return -1;
    }

    size_t rows = (size_t)rows_ul;
    size_t cols = (size_t)cols_ul;

    size_t cells = rows * cols;
    size_t bytes = cells * sizeof(DataType);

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

    DataType* a = (DataType*)mem;

    size_t top = 0, bottom = rows - 1, left = 0, right = cols - 1;
    DataType v = 1;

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