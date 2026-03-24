#ifndef __FOXOS_COMMON_COLOR_H
#define __FOXOS_COMMON_COLOR_H

#include "types.h"

typedef u8 vga_color;

typedef enum
{
    COLOR_BLACK = 0,
    COLOR_BLUE = 1,
    COLOR_GREEN = 2,
    COLOR_CYAN = 3,
    COLOR_RED = 4,
    COLOR_MAGENTA = 5,
    COLOR_BROWN = 6,
    COLOR_LIGHT_GRAY = 7,
    COLOR_DARK_GRAY = 8,
    COLOR_LIGHT_BLUE = 9,
    COLOR_LIGHT_GREEN = 10,
    COLOR_LIGHT_CYAN = 11,
    COLOR_LIGHT_RED = 12,
    COLOR_LIGHT_MAGENTA = 13,
    COLOR_YELLOW = 14,
    COLOR_WHITE = 15,
    COLOR_SIZE = 16
} color_code;

static inline u8 VGA_COLOR(u8 fg, u8 bg)
{
    if (fg >= COLOR_SIZE)
        fg = COLOR_WHITE;
    if (bg >= COLOR_SIZE)
        bg = COLOR_BLACK;
    return (bg << 4) | fg;
}

#define COLOR_DEFAULT       VGA_COLOR(COLOR_WHITE, COLOR_BLACK)
#define COLOR_ERROR         VGA_COLOR(COLOR_LIGHT_RED, COLOR_BLACK)
#define COLOR_WARNING       VGA_COLOR(COLOR_YELLOW, COLOR_BLACK)
#define COLOR_INFO          VGA_COLOR(COLOR_LIGHT_CYAN, COLOR_BLACK)
#define COLOR_SUCCESS       VGA_COLOR(COLOR_LIGHT_GREEN, COLOR_BLACK)

#endif