/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_VMM_H
#define _KERNEL_VMM_H

#include <stdbool.h>
#include <stdint.h>

#define VMM_PAGE_SIZE 4096ULL

#define VMM_PRESENT    (1ULL << 0)
#define VMM_READ_WRITE (1ULL << 1)
#define VMM_USER       (1ULL << 2)
#define VMM_WRITE_THRU (1ULL << 3)
#define VMM_CACHE_DIS  (1ULL << 4)
#define VMM_NO_EXECUTE (1ULL << 63)

void vmm_init(void);
bool vmm_ready(void);

uint64_t vmm_get_kernel_pml4(void);
void vmm_switch_pml4(uint64_t pml4_phys);

bool vmm_map_page_in(uint64_t pml4_phys, uint64_t virt_addr, uint64_t phys_addr, uint64_t flags);
bool vmm_unmap_page_in(uint64_t pml4_phys, uint64_t virt_addr, bool free_phys);
uint64_t vmm_get_phys_in(uint64_t pml4_phys, uint64_t virt_addr);

bool vmm_map_page(uint64_t virt_addr, uint64_t phys_addr, uint64_t flags);
bool vmm_unmap_page(uint64_t virt_addr, bool free_phys);
uint64_t vmm_get_phys(uint64_t virt_addr);

void vmm_invlpg(uint64_t virt_addr);

#endif
