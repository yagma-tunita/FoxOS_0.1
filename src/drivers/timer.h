#ifndef __FOXOS_DRIVERS_TIMER_H
#define __FOXOS_DRIVERS_TIMER_H

#include "../common/types.h"
#include "../arch/include/idt.h"
#include "io.h"

#define TIMER_FREQUENCY 100

static volatile u32 system_ticks = 0;

static inline void timer_init(void) {
    u32 divisor = 1193180 / TIMER_FREQUENCY;
    outb(0x43, 0x36);
    outb(0x40, (u8)(divisor & 0xFF));
    outb(0x40, (u8)((divisor >> 8) & 0xFF));
    system_ticks = 0;
}

static inline void timer_handle_interrupt(void) {
    system_ticks++;
}

static inline u32 timer_get_ticks(void) {
    return system_ticks;
}

static inline void timer_sleep_ms(u32 ms) {
    u32 start = system_ticks;
    u32 target = start + (ms * TIMER_FREQUENCY / 1000);
    while (system_ticks < target) {
        __asm__ __volatile__("hlt");
    }
}

#endif