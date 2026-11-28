/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_SERIAL_H
#define _KERNEL_SERIAL_H

#include <stdbool.h>
#include <stddef.h>

#define COM1_PORT 0x3F8

bool serial_init(void);
void serial_putc(char c);
void serial_write(const char* data, size_t size);
void serial_puts(const char* s);

#endif
