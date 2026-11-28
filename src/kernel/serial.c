/* Copyright (c) 2026 Mason Maday */

#include <kernel/serial.h>
#include <kernel/io.h>
#include <stdint.h>

static bool serial_ready = false;

static int is_transmit_empty(void) {
    return inb(COM1_PORT + 5) & 0x20;
}

bool serial_init(void) {
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x80);
    outb(COM1_PORT + 0, 0x01);
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x03);
    outb(COM1_PORT + 2, 0xC7);
    outb(COM1_PORT + 4, 0x0B);

    outb(COM1_PORT + 4, 0x1E);
    outb(COM1_PORT + 0, 0xAE);
    if (inb(COM1_PORT + 0) != 0xAE) {
        serial_ready = false;
        return false;
    }

    outb(COM1_PORT + 4, 0x0F);
    serial_ready = true;
    return true;
}

void serial_putc(char c) {
    if (!serial_ready) {
        return;
    }
    if (c == '\n') {
        while (!is_transmit_empty()) {
            io_wait();
        }
        outb(COM1_PORT, '\r');
    }
    while (!is_transmit_empty()) {
        io_wait();
    }
    outb(COM1_PORT, (uint8_t)c);
}

void serial_write(const char* data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        serial_putc(data[i]);
    }
}

void serial_puts(const char* s) {
    if (!s) {
        return;
    }
    while (*s) {
        serial_putc(*s++);
    }
}
