#include "c-strings.hpp"

#include <cstdlib>
#include <cstring>
#include <unused.hpp>  // TODO: remove before flight.

char* StrDup(const char* str) {
    size_t len = StrLen(str);
    char* dup = static_cast<char*>(std::malloc(len + 1));
    if (!dup) {
        return nullptr;
    }
    for (size_t i = 0; i < len; ++i) {
        dup[i] = str[i];
    }
    dup[len] = '\0';
    return dup;
}

char* StrNDup(const char* str, size_t limit) {
    size_t len = StrNLen(str, limit);
    char* dup = static_cast<char*>(std::malloc(len + 1));
    if (!dup) {
        return nullptr;
    }
    for (size_t i = 0; i < len; ++i) {
        dup[i] = str[i];
    }
    dup[len] = '\0';
    return dup;
}

char* AStrCat(const char* s1, const char* s2) {
    size_t len1 = StrLen(s1);
    size_t len2 = StrLen(s2);
    char* out = static_cast<char*>(std::malloc(len1 + len2 + 1));
    if (!out) {
        return nullptr;
    }

    for (size_t i = 0; i < len1; ++i) {
        out[i] = s1[i];
    }
    for (size_t j = 0; j < len2; ++j) {
        out[len1 + j] = s2[j];
    }
    out[len1 + len2] = '\0';
    return out;
}

void Deallocate(char* str) {
    std::free(str);
