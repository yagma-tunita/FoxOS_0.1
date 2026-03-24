ENTRY(start)

SECTIONS {
    . = 0x100000;

    .text : {
        boot.o(.text)      /* 确保 boot.o 的代码在最前面 */
        *(.text)
    }

    .rodata : {
        *(.rodata)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
        *(COMMON)
    }

    .stack (NOLOAD) : {
        _kernel_stack_bottom = .;
        . += 4096;
        _kernel_stack_top = .;
    }

    .kernel_heap (NOLOAD) : {
        _kernel_heap = .;
        . += 4M;
        _kernel_heap_end = .;
    }
}