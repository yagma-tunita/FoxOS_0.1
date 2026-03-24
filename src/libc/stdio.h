#ifndef _FOXOS_LIBC_STDIO_H
#define _FOXOS_LIBC_STDIO_H

#include "../common/types.h"
#include "../common/color.h"
#include "string.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include <stdarg.h>

#define EOF (-1)

// Forward declarations
static inline int getchar(void);
static inline char* gets(char* s);
static inline int puts(const char* str);
static inline void set_color(u8 fg, u8 bg);
static inline int printf(const char* fmt, ...);
static inline int vprintf(const char* fmt, va_list args);
static inline int sprintf(char* buf, const char* fmt, ...);
static inline int snprintf(char* buf, size_t size, const char* fmt, ...);
static inline int vsnprintf(char* buf, size_t size, const char* fmt, va_list args);

// ------------------- Character output -------------------
static inline void putchar(char c) {
    vga_putchar(c);
}

// ------------------- Color control -------------------
static inline void set_color(u8 fg, u8 bg) {
    vga_set_color(fg, bg);
}

// ------------------- Keyboard input -------------------
extern char keyboard_read_char(void);

static inline int getchar(void) {
    return (int)keyboard_read_char();
}

static inline char* gets(char* s) {
    if (!s) return NULL;
    char* orig = s;
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        if (c == '\b') {
            if (s > orig) {
                s--;
                putchar('\b'); putchar(' '); putchar('\b');
            }
        }
        else {
            *s++ = (char)c;
            putchar(c);
        }
    }
    *s = '\0';
    if (c == EOF && s == orig) return NULL;
    return orig;
}

// ------------------- String output -------------------
static inline int puts(const char* str) {
    if (!str) return -1;
    while (*str) putchar(*str++);
    putchar('\n');
    return 0;
}

// ------------------- printf family (internal helpers) -------------------
#define FMT_FLAG_LEFT   0x01
#define FMT_FLAG_SIGN   0x02
#define FMT_FLAG_SPACE  0x04
#define FMT_FLAG_ZERO   0x08
#define FMT_FLAG_ALT    0x10

// 32-bit only version (no 64-bit division)
static inline char* _utoa(unsigned long num, char* buf, int base) {
    char* p = buf;
    do {
        int digit = num % base;
        *p++ = (digit < 10) ? '0' + digit : 'a' + digit - 10;
        num /= base;
    } while (num);
    *p = '\0';
    for (char* start = buf, *end = p - 1; start < end; start++, end--) {
        char tmp = *start;
        *start = *end;
        *end = tmp;
    }
    return buf;
}

// Generic print function with callback
typedef void (*putchar_callback_t)(void* ctx, char c);

