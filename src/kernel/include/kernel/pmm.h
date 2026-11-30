/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_PMM_H
#define _KERNEL_PMM_H

#include <stdbool.h>
#include <stdint.h>

#define PMM_PAGE_SIZE 4096ULL

void pmm_init(void);
bool pmm_ready(void);

uint64_t pmm_alloc_page(void);
void pmm_free_page(uint64_t phys_addr);

uint64_t pmm_total_pages(void);
uint64_t pmm_free_pages(void);
uint64_t pmm_used_pages(void);
uint64_t pmm_hhdm_offset(void);

void* pmm_phys_to_virt(uint64_t phys_addr);
uint64_t pmm_virt_to_phys(const void* virt_addr);

#endif
