#ifndef __FOXOS_ARCH_ISR_H
#define __FOXOS_ARCH_ISR_H

#include "../../common/types.h"

typedef struct registers {
    u32 gs, fs, es, ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags, user_esp, user_ss;
} registers_t;

#endif