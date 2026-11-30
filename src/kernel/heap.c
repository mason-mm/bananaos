/* Copyright (c) 2026 Mason Maday */

#include <kernel/heap.h>
#include <kernel/pmm.h>
#include <kernel/vmm.h>
#include <stdio.h>
#include <string.h>

#define HEAP_VIRT_BASE  0xFFFFFFFFA0000000ULL
#define HEAP_ALIGN      16ULL
#define HEAP_MIN_SPLIT  32ULL

struct heap_block {
    size_t size;              /* Payload bytes (excludes this header) */
    bool free;
    struct heap_block* prev;
    struct heap_block* next;
};

static uint64_t g_heap_start = HEAP_VIRT_BASE;
static uint64_t g_heap_curr_end = HEAP_VIRT_BASE;
static uint64_t g_heap_max_end = HEAP_VIRT_BASE;
static struct heap_block* g_head = NULL;
static struct heap_block* g_tail = NULL;
static bool g_initialized = false;

static inline size_t align_up_size(size_t val, size_t align) {
    return (val + align - 1u) & ~(align - 1u);
}

static inline uint64_t align_up_u64(uint64_t val, uint64_t align) {
    return (val + align - 1ULL) & ~(align - 1ULL);
}

static void* block_payload(struct heap_block* blk) {
    return (void*)((uint8_t*)blk + sizeof(struct heap_block));
}

static struct heap_block* payload_to_block(void* ptr) {
    if (!ptr) {
        return NULL;
    }
    return (struct heap_block*)((uint8_t*)ptr - sizeof(struct heap_block));
}

static bool heap_grow_to(uint64_t target_end) {
    uint64_t aligned_target = align_up_u64(target_end, VMM_PAGE_SIZE);
    if (aligned_target > g_heap_max_end) {
        return false;
    }
    if (aligned_target <= g_heap_curr_end) {
        return true;
    }

    uint64_t old_end = g_heap_curr_end;
    uint64_t mapped_end = old_end;

    while (mapped_end < aligned_target) {
        uint64_t phys = pmm_alloc_page();
        if (phys == 0) {
            break;
        }
        if (!vmm_map_page(mapped_end, phys, VMM_READ_WRITE | VMM_NO_EXECUTE)) {
            pmm_free_page(phys);
            break;
        }
        mapped_end += VMM_PAGE_SIZE;
    }

    if (mapped_end == old_end) {
        return false;
    }

    g_heap_curr_end = mapped_end;
    size_t added_span = (size_t)(mapped_end - old_end);
    if (added_span <= sizeof(struct heap_block)) {
        return false;
    }

    struct heap_block* new_blk = (struct heap_block*)(uintptr_t)old_end;
    new_blk->size = added_span - sizeof(struct heap_block);
    new_blk->free = true;
    new_blk->prev = g_tail;
    new_blk->next = NULL;

    if (g_tail) {
        g_tail->next = new_blk;
    } else {
        g_head = new_blk;
    }
    g_tail = new_blk;

    /* Coalesce with previous block if it is also free */
    if (new_blk->prev && new_blk->prev->free) {
        struct heap_block* prev = new_blk->prev;
        prev->size += sizeof(struct heap_block) + new_blk->size;
        prev->next = new_blk->next;
        if (new_blk->next) {
            new_blk->next->prev = prev;
        } else {
            g_tail = prev;
        }
    }

    return true;
}

static void split_block(struct heap_block* blk, size_t needed_size) {
    size_t min_remainder = sizeof(struct heap_block) + HEAP_MIN_SPLIT;
    if (blk->size < needed_size + min_remainder) {
        return;
    }

    uint8_t* split_addr = (uint8_t*)block_payload(blk) + needed_size;
    struct heap_block* rem = (struct heap_block*)(uintptr_t)split_addr;
    rem->size = blk->size - needed_size - sizeof(struct heap_block);
    rem->free = true;
    rem->prev = blk;
    rem->next = blk->next;

    if (blk->next) {
        blk->next->prev = rem;
    } else {
        g_tail = rem;
    }
    blk->next = rem;
    blk->size = needed_size;
}

