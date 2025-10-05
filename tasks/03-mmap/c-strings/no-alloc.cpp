#include "c-strings.hpp"

#include <unused.hpp>  // TODO: remove before flight.

size_t StrLen(const char* str) {
    size_t len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

size_t StrNLen(const char* str, size_t limit) {
    size_t len = 0;
    while (len < limit && str[len] != '\0') {
        len++;
    }
    return len;
}

int StrCmp(const char* lhs, const char* rhs) {
    int i = 0;
    while (lhs[i] != '\0' && rhs[i] != '\0') {
        if (lhs[i] != rhs[i]) {
            return lhs[i] - rhs[i];
        }
        i++;
    }
    return 0;
}

int StrNCmp(const char* lhs, const char* rhs, size_t limit) {
    size_t i = 0;
    while (i < limit && lhs[i] != '\0' && rhs[i] != '\0') {
        if (lhs[i] != rhs[i]) {
            return lhs[i] - rhs[i];
        }
        i++;
    }
    return 0;
}

char* StrCat(char* s1, const char* s2) {
    size_t len_s1 = StrLen(s1);
    int i = 0;
    while (s2[i] != '\0') {
        s1[len_s1 + i] = s2[i];
        i++;
    }
    s1[len_s1 + i] = '\0';
    return s1;
}

const char* StrStr(const char* haystack, const char* needle) {
    if (*needle == '\0') {
        return haystack;
    }

    for (const char* h = haystack; *h != '\0'; ++h) {
        const char* p1 = h;
        const char* p2 = needle;
        while (*p1 != '\0' && *p2 != '\0' && *p1 == *p2) {
            ++p1;
            ++p2;
        }
        if (*p2 == '\0') {
            return h;
        }
    }
    return nullptr;
}
