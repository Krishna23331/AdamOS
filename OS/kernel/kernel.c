#include "types.h"
#include "terminal.h"
#include "serial.h"
#include "gdt.h"
#include "idt.h"
#include "interrupts.h"
#include "rtc.h"
#include "memory.h"
#include "vfs.h"
#include "ai.h"
#include "shell.h"
#include "string.h"

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

static void print_banner(void) {
    terminal_clear();
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK,
        "   ___       __                ____  _____\n"
        "  / _ | ____/ /___ _ __ _     / __ \\/ ___/\n"
        " / __ |/ _  // _ `//  ' \\    / /_/ /\\__ \\ \n"
        "/_/ |_|\\_,_/ \\_,_//_/_/_/    \\____//____/ \n");
    kprintf_color(VGA_COLOR_LIGHT_BLUE, VGA_COLOR_BLACK,
        "==============================================================================\n");
    kprintf_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK,
        " AdamOS v1.0.0 — Bare-Metal Real-Time Operating System\n");
    kprintf_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK,
    //    " Built from scratch for local on-device neural network intelligence\n");
    //kprintf_color(VGA_COLOR_LIGHT_BLUE, VGA_COLOR_BLACK,
        "==============================================================================\n\n");
}

static void print_subsystem_status(const char *name, const char *status, bool ok) {
    kprintf(" [ ");
    if (ok) {
        kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "OK");
    } else {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "FAIL");
    }
    kprintf(" ] %-28s %s\n", name, status);
}

void kmain(uint32_t magic, uint32_t addr) {
    // 1. Initialize GDT first
    gdt_init();

    // 2. Low-level Serial driver for headless console / debugging logs
    serial_init();
    serial_printf("\n[AdamOS] Kernel bootstrap initiated. Multiboot magic: 0x%x\n", magic);

    // 3. VGA Text Mode Terminal
    terminal_init();
    print_banner();

    print_subsystem_status("GDT Initialized", "Kernel Code/Data Segments (0x08, 0x10)", true);

    // 4. Interrupt Descriptor Table
    idt_init();
    print_subsystem_status("IDT Initialized", "256 Gate Descriptors (ISRs & IRQs)", true);

    // 5. PIC & Hardware Interrupts (Timer & Keyboard)
    interrupts_init();
    print_subsystem_status("PIC 8259 Remapped", "IRQs 0-15 -> Ints 32-47 (STI enabled)", true);
    print_subsystem_status("PIT Timer (IRQ0)", "100 Hz Clock Generator Active", true);
    print_subsystem_status("PS/2 Keyboard (IRQ1)", "US QWERTY Input Driver Ready", true);

    // 6. Memory Management & Heap Allocator
    memory_init(magic, (void *)addr);
    memory_stats_t mem;
    memory_get_stats(&mem);
    char mem_msg[64];
    snprintf(mem_msg, sizeof(mem_msg), "Heap %d MB at 0x%x", mem.total_heap_bytes / (1024 * 1024), 0x00100000);
    print_subsystem_status("Memory Manager", mem_msg, true);

    // 7. Real-Time Clock (CMOS RTC)
    rtc_init();
    char time_str[64];
    rtc_print_formatted(time_str, sizeof(time_str));
    print_subsystem_status("CMOS RTC Clock", time_str, true);

    // 8. Virtual File System (RAMFS)
    vfs_init();
    char vfs_msg[64];
    snprintf(vfs_msg, sizeof(vfs_msg), "%d system nodes mounted", vfs_get_count());
    print_subsystem_status("RAMFS Virtual FS", vfs_msg, true);

    // 9. Bare-Metal Adam-AI Inference Engine
    ai_init();
    char ai_msg[64];
    snprintf(ai_msg, sizeof(ai_msg), "MicroTensor loaded (%d weights)", ai_get_model()->param_count);
    print_subsystem_status("Adam-AI Engine", ai_msg, true);

    kprintf("\n");
    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK,
                  "AdamOS is ready! Type 'help' for commands.\n\n");//,'ai <prompt>' or 'chat' to talk with Adam

    serial_printf("[AdamOS] System initialization complete. Entering interactive shell.\n");

    // 10. Interactive Shell
    shell_init();
    shell_run();

    // If shell ever exits, halt
    serial_printf("[AdamOS] Shell exited. Halting CPU.\n");
    while (1) {
        asm volatile("hlt");
    }
}
