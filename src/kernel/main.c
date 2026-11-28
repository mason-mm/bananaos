/* Copyright (c) 2026 Mason Maday */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <limine.h>

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static void serial_puts(const char* s) {
    while (*s) {
        outb(0x3f8, (uint8_t)*s++);
    }
}

void kmain(void) {
    if (LIMINE_BASE_REVISION_SUPPORTED == false) {
        for (;;) {
            __asm__ volatile("hlt");
        }
    }

    serial_puts("BananaOS booted into kmain!\r\n");

    char buf[16];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, "BananaOS", 8);

    for (;;) {
        __asm__ volatile("hlt");
    }
}
