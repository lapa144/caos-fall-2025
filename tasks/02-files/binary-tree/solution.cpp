#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iostream>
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

    const ssize_t NODE_SIZE = sizeof(Node);

    struct stat st{};
    if (fstat(fd, &st) != 0) {
        close(fd);
        return -1;
    }
    if (st.st_size % NODE_SIZE != 0) {
        close(fd);
        return -1;
    }
    const ssize_t N = st.st_size / NODE_SIZE;
    if (N == 0) {
        std::cout << '\n';
        close(fd);
        return 0;
    }

    std::vector<int> stck;
    int cur = 0;

    while (cur != -1 || !stck.empty()) {
        while (cur != -1) {
            if (cur < 0 || cur >= N) {
                cur = -1;
                break;
            }
            stck.push_back(cur);

            Node node;
            char buf[sizeof(Node)];
            off_t off = (off_t)NODE_SIZE * (off_t)cur;
            ssize_t bytes_read = pread(fd, buf, NODE_SIZE, off);
            if (bytes_read != NODE_SIZE) {
                close(fd);
                return -1;
            }
            memcpy(&node, buf, NODE_SIZE);

            if (node.right_idx > 0) {
                int next = node.right_idx - 1;
                cur = (next >= 0 && next < N) ? next : -1;
            } else {
                cur = -1;
            }
        }

        if (stck.empty()) {
            break;
        }

        cur = stck.back();
        stck.pop_back();
        if (cur < 0 || cur >= N) {
            cur = -1;
            continue;
        }

        Node node;
        char buf[sizeof(Node)];
        off_t off = (off_t)NODE_SIZE * (off_t)cur;
        ssize_t bytes_read = pread(fd, buf, NODE_SIZE, off);
        if (bytes_read != NODE_SIZE) {
            close(fd);
            return -1;
        }
        memcpy(&node, buf, NODE_SIZE);

        std::cout << node.key << " ";

        if (node.left_idx > 0) {
            int next = node.left_idx - 1;
            cur = (next >= 0 && next < N) ? next : -1;
        } else {
            cur = -1;
        }
    }

    std::cout << '\n';
    close(fd);
    return 0;
}