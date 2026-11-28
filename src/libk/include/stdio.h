/* Copyright (c) 2026 Mason Maday */

#ifndef _LIBK_STDIO_H
#define _LIBK_STDIO_H

#include <stdarg.h>
#include <stddef.h>

int kvprintf(void (*putc_fn)(char), const char* restrict fmt, va_list args);
int kprintf(const char* restrict fmt, ...);

#endif
