#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <vector>

int main(int argc, const char* argv[]) {
    if (argc < 2) {
        return 0;
    }
    std::string base = argv[1];

    std::vector<std::pair<std::string, std::string>> st;
    st.push_back({base, ""});
    while (!st.empty()) {
        auto cur = st.back();
        st.pop_back();
        const std::string& abs_dir = cur.first;
        const std::string& rel_dir = cur.second;
        DIR* dir = opendir(abs_dir.c_str());
        if (!dir) {
            continue;
        }
        errno = 0;
        while (auto* e = readdir(dir)) {
            const char* name = e->d_name;
            if ((name[0] == '.' && name[1] == '\0') ||
                (name[0] == '.' && name[1] == '.' && name[2] == '\0')) {
                continue;
            }
            std::string rel = rel_dir.empty() ? name : rel_dir + "/" + name;
            std::string abs = abs_dir + "/" + name;

            unsigned char t = e->d_type;
            if (t == DT_UNKNOWN) {
                struct stat stbuf{};
                if (lstat(abs.c_str(), &stbuf) == -1) {
                    errno = 0;
                    continue;
                }
                if (S_ISDIR(stbuf.st_mode)) {
                    t = DT_DIR;
                } else if (S_ISLNK(stbuf.st_mode)) {
                    t = DT_LNK;
                } else {
                    t = DT_REG;
                }
            }
            bool hidden_name = (name[0] == '.');
            if (t == DT_DIR) {
                std::cout << "d " << rel << "/\n";
                st.push_back({abs, rel});
            } else if (t == DT_LNK) {
                std::cout << "l " << rel << "\n";
            } else if (t == DT_REG) {
                if (!hidden_name) {
                    std::cout << "f " << rel << "\n";
                }
            } else {
                continue;
            }
        }

        closedir(dir);
    }
    return 0;
}
