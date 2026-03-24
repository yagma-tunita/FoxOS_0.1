#ifndef __FOXOS_DRIVERS_KEYBOARD_H
#define __FOXOS_DRIVERS_KEYBOARD_H

#include "../common/types.h"
#include "../libc/string.h"
#include "io.h"

#define KEYBOARD_BUFFER_SIZE 256

static const char scancode_to_ascii[128] = {
    0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,  '*', 0,  ' ',
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0
};

static char keyboard_buffer[KEYBOARD_BUFFER_SIZE];
static int buffer_head = 0, buffer_tail = 0;
static int shift_pressed = 0, caps_lock = 0;

static inline void keyboard_init(void) {
    memset(keyboard_buffer, 0, KEYBOARD_BUFFER_SIZE);
    buffer_head = buffer_tail = 0;
    shift_pressed = 0;
    caps_lock = 0;
    // 启用 IRQ1（键盘）
    u8 mask = inb(0x21);
    mask &= ~(1 << 1);
    outb(0x21, mask);
}

static inline void keyboard_handle_interrupt(void) {
    u8 scancode = inb(0x60);
    int pressed = !(scancode & 0x80);
    scancode &= 0x7F;

    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = pressed;
        return;
    }
    if (scancode == 0x3A) {
        if (pressed) caps_lock = !caps_lock;
        return;
    }

    if (pressed && scancode < 128) {
        char ascii = scancode_to_ascii[scancode];
        if (ascii >= 'a' && ascii <= 'z') {
            if (shift_pressed || caps_lock)
                ascii -= 32;
        } else if (ascii >= 'A' && ascii <= 'Z') {
            if (!shift_pressed && !caps_lock)
                ascii += 32;
        }
        int next = (buffer_head + 1) % KEYBOARD_BUFFER_SIZE;
        if (next != buffer_tail) {
            keyboard_buffer[buffer_head] = ascii;
            buffer_head = next;
        }
    }
}

static inline char keyboard_read_char(void) {
    while (buffer_head == buffer_tail) {
        __asm__ __volatile__("hlt");
    }
    char c = keyboard_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % KEYBOARD_BUFFER_SIZE;
    return c;
}

static inline int keyboard_char_available(void) {
    return buffer_head != buffer_tail;
}

#endif