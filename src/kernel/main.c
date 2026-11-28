/* Copyright (c) 2026 Mason Maday */

#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <kernel/serial.h>
#include <limine.h>

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

void kmain(void) {
    serial_init();
    kprintf("\n\n[BananaOS] COM1 serial initialized (115200 8N1)\n");

    if (LIMINE_BASE_REVISION_SUPPORTED == false) {
        kprintf("[BananaOS] ERROR: Limine base revision not supported\n");
        abort();
    }

    char buf[16];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, "BananaOS", 8);
    kprintf("[BananaOS] Kernel entry at %p | buf=%s (len=%u)\n",
            (void*)kmain, buf, (unsigned int)strlen(buf));

    for (;;) {
        __asm__ volatile("hlt");
    }
}
