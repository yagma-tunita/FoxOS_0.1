#ifndef __FOXOS_DRIVERS_IO_H
#define __FOXOS_DRIVERS_IO_H

#include "../common/types.h"

static inline u8 inb(u16 port) {
    u8 ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(u16 port, u8 val) {
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

#endif