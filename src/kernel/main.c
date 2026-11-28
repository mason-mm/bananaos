/* Copyright (c) 2026 Mason Maday */

#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <kernel/serial.h>
#include <limine.h>
#include <kernel/gdt.h>
#include <kernel/idt.h>

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

void kmain(void) {
    serial_init();
    kprintf("\n\n[OK] COM1 serial initialized (115200 8N1)\n");

    if (LIMINE_BASE_REVISION_SUPPORTED == false) {
        kprintf("[FAILED] Limine base revision not supported\n");
        abort();
    }

    char buf[16];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, "BananaOS", 8);
    kprintf("[OK] Kernel entry at %p | buf=%s (len=%u)\n",
            (void*)kmain, buf, (unsigned int)strlen(buf));

    gdt_install();
    idt_install();

    for (;;) {
        __asm__ volatile("hlt");
    }
}
