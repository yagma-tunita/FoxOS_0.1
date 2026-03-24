#include "include/idt.h"
#include "include/isr.h"
#include "../../libc/stdio.h"
#include "../../drivers/keyboard.h"

// 调试：直接写显存到屏幕最后一行
static void debug_write_char(char c, int x, u8 color) {
    int y = 24;  // 最后一行
    u16* vga = (u16*)0xB8000;
    vga[y * 80 + x] = ((u16)color << 8) | (u16)c;
}

void isr_handler(registers_t regs) {
    debug_write_char('E', 0, 0x0C);
    printf("Exception: %d\n", regs.int_no);
    while (1);
}

void irq_handler(registers_t regs) {
    // 在最后一行显示中断号个位（不断刷新）
    debug_write_char('0' + (regs.int_no % 10), 0, 0x0F);

    // 发送 EOI
    if (regs.int_no >= 40) {
        __asm__ __volatile__("mov $0x20, %%al; out %%al, $0xA0" ::: "eax");
    }
    __asm__ __volatile__("mov $0x20, %%al; out %%al, $0x20" ::: "eax");

    // 键盘中断
    if (regs.int_no == 33) {
        keyboard_handle_interrupt();
        debug_write_char('K', 1, 0x0A); // 在(1,24)显示绿色K
    }
}