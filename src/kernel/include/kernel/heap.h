/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_HEAP_H
#define _KERNEL_HEAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void heap_init(uint64_t initial_bytes, uint64_t max_bytes);
bool heap_ready(void);

void* kmalloc(size_t size);
void* kcalloc(size_t count, size_t size);
void* krealloc(void* ptr, size_t new_size);
void kfree(void* ptr);

uint64_t heap_used_bytes(void);
uint64_t heap_free_bytes(void);
uint64_t heap_capacity_bytes(void);

#endif
