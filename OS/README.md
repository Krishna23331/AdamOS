# AdamOS — Bare-Metal AI-Native Operating System

AdamOS is a custom, from-scratch 32-bit x86 multitasking-ready operating system specifically designed to run local neural network and tensor compute directly on bare metal without depending on third-party runtime environments.

---

## Key Features & Architecture

```
 ┌────────────────────────────────────────────────────────────┐
 │                 AdamOS Interactive Shell                   │
 │   - AI Query & Conversational Chat ("ai <prompt>", "chat") │
 │   - System Diagnostics (sysinfo, mem, date, panic)         │
 │   - Virtual File System Operations (ls, cat, touch, write) │
 ├────────────────────────────────────────────────────────────┤
 │                Adam-AI Engine (MicroTensor)                │
 │   - Matrix Multiplication, Dense Layers, Bias Addition     │
 │   - Non-linear Activations: ReLU, Fast GELU, Softmax       │
 │   - Intent Classifier & Autoregressive Synthesis           │
 │   - On-Kernel Backpropagation & Gradient Descent Demo      │
 ├────────────────────────────────────────────────────────────┤
 │                 Kernel Subsystems & Storage                │
 │   - In-Memory Virtual File System (RAMFS)                  │
 │   - Dynamic Kernel Heap Allocator (kmalloc, kfree)         │
 │   - Memory Telemetry & Block Management                    │
 ├────────────────────────────────────────────────────────────┤
 │                    Hardware Drivers                        │
 │   - VGA Color Text Console (80x25 with AdamOS styling)     │
 │   - PS/2 Keyboard Driver (IRQ1, Scancode Translation)      │
 │   - PIT 8254 Timer (IRQ0, 100Hz Tick Generator & Sleep)    │
 │   - PIC 8259 Programmable Interrupt Controller             │
 │   - GDT (Global Descriptor Table, 4GB Flat Mode)           │
 │   - IDT (Interrupt Descriptor Table, 256 Gates & ISRs)     │
 │   - UART 16550 Serial Driver (COM1 at 38400 Baud)          │
 │   - CMOS Real-Time Clock (RTC Date & Time)                 │
 ├────────────────────────────────────────────────────────────┤
 │                  Bootloader & Bootstrap                    │
 │   - Multiboot 1 Compliant Header                           │
 │   - FPU & SSE SIMD Enablement                              │
 └────────────────────────────────────────────────────────────┘
```

---

## File Structure

```
OS/
├── arch/
│   └── x86_64/
│       ├── boot.asm         # Multiboot header, stack, FPU/SSE enable, kmain jump
│       ├── gdt.asm          # GDT flush and 32-bit far jump (CS: 0x08)
│       ├── idt.asm          # IDT load assembly helper (lidt)
│       ├── isr.asm          # CPU exception stubs (0-31) & IRQ handlers (32-47)
│       └── io.asm           # Port I/O primitives (inb, outb, inw, outw, inl, outl)
├── kernel/
│   ├── types.h              # Exact-width integer types and register structs
│   ├── io.h                 # Port I/O prototypes and inline helpers
│   ├── string.h / string.c  # Freestanding C runtime (memset, memcpy, vsnprintf, etc.)
│   ├── terminal.h / terminal.c # VGA text console driver (colors, cursor, scrolling)
│   ├── serial.h / serial.c  # UART 16550 COM1 serial driver for logs/headless I/O
│   ├── gdt.h / gdt.c        # Global Descriptor Table setup (5 flat segments)
│   ├── idt.h / idt.c        # Interrupt Descriptor Table (256 gates)
│   ├── interrupts.h / interrupts.c # PIC 8259, PIT timer (100Hz), PS/2 keyboard
│   ├── rtc.h / rtc.c        # CMOS Real-Time Clock driver
│   ├── memory.h / memory.c  # Dynamic heap allocator (kmalloc, kfree, kcalloc)
│   ├── vfs.h / vfs.c        # In-memory RAMFS virtual filesystem
│   ├── ai.h / ai.c          # Adam-AI MicroTensor engine & neural inference
│   ├── shell.h / shell.c    # Interactive shell CLI
│   └── kernel.c             # System bootstrap, subsystem initialization, banner
├── linker.ld                # Linker script (1MB load address)
└── Makefile                 # Compilation, linking, and QEMU execution targets
```

---

## Building and Running

### Prerequisites

Ensure you have the following installed on your system:
- `gcc` (with 32-bit multilib support)
- `nasm` (Netwide Assembler)
- `ld` (GNU Linker)
- `qemu-system-i386` or `qemu-system-x86_64`

### Build

```bash
cd OS
make clean
make all
```

This generates `adam_os.bin`.

### Run in QEMU

1. **Graphical Mode (VGA Display + Serial Output)**:
   ```bash
   make run
   ```

2. **Terminal Curses Mode**:
   ```bash
   make run-curses
   ```

3. **Headless Mode (Serial Console)**:
   ```bash
   make run-headless
   ```

---

## Available Shell Commands

| Command | Description |
|---|---|
| `help` | List all available built-in commands |
| `ai <prompt>` | Query the local bare-metal neural network inference engine |
| `chat` | Enter conversational AI interaction mode |
| `ai-bench` | Run MicroTensor matrix math and MFLOPS performance benchmark |
| `ai-models` | Inspect active neural model architecture and parameter count |
| `ai-train [epochs]` | Run on-kernel backpropagation & gradient descent training demo |
| `sysinfo` | Display kernel diagnostics, uptime, and driver status |
| `mem` | Display physical and dynamic kernel heap allocation stats |
| `date` | Query CMOS Real-Time Clock timestamp |
| `ls` | List files and nodes in the Virtual File System |
| `cat <path>` | Display file contents from RAMFS |
| `touch <path>` | Create a new file in RAMFS |
| `write <path> <msg>` | Write content to a file |
| `rm <path>` | Delete a file from RAMFS |
| `clear` | Clear the terminal display |
| `color <0-15>` | Change terminal foreground text color |
| `reboot` | Reset system via 8042 keyboard controller |
| `panic` | Trigger test kernel CPU exception to demonstrate fault handler |
