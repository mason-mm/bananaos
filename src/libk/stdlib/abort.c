/* Copyright (c) 2026 Mason Maday */

#include <stdlib.h>

_Noreturn void abort(void) {
    __asm__ volatile("cli");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
