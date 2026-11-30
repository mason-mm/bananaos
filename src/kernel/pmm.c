/* Copyright (c) 2026 Mason Maday */

#include <kernel/pmm.h>
#include <limine.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_req = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_req = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};

static uint8_t* g_bitmap = NULL;
static uint64_t g_bitmap_bytes = 0;
static uint64_t g_total_pages = 0;
static uint64_t g_free_pages = 0;
static uint64_t g_hhdm_offset = 0;
static uint64_t g_next_hint = 1;
static bool g_initialized = false;

static inline uint64_t align_down_4k(uint64_t addr) {
    return addr & ~(PMM_PAGE_SIZE - 1ULL);
}

static inline uint64_t align_up_4k(uint64_t addr) {
    return (addr + PMM_PAGE_SIZE - 1ULL) & ~(PMM_PAGE_SIZE - 1ULL);
}

static inline void bitmap_set(uint64_t page) {
    g_bitmap[page >> 3] |= (uint8_t)(1u << (page & 7u));
}

static inline void bitmap_clear(uint64_t page) {
    g_bitmap[page >> 3] &= (uint8_t)~(1u << (page & 7u));
}

static inline bool bitmap_test(uint64_t page) {
    return (g_bitmap[page >> 3] & (uint8_t)(1u << (page & 7u))) != 0;
}

static void mark_region_free(uint64_t base, uint64_t length) {
    uint64_t start = align_up_4k(base);
    uint64_t end = align_down_4k(base + length);
    if (end <= start) {
        return;
    }

    for (uint64_t addr = start; addr < end; addr += PMM_PAGE_SIZE) {
        uint64_t page = addr / PMM_PAGE_SIZE;
        if (page == 0 || page >= g_total_pages) {
            continue;
        }
        if (bitmap_test(page)) {
            bitmap_clear(page);
            g_free_pages++;
        }
    }
}

static void mark_region_used(uint64_t base, uint64_t length) {
    uint64_t start = align_down_4k(base);
    uint64_t end = align_up_4k(base + length);
    if (end <= start) {
        return;
    }

    for (uint64_t addr = start; addr < end; addr += PMM_PAGE_SIZE) {
        uint64_t page = addr / PMM_PAGE_SIZE;
        if (page >= g_total_pages) {
            break;
        }
        if (!bitmap_test(page)) {
            bitmap_set(page);
            if (g_free_pages > 0) {
                g_free_pages--;
            }
        }
    }
}

void pmm_init(void) {
    if (memmap_req.response == NULL || hhdm_req.response == NULL) {
        kprintf("[PMM] ERROR: Missing Limine memmap or HHDM response\n");
        return;
    }

    struct limine_memmap_response* map = memmap_req.response;
    g_hhdm_offset = hhdm_req.response->offset;

    uint64_t max_addr = 0;
    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry* entry = map->entries[i];
        uint64_t top = entry->base + entry->length;
        if (top > max_addr) {
            max_addr = top;
        }
    }

    g_total_pages = align_up_4k(max_addr) / PMM_PAGE_SIZE;
    if (g_total_pages == 0) {
        kprintf("[PMM] ERROR: Zero physical pages detected\n");
        return;
    }

    g_bitmap_bytes = (g_total_pages + 7ULL) / 8ULL;
    uint64_t bitmap_alloc_size = align_up_4k(g_bitmap_bytes);

    uint64_t bitmap_phys = 0;
    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry* entry = map->entries[i];
        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }
        uint64_t start = align_up_4k(entry->base);
        uint64_t end = align_down_4k(entry->base + entry->length);
        if (end > start && (end - start) >= bitmap_alloc_size) {
            bitmap_phys = start;
            break;
        }
    }

    if (bitmap_phys == 0) {
        kprintf("[PMM] ERROR: No usable region large enough for bitmap (%llu bytes)\n",
                (unsigned long long)g_bitmap_bytes);
        return;
    }

    g_bitmap = (uint8_t*)(uintptr_t)(bitmap_phys + g_hhdm_offset);

    /* Start with all pages marked as used/reserved */
    memset(g_bitmap, 0xFF, (size_t)g_bitmap_bytes);
    g_free_pages = 0;

    /* Release usable RAM regions */
    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry* entry = map->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            mark_region_free(entry->base, entry->length);
        }
    }

    /* Reserve page 0 and the bitmap's own frames */
    mark_region_used(0, PMM_PAGE_SIZE);
    mark_region_used(bitmap_phys, bitmap_alloc_size);

    g_next_hint = 1;
    g_initialized = true;

    kprintf("[PMM] Initialized: %llu MiB total (%llu free pages), bitmap at 0x%llx (HHDM=0x%llx)\n",
            (unsigned long long)((g_total_pages * PMM_PAGE_SIZE) / (1024ULL * 1024ULL)),
            (unsigned long long)g_free_pages,
            (unsigned long long)bitmap_phys,
            (unsigned long long)g_hhdm_offset);
}

bool pmm_ready(void) {
    return g_initialized;
}

uint64_t pmm_alloc_page(void) {
    if (!g_initialized || g_free_pages == 0) {
        return 0;
    }

    for (uint64_t i = 0; i < g_total_pages; i++) {
        uint64_t page = (g_next_hint + i) % g_total_pages;
        if (page == 0) {
            continue;
        }
        if (!bitmap_test(page)) {
            bitmap_set(page);
            g_free_pages--;
            g_next_hint = (page + 1) % g_total_pages;
            if (g_next_hint == 0) {
                g_next_hint = 1;
            }
            return page * PMM_PAGE_SIZE;
        }
    }

    return 0;
}

void pmm_free_page(uint64_t phys_addr) {
    if (!g_initialized || phys_addr == 0) {
        return;
    }
    if ((phys_addr & (PMM_PAGE_SIZE - 1ULL)) != 0) {
        return;
    }

    uint64_t page = phys_addr / PMM_PAGE_SIZE;
    if (page == 0 || page >= g_total_pages) {
        return;
    }

    if (bitmap_test(page)) {
        bitmap_clear(page);
        g_free_pages++;
        if (page < g_next_hint) {
            g_next_hint = page;
        }
    }
}

uint64_t pmm_total_pages(void) {
    return g_total_pages;
}

uint64_t pmm_free_pages(void) {
    return g_free_pages;
}

uint64_t pmm_used_pages(void) {
    return (g_total_pages >= g_free_pages) ? (g_total_pages - g_free_pages) : 0;
}

uint64_t pmm_hhdm_offset(void) {
    return g_hhdm_offset;
}

void* pmm_phys_to_virt(uint64_t phys_addr) {
    return (void*)(uintptr_t)(phys_addr + g_hhdm_offset);
}

uint64_t pmm_virt_to_phys(const void* virt_addr) {
    uint64_t addr = (uint64_t)(uintptr_t)virt_addr;
    return (addr >= g_hhdm_offset) ? (addr - g_hhdm_offset) : 0;
}
