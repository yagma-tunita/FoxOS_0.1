#ifndef __FOXOS_ARCH_IDT_H
#define __FOXOS_ARCH_IDT_H

#include "../../common/types.h"

typedef struct idt_entry {
    u16 base_low;
    u16 selector;
    u8 zero;
    u8 flags;
    u16 base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct idt_ptr {
    u16 limit;
    u32 base;
} __attribute__((packed)) idt_ptr_t;

extern void isr0(void);
extern void isr1(void);
extern void irq0(void);
extern void irq1(void);

void idt_init(void);
void idt_set_gate(u8 num, u32 base, u16 selector, u8 flags);

#endif