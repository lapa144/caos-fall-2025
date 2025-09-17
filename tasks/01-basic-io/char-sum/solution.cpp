#include <cctype>  // std::isdigit
#include <unistd.h>

void WriteAll(int fd, const char* buf, size_t count) {
    size_t written = 0;
    while (written < count) {
        int w = static_cast<int>(write(fd, buf, count - written));
        if (w == -1) {
            return;
        }
        written += w;
        buf += w;
    }
}

ssize_t ReadAll(int fd, char* buf, size_t count) {
    size_t r = 0;
    while (r < count) {
        auto ret = read(fd, buf, count - r);
        if (ret == -1) {
            return -1;
        }
        if (ret == 0) {
            return r;
        }
        r += ret;
        buf += ret;
    }
    return r;
}

int main() {
    char buf[4096];
    unsigned long long sum = 0;
    while (true) {
        int n = ReadAll(0, buf, sizeof(buf));
        if (n <= 0) {
            break;
        }
        for (int i = 0; i < n; ++i) {
            char c = static_cast<char>(buf[i]);
            if (c >= '0' && c <= '9') {
                sum += c - '0';
            }
        }
    }
    char out[32];
    int len = 0;
    if (sum == 0) {
        out[len++] = '0';
    } else {
        char tmp[32];
        int t = 0;
        while (sum > 0) {
            tmp[t++] = char('0' + (sum % 10));
            sum /= 10;
        }
        while (t--) {
            out[len++] = tmp[t];
        }
    }
    out[len++] = '\n';
    WriteAll(1, out, static_cast<size_t>(len));
    return 0;
}
