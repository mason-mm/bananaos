/* Copyright (c) 2026 Mason Maday */

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <kernel/serial.h>
#include <kernel/fb.h>
#include <limine.h>
#include <kernel/gdt.h>
#include <kernel/idt.h>

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3)

void kmain(void) {
    serial_init();
    kprintf("\n\n[BananaOS] COM1 serial initialized (115200 8N1)\n");

    if (LIMINE_BASE_REVISION_SUPPORTED == false) {
        kprintf("[BananaOS] Error: Limine base revision not supported\n");
        abort();
    }

    fb_init();
    klog_ok("Initialized Limine framebuffer");

    gdt_install();
    klog_ok("Initialized x86_64 GDT");

    idt_install();
    klog_ok("Initialized IDT exception gates");

    klog_ok("BananaOS Initialized Successfully");
    kprintf("[BananaOS] Initialized Successfully.\n");

    for (;;) {
        __asm__ volatile("hlt");
    }
}
