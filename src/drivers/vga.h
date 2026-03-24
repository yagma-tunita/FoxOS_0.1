#ifndef __FOXOS_DRIVERS_VGA_H
#define __FOXOS_DRIVERS_VGA_H

#include "../common/types.h"
#include "../common/color.h"
#include "io.h"

#define VGA_ADDR        ((u16*)0xB8000)
#define VGA_WIDTH       80
#define VGA_HEIGHT      25

#define VGA_FG(color)   ((color) & 0x0F)
#define VGA_BG(color)   (((color) >> 4) & 0x0F)

static int cursor_x = 0;
static int cursor_y = 0;
static u8 vga_current_color;

static inline void vga_scroll(void);
static inline void vga_update_cursor(void);
static inline void vga_putchar_at(char c, u8 color, int x, int y);

static inline void vga_init(void) {
    cursor_x = 0;
    cursor_y = 0;
    vga_current_color = VGA_COLOR(COLOR_WHITE, COLOR_BLACK);
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_ADDR[y * VGA_WIDTH + x] = (vga_current_color << 8) | ' ';
        }
    }
    vga_update_cursor();
}

static inline void vga_clear(void) {
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_ADDR[y * VGA_WIDTH + x] = (vga_current_color << 8) | ' ';
        }
    }
    cursor_x = 0;
    cursor_y = 0;
    vga_update_cursor();
}

static inline void vga_set_color(u8 fg, u8 bg) {
    vga_current_color = VGA_COLOR(fg, bg);
}

static inline u8 vga_get_color(void) {
    return vga_current_color;
}

static inline void vga_get_cursor(int* x, int* y) {
    if (x) *x = cursor_x;
    if (y) *y = cursor_y;
}

static inline void vga_set_cursor(int x, int y) {
    if (x >= 0 && x < VGA_WIDTH) cursor_x = x;
    if (y >= 0 && y < VGA_HEIGHT) cursor_y = y;
    vga_update_cursor();
}

static inline void vga_putchar(char c) {
    if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            vga_update_cursor();
        }
        return;
    }
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT) {
            vga_scroll();
            cursor_y = VGA_HEIGHT - 1;
        }
        return;
    }
    if (c == '\r') {
        cursor_x = 0;
        return;
    }
    if (c == '\t') {
        cursor_x = (cursor_x + 4) & ~3;
        if (cursor_x >= VGA_WIDTH) {
            cursor_x = 0;
            cursor_y++;
        }
        if (cursor_y >= VGA_HEIGHT) {
            vga_scroll();
            cursor_y = VGA_HEIGHT - 1;
        }
        return;
    }
    vga_putchar_at(c, vga_current_color, cursor_x, cursor_y);
    cursor_x++;
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT) {
            vga_scroll();
            cursor_y = VGA_HEIGHT - 1;
        }
    }
    vga_update_cursor();
}

static inline void vga_puts(const char* str) {
    if (!str) return;
    while (*str) vga_putchar(*str++);
}

static inline void vga_scroll(void) {
    for (int y = 1; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_ADDR[(y-1)*VGA_WIDTH + x] = VGA_ADDR[y*VGA_WIDTH + x];
        }
    }
    for (int x = 0; x < VGA_WIDTH; x++) {
        VGA_ADDR[(VGA_HEIGHT-1)*VGA_WIDTH + x] = (vga_current_color << 8) | ' ';
    }
}

// 简化光标更新，使用两个 out 指令，直接使用 "a" 约束
static inline void vga_update_cursor(void) {
    u16 pos = cursor_y * VGA_WIDTH + cursor_x;
    // 先发送高位字节
    outb(0x3D4, 0x0E);
    outb(0x3D5, (pos >> 8) & 0xFF);
    // 再发送低位字节
    outb(0x3D4, 0x0F);
    outb(0x3D5, pos & 0xFF);
}

static inline void vga_putchar_at(char c, u8 color, int x, int y) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    VGA_ADDR[y * VGA_WIDTH + x] = ((u16)color << 8) | (u16)c;
}

#endif