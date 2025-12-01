#include "mul8.hpp"
#include <stdint.h>

void SatMul8(float* f) {
    uint32_t u = *(uint32_t*)f;

    uint32_t sign = u & 0x80000000u;
    uint32_t exp = (u >> 23) & 0xffu;
    uint32_t frac = u & 0x7fffffu;

    if (exp == 0xffu) {
        return;
    }

    for (int i = 0; i < 3; ++i) {
        if (exp == 0u) {
            uint32_t mant = frac << 1;
            if (mant & 0x800000u) {
                exp = 1u;
                frac = mant & 0x7fffffu;
            } else {
                frac = mant;
            }
        } else {
            if (exp < 254u) {
                exp += 1u;
            } else {
                exp = 254u;
                frac = 0x7fffffu;
            }
        }
    }

    u = sign | (exp << 23) | frac;
    *(uint32_t*)f = u;
}
