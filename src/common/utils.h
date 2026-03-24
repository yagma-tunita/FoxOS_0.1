#ifndef __FOXOS_COMMON_UTILS_H
#define __FOXOS_COMMON_UTILS_H

#include "types.h"

static inline void* memset(void* dest, u8 val, size_t count)
{
    u8* d = (u8*)dest;
    while (count--)
    {
        *d++ = val;
    }
    return dest;
}

static inline void* memcpy(void* dest, const void* src, size_t count)
{
    u8* d = (u8*)dest;
    const u8* s = (const u8*)src;
    while (count--)
        *d++ = *s++;
    return dest;
}

static inline void* memmove(void* dest, const void* src, size_t count)
{
    u8* d = (u8*)dest;
    const u8* s = (const u8*)src;

    if (d < s) {
        while (count--)
            *d++ = *s++;
    }
    else {
        d += count;
        s += count;
        while (count--)
            *--d = *--s;
    }
    return dest;
}

static inline int memcmp(const void* a, const void* b, size_t count)
{
    const u8* p1 = (const u8*)a;
    const u8* p2 = (const u8*)b;
    while (count--) {
        if (*p1 != *p2)
            return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}

static inline void* memsetw(void* dest, u16 val, size_t count)
{
    u16* d = (u16*)dest;
    while (count--)
        *d++ = val;
    return dest;
}

static inline void* memsetd(void* dest, u32 val, size_t count)
{
    u32* d = (u32*)dest;
    while (count--)
        *d++ = val;
    return dest;
}

#endif