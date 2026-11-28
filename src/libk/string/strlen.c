/* Copyright (c) 2026 Mason Maday */

#include <string.h>

size_t strlen(const char* s) {
    size_t len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}