static inline int _vprintf_callback(putchar_callback_t putc, void* ctx, const char* fmt, va_list args) {
    int count = 0;
    const char* p = fmt;
    while (*p) {
        if (*p == '%') {
            p++;
            if (*p == '\0') break;

            int flags = 0;
            int width = -1;
            int precision = -1;
            int length_mod = 0; // 0=int, 1=long, 2=long long
            int base = 10;
            int is_signed = 1;

            // flags
            while (1) {
                switch (*p) {
                case '-': flags |= FMT_FLAG_LEFT; p++; break;
                case '+': flags |= FMT_FLAG_SIGN; p++; break;
                case ' ': flags |= FMT_FLAG_SPACE; p++; break;
                case '0': flags |= FMT_FLAG_ZERO; p++; break;
                case '#': flags |= FMT_FLAG_ALT; p++; break;
                default: goto flag_done;
                }
            }
        flag_done:

            // width
            if (*p == '*') {
                width = va_arg(args, int);
                if (width < 0) {
                    width = -width;
                    flags |= FMT_FLAG_LEFT;
                }
                p++;
            }
            else {
                while (*p >= '0' && *p <= '9') {
                    if (width == -1) width = 0;
                    width = width * 10 + (*p - '0');
                    p++;
                }
            }

            // precision
            if (*p == '.') {
                p++;
                if (*p == '*') {
                    precision = va_arg(args, int);
                    p++;
                }
                else {
                    precision = 0;
                    while (*p >= '0' && *p <= '9') {
                        precision = precision * 10 + (*p - '0');
                        p++;
                    }
                }
            }

            // length modifier
            if (*p == 'l') {
                length_mod = 1;
                p++;
                if (*p == 'l') {
                    length_mod = 2;
                    p++;
                }
            }

            char spec = *p;
            p++;

            char buf[64];
            char* str = buf;
            int sign = 0;
            unsigned long num_val = 0;
            long snum_val = 0;

            switch (spec) {
            case 'd':
            case 'i':
                base = 10;
                is_signed = 1;
                if (length_mod == 2) {
                    // 64-bit -> truncate to 32-bit (not ideal, but avoids 64-bit division)
                    snum_val = (long)va_arg(args, long long);
                } else if (length_mod == 1) {
                    snum_val = va_arg(args, long);
                } else {
                    snum_val = va_arg(args, int);
                }
                if (snum_val < 0) {
                    sign = 1;
                    snum_val = -snum_val;
                }
                num_val = (unsigned long)snum_val;
                break;
            case 'u':
                base = 10;
                is_signed = 0;
                if (length_mod == 2) {
                    num_val = (unsigned long)va_arg(args, unsigned long long);
                } else if (length_mod == 1) {
                    num_val = va_arg(args, unsigned long);
                } else {
                    num_val = va_arg(args, unsigned int);
                }
                break;
            case 'x':
            case 'X':
                base = 16;
                is_signed = 0;
                if (length_mod == 2) {
                    num_val = (unsigned long)va_arg(args, unsigned long long);
                } else if (length_mod == 1) {
                    num_val = va_arg(args, unsigned long);
                } else {
                    num_val = va_arg(args, unsigned int);
                }
                if (flags & FMT_FLAG_ALT) {
                    putc(ctx, '0'); putc(ctx, 'x'); count += 2;
                }
                break;
            case 'o':
                base = 8;
                is_signed = 0;
                if (length_mod == 2) {
                    num_val = (unsigned long)va_arg(args, unsigned long long);
                } else if (length_mod == 1) {
                    num_val = va_arg(args, unsigned long);
                } else {
                    num_val = va_arg(args, unsigned int);
                }
                break;
            case 'c':
                putc(ctx, (char)va_arg(args, int));
                count++;
                continue;
            case 's':
                str = va_arg(args, char*);
                if (!str) str = "(null)";
                while (*str) { putc(ctx, *str); str++; count++; }
                continue;
            case 'p':
                num_val = (unsigned long)va_arg(args, void*);
                base = 16;
                putc(ctx, '0'); putc(ctx, 'x'); count += 2;
                break;
            case '%':
                putc(ctx, '%'); count++;
                continue;
            default:
                putc(ctx, '%'); putc(ctx, spec); count += 2;
                continue;
            }

            // Convert number to string
            _utoa(num_val, buf, base);
            int len = strlen(buf);
            if (sign) len++;

            // Apply precision (pad with zeros)
            if (precision > (len - sign)) {
                int pad = precision - (len - sign);
                char tmp[64];
                char* tmp_p = tmp;
                if (sign) *tmp_p++ = '-';
                for (int i = 0; i < pad; i++) *tmp_p++ = '0';
                strcpy(tmp_p, buf);
                str = tmp;
                len += pad;
            }
            else {
                if (sign) {
                    char tmp[64];
                    tmp[0] = '-';
                    strcpy(tmp + 1, buf);
                    str = tmp;
                }
            }

            // Apply width
            if (width > len) {
                int pad = width - len;
                char fill = (flags & FMT_FLAG_ZERO) ? '0' : ' ';
                if (flags & FMT_FLAG_LEFT) {
                    for (int i = 0; i < len; i++) putc(ctx, str[i]);
                    for (int i = 0; i < pad; i++) putc(ctx, ' ');
                    count += width;
                }
                else {
                    for (int i = 0; i < pad; i++) putc(ctx, fill);
                    for (int i = 0; i < len; i++) putc(ctx, str[i]);
                    count += width;
                }
            }
            else {
                for (int i = 0; i < len; i++) putc(ctx, str[i]);
                count += len;
            }
        }
        else {
            putc(ctx, *p);
            p++;
            count++;
        }
    }
    return count;
}

// Wrapper for putchar
static inline void _putchar_wrapper(void* ctx, char c) {
    (void)ctx;
    putchar(c);
}

static inline int printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = _vprintf_callback(_putchar_wrapper, NULL, fmt, args);
    va_end(args);
    return ret;
}

static inline int vprintf(const char* fmt, va_list args) {
    return _vprintf_callback(_putchar_wrapper, NULL, fmt, args);
}

// ------------------- sprintf helpers -------------------
struct _sbuf {
    char* buf;
    size_t size;
    size_t pos;
    int overflow;
};

static inline void _sbuf_putchar(void* ctx, char c) {
    struct _sbuf* sb = (struct _sbuf*)ctx;
    if (sb->pos < sb->size) {
        sb->buf[sb->pos] = c;
    }
    else {
        sb->overflow = 1;
    }
    sb->pos++;
}

static inline int vsnprintf(char* buf, size_t size, const char* fmt, va_list args) {
    struct _sbuf sb = { buf, size, 0, 0 };
    int ret = _vprintf_callback(_sbuf_putchar, &sb, fmt, args);
    if (sb.pos < size) {
        buf[sb.pos] = '\0';
    }
    else if (size > 0) {
        buf[size - 1] = '\0';
    }
    return ret;
}

static inline int snprintf(char* buf, size_t size, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    return ret;
}

static inline int sprintf(char* buf, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, 0x7fffffff, fmt, args);
    va_end(args);
    return ret;
}

#endif