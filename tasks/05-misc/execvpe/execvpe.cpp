#include "execvpe.hpp"

#include <c-strings.hpp>
#include <syscalls.hpp>

#include <cerrno>
#include <linux/limits.h>

static const char* FindChar(const char* s, char ch) {
    while (*s && *s != ch) {
        ++s;
    }
    return (*s == ch) ? s : nullptr;
}

static void MemCopy(char* dst, const char* src, unsigned long n) {
    for (unsigned long i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
}

int ExecVPE(const char* file, const char** argv, const char** envp) {
    if (FindChar(file, '/')) {
        return ExecVE(file, argv, envp);
    }

    const char* path = nullptr;
    if (envp) {
        for (const char** e = envp; *e; ++e) {
            const char* s = *e;
            if (s[0] == 'P' && s[1] == 'A' && s[2] == 'T' && s[3] == 'H' &&
                s[4] == '=') {
                path = s + 5;
                break;
            }
        }
    }
    if (!path || !*path) {
        path = "/usr/local/bin:/bin:/usr/bin";
    }

    char buf[PATH_MAX + 1];
    const char* p = path;

    for (;;) {
        const char* colon = FindChar(p, ':');
        unsigned long dir_len =
            colon ? (unsigned long)(colon - p) : (unsigned long)StrLen(p);

        const char* dir = p;
        char dot = '.';
        if (dir_len == 0) {
            dir = &dot;
            dir_len = 1;
        }

        unsigned long file_len = (unsigned long)StrLen(file);
        unsigned long need = dir_len + 1 + file_len;

        if (need <= (unsigned long)PATH_MAX) {
            MemCopy(buf, dir, dir_len);
            buf[dir_len] = '/';
            MemCopy(buf + dir_len + 1, file, file_len);
            buf[dir_len + 1 + file_len] = '\0';

            if (ExecVE(buf, argv, envp) >= 0) {
                return 0;
            }
            if (Errno != ENOENT && Errno != ENOTDIR && Errno != EACCES) {
                return -1;
            }
        }

        if (!colon) {
            break;
        }
        p = colon + 1;
    }

    return -1;
}
