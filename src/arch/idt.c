#include "include/idt.h"
#include "../../libc/string.h"
#include "../../common/types.h"

idt_entry_t idt[256];
idt_ptr_t idt_ptr;

void idt_set_gate(u8 num, u32 base, u16 selector, u8 flags) {
    idt[num].base_low = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].flags = flags;
}

void idt_init(void) {
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base = (u32)&idt;
    memset(&idt, 0, sizeof(idt));

    // Remap PIC
    __asm__ __volatile__(
        "mov $0x11, %%al\n"
        "out %%al, $0x20\n"
        "mov $0x20, %%al\n"
        "out %%al, $0x21\n"
        "mov $0x04, %%al\n"
        "out %%al, $0x21\n"
        "mov $0x01, %%al\n"
        "out %%al, $0x21\n"
        "mov $0x11, %%al\n"
        "out %%al, $0xA0\n"
        "mov $0x28, %%al\n"
        "out %%al, $0xA1\n"
        "mov $0x02, %%al\n"
        "out %%al, $0xA1\n"
        "mov $0x01, %%al\n"
        "out %%al, $0xA1\n"
        "mov $0x00, %%al\n"
        "out %%al, $0x21\n"
        "mov $0x00, %%al\n"
        "out %%al, $0xA1\n"
        :
        :
        : "eax", "memory"
    );

    // Install interrupt handlers for IRQ0 (timer) and IRQ1 (keyboard)
    // Flags: 0x8E = present, ring0, 32-bit interrupt gate
    idt_set_gate(32, (u32)irq0, 0x08, 0x8E);
    idt_set_gate(33, (u32)irq1, 0x08, 0x8E);
    // Optionally, you can set other IRQs (34-47) here

    // Load IDT
    __asm__ __volatile__("lidt (%0)" : : "r"(&idt_ptr));
    __asm__ __volatile__("sti"); // enable interrupts
}