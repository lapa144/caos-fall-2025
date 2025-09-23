#pragma once

#include <cerrno>
#include <cstring>
#include <string_view>
#include <unistd.h>
#include <vector>

struct BufWriter {
    BufWriter(int fd, size_t buf_capacity) : fd_(fd) {
        buf_.resize(buf_capacity);
        filled_ = 0;
    }

    // Non-copyable
    BufWriter(const BufWriter&) = delete;
    BufWriter& operator=(const BufWriter&) = delete;

    // Non-movable
    BufWriter(BufWriter&&) = delete;
    BufWriter& operator=(BufWriter&&) = delete;

    int Write(std::string_view data) {
        const char* p = data.data();
        size_t n = data.size();

        if (buf_.empty()) {
            while (n > 0) {
                ssize_t w = ::write(fd_, p, n);
                if (w > 0) {
                    p += (size_t)w;
                    n -= (size_t)w;
                } else if (w == -1 && errno == EINTR) {
                    continue;
                } else {
                    return -errno;
                }
            }
            return 0;
        }

        while (n > 0) {
            size_t space = buf_.size() - filled_;
            if (space == 0) {
                int rc = Flush();
                if (rc != 0) {
                    return rc;
                }
                space = buf_.size();
            }
            size_t take = (n < space) ? n : space;
            std::memcpy(buf_.data() + filled_, p, take);
            filled_ += take;
            p += take;
            n -= take;
        }
        return 0;
    }

    int Flush() {
        size_t off = 0;
        while (off < filled_) {
            ssize_t w = ::write(fd_, buf_.data() + off, filled_ - off);
            if (w > 0) {
                off += static_cast<size_t>(w);
            } else if (w == -1 && errno == EINTR) {
                continue;
            } else {
                return -errno;
            }
        }
        filled_ = 0;
        return 0;
    }

    ~BufWriter() {
        Flush();
    }

  private:
    int fd_;
    std::vector<char> buf_;
    size_t filled_;
};
