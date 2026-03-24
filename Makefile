CC = gcc
AS = nasm
LD = gcc
CFLAGS = -m32 -ffreestanding -nostdlib -fno-pie -I src -I src/arch/include -I src/common -I src/drivers -I src/file -I src/libc -I src/shell -O2 -Wall
LDFLAGS = -m32 -ffreestanding -nostdlib -T linker.ld -lgcc

C_SOURCES = src/kernel/main.c src/arch/idt.c src/arch/isr.c
ASM_SOURCES = boot.asm src/arch/interrupt.asm

OBJECTS = $(C_SOURCES:.c=.o) $(ASM_SOURCES:.asm=.o)

KERNEL = kernel.elf

all: $(KERNEL)

$(KERNEL): $(OBJECTS)
	$(LD) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(AS) -f elf32 $< -o $@

clean:
	rm -f $(OBJECTS) $(KERNEL)

run: $(KERNEL)
	qemu-system-i386 -kernel $<

.PHONY: all clean run