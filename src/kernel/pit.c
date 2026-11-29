/* Copyright (c) 2026 Mason Maday */

#include <kernel/io.h>
#include <kernel/pic.h>
#include <kernel/pit.h>
#include <stdio.h>

#define PIT_CH0_DATA 0x40u
#define PIT_CMD      0x43u
#define PIT_BASE_HZ  1193182u
#define PIT_CMD_MODE2_RATE_GEN 0x34u

static volatile uint64_t g_ticks = 0;
static uint32_t g_freq_hz = 100;

void pit_init(uint32_t frequency_hz) {
    if (frequency_hz == 0) {
        frequency_hz = 100;
    }

    uint32_t divisor = PIT_BASE_HZ / frequency_hz;
    if (divisor == 0) {
        divisor = 1;
    } else if (divisor > 0xFFFFu) {
        divisor = 0xFFFFu;
    }

    g_freq_hz = PIT_BASE_HZ / divisor;
    g_ticks = 0;

    outb(PIT_CMD, PIT_CMD_MODE2_RATE_GEN);
    outb(PIT_CH0_DATA, (uint8_t)(divisor & 0xFFu));
    outb(PIT_CH0_DATA, (uint8_t)((divisor >> 8) & 0xFFu));

    pic_clear_mask(0);
    kprintf("[PIT] Initialized channel 0 at ~%u Hz (divisor=%u)\n",
            (unsigned int)g_freq_hz, (unsigned int)divisor);
}

void pit_on_tick(void) {
    g_ticks++;
}

uint64_t pit_ticks(void) {
    return g_ticks;
}

uint32_t pit_frequency(void) {
    return g_freq_hz;
}

void pit_sleep_ticks(uint64_t ticks) {
    uint64_t target = g_ticks + ticks;
    while (g_ticks < target) {
        __asm__ volatile("sti; hlt");
    }
}
