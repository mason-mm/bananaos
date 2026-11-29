/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_FB_H
#define _KERNEL_FB_H

#include <stdbool.h>
#include <stdint.h>

void fb_init(void);
bool fb_ready(void);
void fb_clear(uint32_t color);
void fb_putc(char c);
void fb_puts(const char* s);

void klog_ok(const char* msg);
void klog_info(const char* msg);
void klog_fail(const char* msg);

#endif
