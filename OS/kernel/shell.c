#include "shell.h"
#include "terminal.h"
#include "interrupts.h"
#include "memory.h"
#include "rtc.h"
#include "vfs.h"
#include "ai.h"
#include "string.h"
#include "io.h"
#include "serial.h"
#ifdef __riscv
#include "platform.h"
#endif

#define CMD_BUFFER_SIZE 256

static void cmd_help(void) {
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n=== AdamOS Built-in Commands ===\n");
    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "AI Core:\n");
    kprintf("  ai <prompt>       - Query the bare-metal local AI inference engine\n");
    kprintf("  chat              - Enter interactive conversational mode with Adam\n");
    kprintf("  ai-bench          - Benchmark tensor ops, MFLOPS, and neural latency\n");
    kprintf("  ai-models         - Display loaded neural model architectures and weights\n");
    kprintf("  ai-train [epochs] - Run bare-metal on-kernel gradient descent demo\n");

    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "\nSystem & Hardware:\n");
    kprintf("  sysinfo           - Display kernel version, uptime, and driver status\n");
    kprintf("  mem               - Display physical and dynamic heap memory usage\n");
    kprintf("  date              - Read current time from CMOS RTC clock\n");
    kprintf("  clear             - Clear terminal screen\n");
    kprintf("  echo <text>       - Print text to screen\n");
    kprintf("  color <0-15>      - Change terminal text color\n");
    kprintf("  reboot            - Software reset system via keyboard controller\n");
    kprintf("  panic             - Trigger test kernel exception (CPU fault demo)\n");

    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "\nVirtual File System (RAMFS):\n");
    kprintf("  ls                - List files in virtual filesystem\n");
    kprintf("  cat <path>        - Display contents of a file\n");
    kprintf("  touch <path>      - Create a new empty file\n");
    kprintf("  write <path> <msg>- Write content to a file\n");
    kprintf("  rm <path>         - Delete a file\n\n");
}

static void cmd_sysinfo(void) {
    rtc_time_t t;
    rtc_get_time(&t);
    memory_stats_t mem;
    memory_get_stats(&mem);

    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n--- AdamOS System Diagnostics ---\n");
    kprintf("OS Name:       AdamOS (AI-Native Operating System)\n");
    kprintf("Version:       1.0.0-LTS (Bare-Metal)\n");
#ifdef __riscv
    kprintf("Target Arch:   RISC-V RV32 (machine mode)\n");
#else
    kprintf("Target Arch:   x86 32-bit (Multiboot Compliant)\n");
#endif
    kprintf("Kernel Uptime: %d seconds (%d timer ticks)\n", timer_get_uptime_sec(), timer_get_ticks());
    kprintf("RTC Timestamp: %04d-%02d-%02d %02d:%02d:%02d UTC\n", t.year, t.month, t.day, t.hour, t.minute, t.second);
    kprintf("Heap Memory:   %d KB used / %d KB total (%d allocations)\n",
            mem.used_heap_bytes / 1024, mem.total_heap_bytes / 1024, mem.alloc_count);
#ifdef __riscv
    kprintf("Active Drivers: UART 16550, CLINT Timer (100Hz), PLIC, RTC, RAMFS\n");
#else
    kprintf("Active Drivers: VGA (0xB8000), PS/2 Keyboard, PIT Timer (100Hz), UART 16550 COM1, RTC, RAMFS\n");
#endif
    kprintf("AI Engine:     Adam-MicroTensor (%d parameters active)\n\n", ai_get_model()->param_count);
}

static void cmd_mem(void) {
    memory_stats_t mem;
    memory_get_stats(&mem);

    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n--- Kernel Memory Telemetry ---\n");
    kprintf("Total Memory:      %d KB (Physical)\n", mem.total_memory_bytes / 1024);
    kprintf("Kernel Heap Size:  %d KB (%d MB)\n", mem.total_heap_bytes / 1024, mem.total_heap_bytes / (1024 * 1024));
    kprintf("Used Heap Memory:  %d KB (%d bytes)\n", mem.used_heap_bytes / 1024, mem.used_heap_bytes);
    kprintf("Free Heap Memory:  %d KB (%d bytes)\n", mem.free_heap_bytes / 1024, mem.free_heap_bytes);
    kprintf("Allocation Count:  %d\n", mem.alloc_count);
    kprintf("Free Count:        %d\n\n", mem.free_count);
}

