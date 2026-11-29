/* Copyright (c) 2026 Mason Maday */

#ifndef _KERNEL_PIT_H
#define _KERNEL_PIT_H

#include <stdint.h>

void pit_init(uint32_t frequency_hz);
void pit_on_tick(void);
uint64_t pit_ticks(void);
uint32_t pit_frequency(void);
void pit_sleep_ticks(uint64_t ticks);

#endif
