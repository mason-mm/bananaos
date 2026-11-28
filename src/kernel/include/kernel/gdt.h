/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_GDT_H
#define _KERNEL_GDT_H

#define GDT_KERNEL_CODE_SEL 0x08
#define GDT_KERNEL_DATA_SEL 0x10

void gdt_install(void);

#endif
