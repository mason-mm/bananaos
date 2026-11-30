/* Copyright (c) 2026 Mason Maday */

#include <kernel/pmm.h>
#include <kernel/vmm.h>
#include <stdio.h>
#include <string.h>

#define PTE_ADDR_MASK 0x000FFFFFFFFFF000ULL
#define PTE_FLAGS_MASK (~PTE_ADDR_MASK)
#define PAGE_TABLE_ENTRIES 512ULL

#define IA32_EFER_MSR 0xC0000080U
#define IA32_EFER_NXE (1ULL << 11)

static uint64_t g_kernel_pml4_phys = 0;
static bool g_nxe_supported = false;
static bool g_initialized = false;

static inline uint64_t align_down_4k(uint64_t addr) {
    return addr & ~(VMM_PAGE_SIZE - 1ULL);
}

static inline uint64_t read_cr3(void) {
    uint64_t val;
    __asm__ volatile("mov %%cr3, %0" : "=r"(val));
    return val;
}

static inline void write_cr3(uint64_t val) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(val) : "memory");
}

static inline uint64_t read_msr(uint32_t msr) {
    uint32_t lo, hi;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline void write_msr(uint32_t msr, uint64_t val) {
    uint32_t lo = (uint32_t)(val & 0xFFFFFFFFULL);
    uint32_t hi = (uint32_t)(val >> 32);
    __asm__ volatile("wrmsr" : : "c"(msr), "a"(lo), "d"(hi) : "memory");
}

static bool cpu_supports_nx(void) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile(
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0x80000000U), "c"(0)
    );
    if (eax < 0x80000001U) {
        return false;
    }

    __asm__ volatile(
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0x80000001U), "c"(0)
    );
    return (edx & (1U << 20)) != 0;
}

static uint64_t* table_virt(uint64_t phys) {
    return (uint64_t*)pmm_phys_to_virt(phys & PTE_ADDR_MASK);
}

static uint64_t alloc_zeroed_table(void) {
    uint64_t phys = pmm_alloc_page();
    if (phys == 0) {
        return 0;
    }
    memset(table_virt(phys), 0, VMM_PAGE_SIZE);
    return phys;
}

static uint64_t sanitize_flags(uint64_t flags) {
    uint64_t clean = (flags & PTE_FLAGS_MASK) | VMM_PRESENT;
    if (!g_nxe_supported) {
        clean &= ~VMM_NO_EXECUTE;
    }
    return clean;
}

void vmm_invlpg(uint64_t virt_addr) {
    __asm__ volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}

void vmm_init(void) {
    if (!pmm_ready()) {
        kprintf("[VMM] ERROR: PMM must be initialized before VMM\n");
        return;
    }

    g_nxe_supported = cpu_supports_nx();
    if (g_nxe_supported) {
        uint64_t efer = read_msr(IA32_EFER_MSR);
        if ((efer & IA32_EFER_NXE) == 0) {
            write_msr(IA32_EFER_MSR, efer | IA32_EFER_NXE);
        }
    }

    g_kernel_pml4_phys = read_cr3() & PTE_ADDR_MASK;
    g_initialized = (g_kernel_pml4_phys != 0);

    kprintf("[VMM] Initialized: kernel PML4=0x%llx | NXE=%s\n",
            (unsigned long long)g_kernel_pml4_phys,
            g_nxe_supported ? "enabled" : "unavailable");
}

bool vmm_ready(void) {
    return g_initialized;
}

uint64_t vmm_get_kernel_pml4(void) {
    return g_kernel_pml4_phys;
}

void vmm_switch_pml4(uint64_t pml4_phys) {
    if (pml4_phys == 0) {
        return;
    }
    write_cr3((pml4_phys & PTE_ADDR_MASK) | (read_cr3() & ~PTE_ADDR_MASK));
}

