#include <cstdint>
#include <cstdio>
#include <sys/fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

struct Node {
    int32_t key;
    int32_t left_idx;
    int32_t right_idx;
};

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return -1;
    }

    int fd = open(argv[1], O_RDONLY);

    if (fd == -1) {
        return -1;
    }

    struct stat st{};
    if (fstat(fd, &st) == -1) {
        return -1;
    }

    size_t size = st.st_size;
    if (size == 0 || size % sizeof(Node) != 0) {
        return -1;
    }

    void* data = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (data == MAP_FAILED) {
        return -1;
    }

    Node* a = static_cast<Node*>(data);
    size_t n = size / sizeof(Node);

    std::vector<int32_t> stck;
    int32_t cur = 0;

    while (cur != -1 || !stck.empty()) {
        while (cur != -1) {
            if (cur < 0 || static_cast<size_t>(cur) >= n) {
                munmap(data, size);
                close(fd);
                return 6;
            }
            stck.push_back(cur);
            int32_t r = a[cur].right_idx;
            cur = (r == 0) ? -1 : r;
        }

        int32_t idx = stck.back();
        stck.pop_back();

        std::printf("%d ", a[idx].key);
        int32_t l = a[idx].left_idx;
        cur = (l == 0) ? -1 : l;
    }

    std::printf("\n");
    munmap(data, size);
    close(fd);
    return 0;
}