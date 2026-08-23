CC = gcc
AS = nasm
LD = ld

CFLAGS = -m32 -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs -Wall -Wextra -O2 -Ikernel
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T linker.ld

BUILD_DIR = build
BIN = adam_os.bin
ISO = adam_os.iso

ASM_SRCS = arch/x86_64/boot.asm \
           arch/x86_64/gdt.asm \
           arch/x86_64/idt.asm \
           arch/x86_64/isr.asm \
           arch/x86_64/io.asm

C_SRCS = kernel/kernel.c \
         kernel/terminal.c \
         kernel/serial.c \
         kernel/gdt.c \
         kernel/idt.c \
         kernel/interrupts.c \
         kernel/rtc.c \
         kernel/memory.c \
         kernel/vfs.c \
         kernel/ai.c \
         kernel/shell.c \
         kernel/string.c

ASM_OBJS = $(patsubst arch/x86_64/%.asm, $(BUILD_DIR)/arch_%.o, $(ASM_SRCS))
C_OBJS = $(patsubst kernel/%.c, $(BUILD_DIR)/kernel_%.o, $(C_SRCS))

OBJS = $(ASM_OBJS) $(C_OBJS)

.PHONY: all clean run run-curses run-headless iso

all: $(BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/arch_%.o: arch/x86_64/%.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/kernel_%.o: kernel/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "=========================================="
	@echo "  AdamOS Kernel successfully built: $@"
	@echo "=========================================="

iso: $(BIN)
	mkdir -p $(BUILD_DIR)/isodir/boot/grub
	cp $(BIN) $(BUILD_DIR)/isodir/boot/adam_os.bin
	echo 'set timeout=0' > $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	echo 'set default=0' >> $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	echo 'menuentry "AdamOS" {' >> $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	echo '  multiboot /boot/adam_os.bin' >> $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	echo '  boot' >> $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	echo '}' >> $(BUILD_DIR)/isodir/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(BUILD_DIR)/isodir 2>/dev/null || true

run: $(BIN)
	qemu-system-i386 -kernel $(BIN) -serial stdio

run-curses: $(BIN)
	qemu-system-i386 -kernel $(BIN) -display curses -serial stdio

run-headless: $(BIN)
	qemu-system-i386 -kernel $(BIN) -nographic -serial mon:stdio

clean:
	rm -rf $(BUILD_DIR) $(BIN) $(ISO)