static void cmd_ai(const char *prompt) {
    if (!prompt || strlen(prompt) == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Usage: ai <prompt>\n");
        return;
    }

    float confidence = 0.0f;
    ai_intent_t intent = ai_classify_intent(prompt, &confidence);

    char response[512];
    ai_generate_response(prompt, response, sizeof(response));

    char conf_str[16];
    ftoa(confidence * 100.0f, conf_str, 1);

    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "\n[Adam-AI] (Intent: %d, Confidence: %s%%):\n", intent, conf_str);
    kprintf_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK, "%s\n\n", response);
}

static void cmd_chat(void) {
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n--- Entering Adam Interactive AI Mode ---\n");
    kprintf("Talk with Adam directly. Type 'exit' or 'quit' to return to shell.\n\n");

    char input[CMD_BUFFER_SIZE];
    while (1) {
        kprintf_color(VGA_COLOR_LIGHT_MAGENTA, VGA_COLOR_BLACK, "You> ");
        kgetline(input, sizeof(input));

        if (strcmp(input, "exit") == 0 || strcmp(input, "quit") == 0) {
            kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "Exiting chat mode.\n\n");
            break;
        }

        if (strlen(input) > 0) {
            cmd_ai(input);
        }
    }
}

static void cmd_ai_bench(void) {
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n[AI-Bench] Executing bare-metal MicroTensor benchmarks...\n");

    ai_bench_result_t res;
    ai_run_benchmark(&res);

    char mflops_str[32];
    char lat_str[32];
    ftoa(res.mflops, mflops_str, 2);
    ftoa(res.avg_inference_latency_ms, lat_str, 3);

    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "--- Benchmark Results ---\n");
    kprintf("Total Operations:    %d ops\n", res.operations_count);
    kprintf("Total Elapsed Time:  %d ms\n", res.benchmark_duration_ms);
    kprintf("Compute Throughput:  %s MFLOPS\n", mflops_str);
    kprintf("Average Latency:     %s ms / pass\n\n", lat_str);
}

static void cmd_ai_models(void) {
    ai_model_t *m = ai_get_model();
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n--- Loaded Neural Network Models ---\n");
    kprintf("Model Name:        Adam-Core-v1 (Embedded)\n");
    kprintf("Architecture:      Multi-Layer Perceptron (MLP) & Intent Classifier\n");
    kprintf("Input Dimensions:  %d (Token vocabulary features)\n", AI_INPUT_DIM);
    kprintf("Hidden Layer:      %d units (GELU Activation)\n", AI_HIDDEN_DIM);
    kprintf("Output Layer:      %d units (Softmax Probabilities)\n", AI_NUM_INTENTS);
    kprintf("Parameter Count:   %d Float32 weights & biases\n", m->param_count);
    kprintf("Memory Footprint:  %d bytes in Kernel Data Section\n", m->param_count * (int)sizeof(float));
    kprintf("Status:            %s\n\n", m->is_loaded ? "ACTIVE / READY" : "UNLOADED");
}

static void cmd_ai_train(const char *arg) {
    size_t epochs = 20;
    if (arg && strlen(arg) > 0) {
        int val = atoi(arg);
        if (val > 0) epochs = (size_t)val;
    }
    ai_train_demo(epochs);
}

static void cmd_ls(void) {
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n--- Virtual File System (RAMFS) ---\n");
    size_t count = vfs_get_count();
    for (size_t i = 0; i < count; i++) {
        vfs_node_t *node = vfs_get_by_index(i);
        if (node) {
            kprintf("  %-24s  %5d bytes  [%s]\n",
                    node->path, node->size, node->is_readonly ? "RO" : "RW");
        }
    }
    kprintf("Total: %d files\n\n", count);
}

static void cmd_cat(const char *path) {
    if (!path || strlen(path) == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Usage: cat <filepath>\n");
        return;
    }

    uint8_t buffer[1024];
    int read_bytes = vfs_read(path, buffer, sizeof(buffer));
    if (read_bytes < 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Error: File '%s' not found.\n", path);
        return;
    }

    kprintf_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK, "\n%s\n", (char *)buffer);
}

static void cmd_touch(const char *path) {
    if (!path || strlen(path) == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Usage: touch <filepath>\n");
        return;
    }
    if (vfs_create(path, (const uint8_t *)"", 0, false)) {
        kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "Created file '%s'.\n", path);
    } else {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Failed to create file '%s'.\n", path);
    }
}

static void cmd_write(const char *args) {
    if (!args || strlen(args) == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Usage: write <filepath> <content>\n");
        return;
    }

    char path[64];
    size_t i = 0;
    while (args[i] && !isspace(args[i]) && i < sizeof(path) - 1) {
        path[i] = args[i];
        i++;
    }
    path[i] = '\0';

    while (args[i] && isspace(args[i])) i++;
    const char *content = &args[i];

    if (!vfs_exists(path)) {
        vfs_create(path, (const uint8_t *)content, strlen(content), false);
        kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "Created and wrote to '%s'.\n", path);
    } else {
        if (vfs_write(path, (const uint8_t *)content, strlen(content))) {
            kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "Updated '%s'.\n", path);
        } else {
            kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Failed to write (read-only file?).\n");
        }
    }
}

