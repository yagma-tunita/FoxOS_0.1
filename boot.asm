[GLOBAL start]
[EXTERN kernel_main]
[EXTERN _kernel_stack_top]

MAGIC equ 0x1BADB002
FLAGS equ 0x3
CHECKSUM equ -(MAGIC + FLAGS)

section .text
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

start:
    mov esp, _kernel_stack_top
    call kernel_main
    cli
    hlt