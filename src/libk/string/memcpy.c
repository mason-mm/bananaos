/* Copyright (c) 2026 Mason Maday */

#include <string.h>
#include <stdint.h>

void* memcpy(void* restrict dest, const void* restrict src, size_t n) {
    uint8_t* pdest = (uint8_t*)dest;
    const uint8_t* psrc = (const uint8_t*)src;

    for (size_t i = 0; i < n; i++) {
        pdest[i] = psrc[i];
    }

    return dest;
}