static void cmd_rm(const char *path) {
    if (!path || strlen(path) == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Usage: rm <filepath>\n");
        return;
    }
    if (vfs_delete(path)) {
        kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK, "Deleted '%s'.\n", path);
    } else {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Failed to delete '%s' (not found or read-only).\n", path);
    }
}

static void cmd_date(void) {
    char buf[64];
    rtc_print_formatted(buf, sizeof(buf));
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "CMOS RTC Time: %s\n", buf);
}

static void cmd_reboot(void) {
    kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Rebooting AdamOS...\n");
    serial_printf("[SYSTEM] Rebooting...\n");
    timer_sleep(50); // wait 500ms

#ifdef __riscv
    MMIO32(TEST_BASE) = 0x7777;     // QEMU virt reset
    while (1) asm volatile("wfi");
#else
    // Pulse 8042 keyboard controller reset line
    uint8_t good = 0x02;
    while (good & 0x02)
        good = inb(0x64);
    outb(0x64, 0xFE);

    // Fallback: triple fault
    asm volatile("cli; movl $0, %eax; movl %eax, %cr3");
#endif
}

void shell_execute_command(char *cmd_line) {
    while (isspace(*cmd_line)) cmd_line++;
    if (*cmd_line == '\0') return;

    // Parse command and argument
    char cmd[64];
    size_t i = 0;
    while (cmd_line[i] && !isspace(cmd_line[i]) && i < sizeof(cmd) - 1) {
        cmd[i] = cmd_line[i];
        i++;
    }
    cmd[i] = '\0';

    while (cmd_line[i] && isspace(cmd_line[i])) i++;
    char *arg = &cmd_line[i];

    if (strcmp(cmd, "help") == 0) {
        cmd_help();
    } else if (strcmp(cmd, "sysinfo") == 0) {
        cmd_sysinfo();
    } else if (strcmp(cmd, "mem") == 0) {
        cmd_mem();
    } else if (strcmp(cmd, "ai") == 0) {
        cmd_ai(arg);
    } else if (strcmp(cmd, "chat") == 0) {
        cmd_chat();
    } else if (strcmp(cmd, "ai-bench") == 0) {
        cmd_ai_bench();
    } else if (strcmp(cmd, "ai-models") == 0) {
        cmd_ai_models();
    } else if (strcmp(cmd, "ai-train") == 0) {
        cmd_ai_train(arg);
    } else if (strcmp(cmd, "ls") == 0) {
        cmd_ls();
    } else if (strcmp(cmd, "cat") == 0) {
        cmd_cat(arg);
    } else if (strcmp(cmd, "touch") == 0) {
        cmd_touch(arg);
    } else if (strcmp(cmd, "write") == 0) {
        cmd_write(arg);
    } else if (strcmp(cmd, "rm") == 0) {
        cmd_rm(arg);
    } else if (strcmp(cmd, "date") == 0) {
        cmd_date();
    } else if (strcmp(cmd, "clear") == 0) {
        terminal_clear();
    } else if (strcmp(cmd, "echo") == 0) {
        kprintf("%s\n", arg);
    } else if (strcmp(cmd, "color") == 0) {
        int c = atoi(arg);
        if (c >= 0 && c <= 15) {
            terminal_set_color((vga_color_t)c, VGA_COLOR_BLACK);
            kprintf("Terminal color set to %d.\n", c);
        } else {
            kprintf("Color code must be between 0 and 15.\n");
        }
    } else if (strcmp(cmd, "reboot") == 0) {
        cmd_reboot();
    } else if (strcmp(cmd, "panic") == 0) {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Triggering test kernel exception...\n");
#ifdef __riscv
        asm volatile("ebreak");     // RISC-V does not trap on divide by zero
#else
        volatile int zero = 0;
        volatile int crash = 10 / zero;
        (void)crash;
#endif
    } else {
        // Automatically route unrecognized commands through local AI assistant
        kprintf_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK, "(Interpreting as AI prompt...)\n");
        cmd_ai(cmd_line);
    }
}

void shell_init(void) {
    serial_printf("[SHELL] AdamOS interactive shell ready.\n");
}

void shell_run(void) {
    char cmd_buffer[CMD_BUFFER_SIZE];

    while (1) {
        kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "adam> ");
        kgetline(cmd_buffer, sizeof(cmd_buffer));
        shell_execute_command(cmd_buffer);
    }
}
