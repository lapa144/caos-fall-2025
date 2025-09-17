#include <cstdint>  // int64_t
#include <limits>
#include <unistd.h>  // read/write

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

void fib_build(int64_t* fib) {
    fib[0] = 0;
    fib[1] = 1;
    int cur = 2;
    while (true) {
        __int128 nxt = (__int128)fib[cur - 1] + (__int128)fib[cur - 2];
        if (nxt > std::numeric_limits<int64_t>::max()) {
            break;
        }
        fib[cur++] = (int64_t)nxt;
    }
    fib[cur] = -1;
}

void output_hex(int64_t v) {
    char out[64];
    int len = 0;
    if (v < 0) {
        out[len++] = '-';
        out[len++] = '1';
        out[len++] = '\n';
        WriteAll(1, out, len);
        return;
    }

    if (v == 0) {
        out[len++] = '0';
        out[len++] = '\n';
        WriteAll(1, out, len);
        return;
    }
    char tmp[32];
    int t = 0;
    int64_t u = (int64_t)v;
    while (u) {
        unsigned d = u & 0xF;
        tmp[t++] = (d < 10) ? '0' + d : 'a' + (d - 10);
        u >>= 4;
    }
    while (t--) {
        out[len++] = tmp[t];
    }
    out[len++] = '\n';
    WriteAll(1, out, len);
}

int main() {
    int64_t fib[100];
    fib_build(fib);

    char buf[4096];
    bool in_num = false;
    uint64_t acc = 0;
    auto process = [&](uint64_t x) {
        if (x == 0) {
            output_hex(-1);
            return;
        }
        int k = 0;
        while (fib[k + 1] != -1 && (uint64_t)fib[k + 1] <= x) {
            ++k;
        }
        int64_t ans = (int64_t)k - 1;
        output_hex(ans);
    };

    while (true) {
        int n = ReadAll(0, buf, sizeof(buf));
        if (n <= 0) {
            break;
        }
        for (int i = 0; i < n; i++) {
            char c = buf[i];
            if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                (c >= 'A' && c <= 'F')) {
                in_num = true;
                unsigned v = (c <= '9')   ? c - '0'
                             : (c <= 'F') ? 10 + c - 'A'
                                          : 10 + c - 'a';
                acc = (acc << 4) | v;
            } else {
                if (in_num) {
                    process(acc);
                    acc = 0;
                    in_num = false;
                }
            }
        }
    }
    if (in_num) {
        process(acc);
    }

    return 0;
}