bool vmm_map_page_in(uint64_t pml4_phys, uint64_t virt_addr, uint64_t phys_addr, uint64_t flags) {
    if (!g_initialized || pml4_phys == 0) {
        return false;
    }

    uint64_t v = align_down_4k(virt_addr);
    uint64_t p = align_down_4k(phys_addr);

    uint64_t pml4_idx = (v >> 39) & 0x1FFULL;
    uint64_t pdpt_idx = (v >> 30) & 0x1FFULL;
    uint64_t pd_idx   = (v >> 21) & 0x1FFULL;
    uint64_t pt_idx   = (v >> 12) & 0x1FFULL;

    uint64_t walk_flags = VMM_PRESENT | VMM_READ_WRITE | ((flags & VMM_USER) ? VMM_USER : 0);

    uint64_t* pml4 = table_virt(pml4_phys);
    uint64_t pdpt_phys = 0;
    if ((pml4[pml4_idx] & VMM_PRESENT) == 0) {
        pdpt_phys = alloc_zeroed_table();
        if (pdpt_phys == 0) {
            return false;
        }
        pml4[pml4_idx] = (pdpt_phys & PTE_ADDR_MASK) | walk_flags;
    } else {
        pdpt_phys = pml4[pml4_idx] & PTE_ADDR_MASK;
        if (flags & VMM_USER) {
            pml4[pml4_idx] |= VMM_USER;
        }
    }

    uint64_t* pdpt = table_virt(pdpt_phys);
    uint64_t pd_phys = 0;
    if ((pdpt[pdpt_idx] & VMM_PRESENT) == 0) {
        pd_phys = alloc_zeroed_table();
        if (pd_phys == 0) {
            return false;
        }
        pdpt[pdpt_idx] = (pd_phys & PTE_ADDR_MASK) | walk_flags;
    } else {
        pd_phys = pdpt[pdpt_idx] & PTE_ADDR_MASK;
        if (flags & VMM_USER) {
            pdpt[pdpt_idx] |= VMM_USER;
        }
    }

    uint64_t* pd = table_virt(pd_phys);
    uint64_t pt_phys = 0;
    if ((pd[pd_idx] & VMM_PRESENT) == 0) {
        pt_phys = alloc_zeroed_table();
        if (pt_phys == 0) {
            return false;
        }
        pd[pd_idx] = (pt_phys & PTE_ADDR_MASK) | walk_flags;
    } else {
        pt_phys = pd[pd_idx] & PTE_ADDR_MASK;
        if (flags & VMM_USER) {
            pd[pd_idx] |= VMM_USER;
        }
    }

    uint64_t* pt = table_virt(pt_phys);
    pt[pt_idx] = (p & PTE_ADDR_MASK) | sanitize_flags(flags);
    vmm_invlpg(v);
    return true;
}

bool vmm_unmap_page_in(uint64_t pml4_phys, uint64_t virt_addr, bool free_phys) {
    if (!g_initialized || pml4_phys == 0) {
        return false;
    }

    uint64_t v = align_down_4k(virt_addr);
    uint64_t pml4_idx = (v >> 39) & 0x1FFULL;
    uint64_t pdpt_idx = (v >> 30) & 0x1FFULL;
    uint64_t pd_idx   = (v >> 21) & 0x1FFULL;
    uint64_t pt_idx   = (v >> 12) & 0x1FFULL;

    uint64_t* pml4 = table_virt(pml4_phys);
    if ((pml4[pml4_idx] & VMM_PRESENT) == 0) {
        return false;
    }

    uint64_t* pdpt = table_virt(pml4[pml4_idx]);
    if ((pdpt[pdpt_idx] & VMM_PRESENT) == 0) {
        return false;
    }

    uint64_t* pd = table_virt(pdpt[pdpt_idx]);
    if ((pd[pd_idx] & VMM_PRESENT) == 0) {
        return false;
    }

    uint64_t* pt = table_virt(pd[pd_idx]);
    uint64_t entry = pt[pt_idx];
    if ((entry & VMM_PRESENT) == 0) {
        return false;
    }

    uint64_t phys = entry & PTE_ADDR_MASK;
    pt[pt_idx] = 0;
    vmm_invlpg(v);

    if (free_phys && phys != 0) {
        pmm_free_page(phys);
    }
    return true;
}

uint64_t vmm_get_phys_in(uint64_t pml4_phys, uint64_t virt_addr) {
    if (!g_initialized || pml4_phys == 0) {
        return 0;
    }

    uint64_t offset = virt_addr & (VMM_PAGE_SIZE - 1ULL);
    uint64_t v = align_down_4k(virt_addr);

    uint64_t pml4_idx = (v >> 39) & 0x1FFULL;
    uint64_t pdpt_idx = (v >> 30) & 0x1FFULL;
    uint64_t pd_idx   = (v >> 21) & 0x1FFULL;
    uint64_t pt_idx   = (v >> 12) & 0x1FFULL;

    uint64_t* pml4 = table_virt(pml4_phys);
    if ((pml4[pml4_idx] & VMM_PRESENT) == 0) {
        return 0;
    }

    uint64_t* pdpt = table_virt(pml4[pml4_idx]);
    if ((pdpt[pdpt_idx] & VMM_PRESENT) == 0) {
        return 0;
    }

    uint64_t* pd = table_virt(pdpt[pdpt_idx]);
    if ((pd[pd_idx] & VMM_PRESENT) == 0) {
        return 0;
    }

    uint64_t* pt = table_virt(pd[pd_idx]);
    uint64_t entry = pt[pt_idx];
    if ((entry & VMM_PRESENT) == 0) {
        return 0;
    }

    return (entry & PTE_ADDR_MASK) + offset;
}

bool vmm_map_page(uint64_t virt_addr, uint64_t phys_addr, uint64_t flags) {
    return vmm_map_page_in(g_kernel_pml4_phys, virt_addr, phys_addr, flags);
}

bool vmm_unmap_page(uint64_t virt_addr, bool free_phys) {
    return vmm_unmap_page_in(g_kernel_pml4_phys, virt_addr, free_phys);
}

uint64_t vmm_get_phys(uint64_t virt_addr) {
    return vmm_get_phys_in(g_kernel_pml4_phys, virt_addr);
}
