#include "count-substrings.h"

#include <unused.hpp>  // TODO: remove before flight.

SubstringsCount CountSubstrings(const char* s) {
    SubstringsCount res;
    size_t i = 0;
    auto next = [&]() -> int {
        unsigned char ch = static_cast<unsigned char>(s[i]);
        if (ch == '\0') {
            return -1;
        }
        ++i;
        return ch;
    };

S_EE: {
    int ch = next();
    if (ch == -1) {
        goto END;
    }
    if (ch == 'o') {
        goto S_OE;
    }
    if (ch == 'r') {
        goto S_ER;
    }

    goto S_EE;
}

S_OE: {
    int ch = next();
    if (ch == -1) {
        goto END;
    }

    if (ch == 's') {
        res.os_num++;
        goto S_EE;
    }
    if (ch == 'o') {
        goto S_OE;
    }

    if (ch == 'r') {
        goto S_ER;
    }

    goto S_EE;
}

S_ER: {
    int ch = next();
    if (ch == -1) {
        goto END;
    }
    if (ch == 'o') {
        goto S_ORO;
    }
    if (ch == 'r') {
        goto S_ER;
    }
    goto S_EE;
}

S_ORO: {
    int ch = next();
    if (ch == -1) {
        goto END;
    }
    if (ch == 'p') {
        res.rop_num++;
        goto S_EE;
    }
    if (ch == 's') {
        res.os_num++;
        goto S_EE;
    }
    if (ch == 'o') {
        goto S_OE;
    }
    if (ch == 'r') {
        goto S_ER;
    }
    goto S_EE;
}

END: { return res; }
}

//https://disk.360.yandex.ru/i/MalbyfKRAzaeEA