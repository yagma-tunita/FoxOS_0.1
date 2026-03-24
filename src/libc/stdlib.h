#ifndef _FOXOS_LIBC_STDLIB_H
#define _FOXOS_LIBC_STDLIB_H

#include "../common/types.h"
#include "malloc.h"   // for malloc, free, realloc, calloc

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX     0x7FFFFFFF

// Random number state (shared between srand and rand)
static unsigned long rand_next = 1;

// Memory management (declarations from malloc.h)
void* malloc(size_t size);
void free(void* ptr);
void* realloc(void* ptr, size_t size);
void* calloc(size_t num, size_t size);

// Program termination
static inline void exit(int status) {
    (void)status;
    while (1) __asm__ __volatile__("hlt");
}
static inline void abort(void) {
    exit(EXIT_FAILURE);
}

// String conversion
static inline int atoi(const char* str) {
    if (!str) return 0;
    int result = 0;
    int sign = 1;
    while (*str == ' ' || *str == '\t') str++;
    if (*str == '-') { sign = -1; str++; }
    else if (*str == '+') str++;
    while (*str >= '0' && *str <= '9') {
        int digit = *str - '0';
        if (result > (RAND_MAX - digit) / 10) {
            return (sign == 1) ? RAND_MAX : -RAND_MAX - 1;
        }
        result = result * 10 + digit;
        str++;
    }
    return sign * result;
}

static inline long atol(const char* str) {
    return (long)atoi(str);
}
static inline long long atoll(const char* str) {
    return (long long)atoi(str);
}

// strtol family – full implementation (static inline)
static inline unsigned long long strtoull(const char* nptr, char** endptr, int base) {
    const char* s = nptr;
    unsigned long long acc = 0;
    int overflow = 0;
    int neg = 0;
    // skip whitespace
    while (*s == ' ' || *s == '\t') s++;
    // sign
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') s++;
    // determine base
    if (base == 0) {
        if (*s == '0') {
            if (s[1] == 'x' || s[1] == 'X') {
                base = 16;
                s += 2;
            }
            else {
                base = 8;
                s++;
            }
        }
        else {
            base = 10;
        }
    }
    else if (base == 16) {
        if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    }
    // convert
    while (1) {
        char c = *s;
        int digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'z') digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z') digit = c - 'A' + 10;
        else break;
        if (digit >= base) break;
        // check overflow
        if (acc > (0xFFFFFFFFFFFFFFFFULL - digit) / base) overflow = 1;
        acc = acc * base + digit;
        s++;
    }
    if (endptr) *endptr = (char*)s;
    if (overflow) {
        return neg ? 0ULL : 0xFFFFFFFFFFFFFFFFULL;
    }
    return neg ? -acc : acc;
}

static inline long long strtoll(const char* nptr, char** endptr, int base) {
    return (long long)strtoull(nptr, endptr, base);
}
static inline unsigned long strtoul(const char* nptr, char** endptr, int base) {
    return (unsigned long)strtoull(nptr, endptr, base);
}
static inline long strtol(const char* nptr, char** endptr, int base) {
    return (long)strtoull(nptr, endptr, base);
}

// Random numbers (shared state)
static inline void srand(unsigned int seed) {
    rand_next = seed;
}
static inline int rand(void) {
    rand_next = rand_next * 1103515245 + 12345;
    return (unsigned int)(rand_next / 65536) % (RAND_MAX + 1);
}

// Integer arithmetic
static inline int abs(int j) {
    return (j < 0) ? -j : j;
}
static inline long labs(long j) {
    return (j < 0) ? -j : j;
}
static inline long long llabs(long long j) {
    return (j < 0) ? -j : j;
}
typedef struct { int quot; int rem; } div_t;
typedef struct { long quot; long rem; } ldiv_t;
typedef struct { long long quot; long long rem; } lldiv_t;
static inline div_t div(int numerator, int denominator) {
    div_t result = { numerator / denominator, numerator % denominator };
    return result;
}
static inline ldiv_t ldiv(long numerator, long denominator) {
    ldiv_t result = { numerator / denominator, numerator % denominator };
    return result;
}
static inline lldiv_t lldiv(long long numerator, long long denominator) {
    lldiv_t result = { numerator / denominator, numerator % denominator };
    return result;
}

#endif