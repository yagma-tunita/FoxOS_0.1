#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/timer.h"
#include "../file/fs.h"
#include "../common/log.h"
#include "../arch/include/idt.h"
#include "../arch/include/task.h"
#include "../libc/malloc.h"

void kernel_main(void) {
    vga_init();
    idt_init();
    keyboard_init();
    timer_init();
    malloc_init();
    fs_init();
    task_init();

    log_set_level(LOG_LEVEL_INFO);
    LOG_INFO("FoxOS kernel initialized");

    // 测试键盘：循环读取并输出
    vga_clear();
    vga_puts("Keyboard test: Press keys, ESC to exit\n");
    while (1) {
        char c = keyboard_read_char();
        if (c == 27) break;  // ESC 退出
        vga_putchar(c);
    }
    vga_puts("\nTest finished.\n");

    while (1) {
        __asm__ __volatile__("hlt");
    }
}