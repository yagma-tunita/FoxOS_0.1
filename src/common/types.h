#ifndef __FOXOS_TYPES_H
#define __FOXOS_TYPES_H

#define PACKED      __attribute__((packed))
#define ALIGN(n)    __attribute__((aligned(n)))

#define u8          unsigned char
#define u16         unsigned short
#define u32         unsigned int
#define u64         unsigned long long

#define i8          signed char
#define i16         signed short
#define i32         signed int
#define i64         signed long long

#if __SIZEOF_POINTER__ == 4
#define ptr_t       u32
#define iptr_t      i32
#else
#define ptr_t       u64
#define iptr_t      i64
#endif

#define size_t      ptr_t
#define isize_t     iptr_t
#define ssize_t     iptr_t   // ÓÐ·ûºÅ size_t

#define bool        u8
#define true        1
#define false       0

#define NULL        ((void*)0)

#endif