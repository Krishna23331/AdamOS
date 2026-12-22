#include "types.h"
#include "terminal.h"
#include "serial.h"
#include "interrupts.h"
#include "rtc.h"
#include "memory.h"
#include "vfs.h"
#include "ai.h"
#include "shell.h"
#include "string.h"

static void ok(const char *name, const char *status) {
    kprintf(" [ OK ] %-28s %s\n", name, status);
}

void kmain(void) {
    char msg[64];

    serial_init();
    terminal_init();
    kprintf("AdamOS v1.0.0 - RISC-V (RV32, M-mode)\n\n");

    interrupts_init();
    ok("Trap vector + PLIC", "UART RX interrupt enabled");
    ok("CLINT Timer", "100 Hz");

    memory_init(0, NULL);
    memory_stats_t mem;
    memory_get_stats(&mem);
    snprintf(msg, sizeof(msg), "Heap %d KB", mem.total_heap_bytes / 1024);
    ok("Memory Manager", msg);

    rtc_init();
    rtc_print_formatted(msg, sizeof(msg));
    ok("RTC", msg);

    vfs_init();
    snprintf(msg, sizeof(msg), "%d system nodes mounted", vfs_get_count());
    ok("RAMFS Virtual FS", msg);

    ai_init();
    snprintf(msg, sizeof(msg), "MicroTensor loaded (%d weights)", ai_get_model()->param_count);
    ok("Adam-AI Engine", msg);

    kprintf("\nAdamOS is ready! Type 'help' for commands.\n\n");
    shell_init();
    shell_run();
}
