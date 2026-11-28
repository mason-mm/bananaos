/* Copyright (c) 2026 Mason Maday */

#include <kernel/gdt.h>
#include <stdint.h>
#include <stdio.h>

struct __attribute__((packed)) gdt_descriptor {
    uint16_t size;
    uint64_t offset;
};

static uint64_t gdt_entries[3];
static struct gdt_descriptor gdt_ptr;

static void write_gdt_to_cpu(const struct gdt_descriptor* desc) {
    __asm__ volatile(
        "lgdt (%0)\n\t"
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        "movw %%ax, %%ss\n\t"
        :
        : "r"(desc)
        : "rax", "memory"
    );
}

void gdt_install(void) {
    gdt_entries[0] = 0x0000000000000000ULL;
    gdt_entries[1] = 0x00AF9A000000FFFFULL;
    gdt_entries[2] = 0x00CF92000000FFFFULL;

    gdt_ptr.size = (uint16_t)(sizeof(gdt_entries) - 1);
    gdt_ptr.offset = (uint64_t)(uintptr_t)&gdt_entries[0];

    write_gdt_to_cpu(&gdt_ptr);
    kprintf("[OK] GDT Installed at %p\n", (void*)(uintptr_t)gdt_ptr.offset);
}
