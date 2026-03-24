#ifndef __FOXOS_COMMON_LOG_H
#define __FOXOS_COMMON_LOG_H

#include "../drivers/vga.h"
#include "../libc/stdio.h"
#include "../common/color.h"
#include <stdarg.h>

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_SUCCESS,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_NONE
} log_level_t;

static log_level_t log_current_level = LOG_LEVEL_INFO;

static inline void log_set_level(log_level_t level) {
    log_current_level = level;
}

static inline u8 log_level_color(log_level_t level) {
    switch (level) {
        case LOG_LEVEL_DEBUG:   return VGA_COLOR(COLOR_DARK_GRAY, COLOR_BLACK);
        case LOG_LEVEL_INFO:    return VGA_COLOR(COLOR_LIGHT_CYAN, COLOR_BLACK);
        case LOG_LEVEL_SUCCESS: return VGA_COLOR(COLOR_LIGHT_GREEN, COLOR_BLACK);
        case LOG_LEVEL_WARNING: return VGA_COLOR(COLOR_YELLOW, COLOR_BLACK);
        case LOG_LEVEL_ERROR:   return VGA_COLOR(COLOR_LIGHT_RED, COLOR_BLACK);
        default:                return COLOR_DEFAULT;
    }
}

static inline void log_output(log_level_t level, const char* fmt, ...) {
    if (level < log_current_level) return;

    u8 old_color = vga_get_color();
    vga_set_color(log_level_color(level), COLOR_BLACK);

    const char* prefix = "";
    switch (level) {
        case LOG_LEVEL_DEBUG:   prefix = "[DEBUG] "; break;
        case LOG_LEVEL_INFO:    prefix = "[INFO]  "; break;
        case LOG_LEVEL_SUCCESS: prefix = "[ OK ]  "; break;
        case LOG_LEVEL_WARNING: prefix = "[WARN]  "; break;
        case LOG_LEVEL_ERROR:   prefix = "[ERROR] "; break;
        default: break;
    }
    printf("%s", prefix);

    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    printf("\n");
    vga_set_color(VGA_FG(old_color), VGA_BG(old_color));
}

#define LOG_DEBUG(fmt, ...)  log_output(LOG_LEVEL_DEBUG,   fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)   log_output(LOG_LEVEL_INFO,    fmt, ##__VA_ARGS__)
#define LOG_SUCCESS(fmt, ...) log_output(LOG_LEVEL_SUCCESS, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)   log_output(LOG_LEVEL_WARNING, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)  log_output(LOG_LEVEL_ERROR,   fmt, ##__VA_ARGS__)

#endif