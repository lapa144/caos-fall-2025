#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iostream>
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
    std::vector<int> st;
    int cur = 0;

    while (cur != -1 || !st.empty()) {

        while (cur != -1) {

            st.push_back(cur);
            Node node;
            char buf[sizeof(Node)];

            ssize_t got = 0;
            off_t off = NODE_SIZE * cur;
            while (got < NODE_SIZE) {
                ssize_t r = pread(fd, buf + got, NODE_SIZE - got, off + got);
                if (r == 0) {
                    if (got == 0) {
                        std::cout << '\n';
                        close(fd);
                        return 0;
                    }
                    return -1;
                }
                if (r < 0) {
                    return -1;
                }
                got += r;
            }
            memcpy(&node, buf, NODE_SIZE);

            if (node.right_idx > 0) {
                cur = node.right_idx;
            } else {
                cur = -1;
            }
        }

        if (st.empty()) {
            break;
        }

        cur = st.back();
        st.pop_back();

        Node node;
        char buf[sizeof(Node)];

        ssize_t got = 0;
        off_t off = NODE_SIZE * cur;
        while (got < NODE_SIZE) {
            ssize_t r = pread(fd, buf + got, NODE_SIZE - got, off + got);
            if (r <= 0) {
                return -1;
            }
            got += r;
        }
        memcpy(&node, buf, NODE_SIZE);

        std::cout << node.key << " ";
        if (node.left_idx > 0) {
            cur = node.left_idx;
        } else {
            cur = -1;
        }
    }
    std::cout << '\n';
    close(fd);
    return 0;
}