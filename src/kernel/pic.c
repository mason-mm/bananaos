/* Copyright (c) 2026 Mason Maday */

#include <kernel/io.h>
#include <kernel/pic.h>
#include <stdint.h>
#include <stdio.h>

#define PIC1_CMD  0x20u
#define PIC1_DATA 0x21u
#define PIC2_CMD  0xA0u
#define PIC2_DATA 0xA1u

#define ICW1_ICW4   0x01u
#define ICW1_INIT   0x10u
#define ICW4_8086   0x01u
#define PIC_CMD_EOI 0x20u

void pic_remap(uint8_t offset1, uint8_t offset2) {
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);

    outb(PIC1_CMD, ICW1_INIT | ICW1_ICW4);
    io_wait();
    outb(PIC2_CMD, ICW1_INIT | ICW1_ICW4);
    io_wait();

    outb(PIC1_DATA, offset1);
    io_wait();
    outb(PIC2_DATA, offset2);
    io_wait();

    outb(PIC1_DATA, 4u);
    io_wait();
    outb(PIC2_DATA, 2u);
    io_wait();

    outb(PIC1_DATA, ICW4_8086);
    io_wait();
    outb(PIC2_DATA, ICW4_8086);
    io_wait();

    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);

    kprintf("[PIC] Remapped IRQs 0..7 -> %u..%u and IRQs 8..15 -> %u..%u\n",
            (unsigned int)offset1, (unsigned int)(offset1 + 7u),
            (unsigned int)offset2, (unsigned int)(offset2 + 7u));
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8u) {
        outb(PIC2_CMD, PIC_CMD_EOI);
    }
    outb(PIC1_CMD, PIC_CMD_EOI);
}

void pic_set_mask(uint8_t irq) {
    uint16_t port = (irq < 8u) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)(1u << (irq % 8u));
    outb(port, (uint8_t)(inb(port) | bit));
}

void pic_clear_mask(uint8_t irq) {
    uint16_t port = (irq < 8u) ? PIC1_DATA : PIC2_DATA;
    uint8_t bit = (uint8_t)~(1u << (irq % 8u));
    outb(port, (uint8_t)(inb(port) & bit));
}
