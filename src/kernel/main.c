/* Copyright (c) 2026 Mason Maday */

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <kernel/serial.h>
#include <kernel/fb.h>
#include <kernel/gdt.h>
#include <kernel/idt.h>
#include <kernel/pic.h>
#include <kernel/pit.h>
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

    fb_init();
    klog_ok("Initialized Limine framebuffer");

    gdt_install();
    klog_ok("Installed x86_64 GDT");

    idt_install();
    pic_remap(PIC1_OFFSET, PIC2_OFFSET);
    klog_ok("Installed IDT and remapped 8259 PIC");

    pit_init(100);
    __asm__ volatile("sti");
    klog_ok("Started PIT timer (100 Hz) and interrupts");

    for (;;) {
        __asm__ volatile("hlt");
    }
}