void heap_init(uint64_t initial_bytes, uint64_t max_bytes) {
    if (!pmm_ready() || !vmm_ready()) {
        kprintf("[HEAP] ERROR: PMM and VMM must be ready before heap_init\n");
        return;
    }

    if (initial_bytes < VMM_PAGE_SIZE * 4ULL) {
        initial_bytes = VMM_PAGE_SIZE * 4ULL; /* 16 KiB minimum */
    }
    if (max_bytes < initial_bytes) {
        max_bytes = initial_bytes;
    }

    g_heap_start = HEAP_VIRT_BASE;
    g_heap_curr_end = HEAP_VIRT_BASE;
    g_heap_max_end = align_up_u64(HEAP_VIRT_BASE + max_bytes, VMM_PAGE_SIZE);
    g_head = NULL;
    g_tail = NULL;
    g_initialized = false;

    if (!heap_grow_to(HEAP_VIRT_BASE + align_up_u64(initial_bytes, VMM_PAGE_SIZE))) {
        kprintf("[HEAP] ERROR: Initial heap mapping failed\n");
        return;
    }

    g_initialized = true;
    kprintf("[HEAP] Initialized at 0x%llx (%llu KiB initial, %llu KiB max)\n",
            (unsigned long long)g_heap_start,
            (unsigned long long)((g_heap_curr_end - g_heap_start) / 1024ULL),
            (unsigned long long)((g_heap_max_end - g_heap_start) / 1024ULL));
}

bool heap_ready(void) {
    return g_initialized;
}

void* kmalloc(size_t size) {
    if (!g_initialized || size == 0) {
        return NULL;
    }

    size_t aligned_size = align_up_size(size, HEAP_ALIGN);

    for (;;) {
        struct heap_block* curr = g_head;
        while (curr) {
            if (curr->free && curr->size >= aligned_size) {
                split_block(curr, aligned_size);
                curr->free = false;
                return block_payload(curr);
            }
            curr = curr->next;
        }

        uint64_t grow_step = (uint64_t)align_up_size(
            aligned_size + sizeof(struct heap_block) + VMM_PAGE_SIZE,
            VMM_PAGE_SIZE
        );
        if (grow_step < VMM_PAGE_SIZE * 4ULL) {
            grow_step = VMM_PAGE_SIZE * 4ULL;
        }

        if (!heap_grow_to(g_heap_curr_end + grow_step)) {
            return NULL;
        }
    }
}

void* kcalloc(size_t count, size_t size) {
    if (count == 0 || size == 0) {
        return NULL;
    }
    if (count > ((size_t)-1) / size) {
        return NULL; /* Overflow guard */
    }

    size_t total = count * size;
    void* ptr = kmalloc(total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void* krealloc(void* ptr, size_t new_size) {
    if (!ptr) {
        return kmalloc(new_size);
    }
    if (new_size == 0) {
        kfree(ptr);
        return NULL;
    }

    struct heap_block* blk = payload_to_block(ptr);
    size_t aligned_new = align_up_size(new_size, HEAP_ALIGN);

    if (blk->size >= aligned_new) {
        split_block(blk, aligned_new);
        return ptr;
    }

    void* next_ptr = kmalloc(new_size);
    if (!next_ptr) {
        return NULL;
    }

    size_t copy_len = (blk->size < new_size) ? blk->size : new_size;
    memcpy(next_ptr, ptr, copy_len);
    kfree(ptr);
    return next_ptr;
}

void kfree(void* ptr) {
    if (!g_initialized || !ptr) {
        return;
    }

    struct heap_block* blk = payload_to_block(ptr);
    blk->free = true;

    /* Coalesce with next block if free */
    if (blk->next && blk->next->free) {
        struct heap_block* nxt = blk->next;
        blk->size += sizeof(struct heap_block) + nxt->size;
        blk->next = nxt->next;
        if (nxt->next) {
            nxt->next->prev = blk;
        } else {
            g_tail = blk;
        }
    }

    /* Coalesce with previous block if free */
    if (blk->prev && blk->prev->free) {
        struct heap_block* prv = blk->prev;
        prv->size += sizeof(struct heap_block) + blk->size;
        prv->next = blk->next;
        if (blk->next) {
            blk->next->prev = prv;
        } else {
            g_tail = prv;
        }
    }
}

uint64_t heap_used_bytes(void) {
    uint64_t used = 0;
    for (struct heap_block* curr = g_head; curr; curr = curr->next) {
        if (!curr->free) {
            used += curr->size;
        }
    }
    return used;
}

uint64_t heap_free_bytes(void) {
    uint64_t free_b = 0;
    for (struct heap_block* curr = g_head; curr; curr = curr->next) {
        if (curr->free) {
            free_b += curr->size;
        }
    }
    return free_b;
}

uint64_t heap_capacity_bytes(void) {
    return g_heap_curr_end - g_heap_start;
}
