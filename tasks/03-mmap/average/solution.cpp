#include <__ranges/data.h>
#include <cstdio>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unused.hpp>  // TODO: remove before flight.

using DataType = double;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return -1;
    }
    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        return -1;
    }

    struct stat st;
    if (fstat(fd, &st) == -1) {
        return -1;
    }

    auto data = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (data == MAP_FAILED) {
        return -1;
    }

    size_t size = st.st_size;

    const double* arr = static_cast<const double*>(data);
    size_t n = size / sizeof(double);

    long double sum = 0;

    for (size_t i = 0; i < n; ++i) {
        sum += arr[i];
    }
    double mean = sum / n;
    printf("%a\n", mean);

    munmap(data, size);
    close(fd);
}
