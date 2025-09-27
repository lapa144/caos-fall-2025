#include <iostream>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <unused.hpp>  // TODO: remove before flight.

int main(int argc, const char* argv[]) {
    if (argc < 2) {
        return -1;
    }

    for (int i = 1; i < argc; i++) {
        std::string path = argv[i];
        struct stat st;
        if (lstat(path.c_str(), &st) == -1) {
            if (errno == ENOENT || errno == ENOTDIR) {
                std::cout << path << " (missing)\n";
            } else {
                std::cout << path << "\n";
            }
            continue;
        }

        if (S_ISLNK(st.st_mode)) {
            struct stat tgt{};
            if (stat(path.c_str(), &tgt) == -1 &&
                (errno == ENOENT || errno == ENOTDIR)) {
                std::cout << path << " (broken symlink)\n";
            } else {
                std::cout << path << "\n";
            }
        } else {
            std::cout << path << "\n";
        }
    }
}
