<div align="center">

# 🌌 AdamOS

### **AI-Native Bare-Metal Operating System & Intelligent Assistant**

[![Target Architecture](https://img.shields.io/badge/Architecture-x86_32--bit-blue.svg?style=for-the-badge&logo=cpu)](https://github.com/)
[![Kernel](https://img.shields.io/badge/Kernel-Freestanding_C_%26_NASM-orange.svg?style=for-the-badge&logo=c)](https://github.com/)
[![AI Engine](https://img.shields.io/badge/AI_Engine-MicroTensor_Neural_Core-purple.svg?style=for-the-badge&logo=deepmind)](https://github.com/)
[![Multiboot](https://img.shields.io/badge/Bootloader-Multiboot_1_Standard-brightgreen.svg?style=for-the-badge)](https://github.com/)
[![License](https://img.shields.io/badge/License-AGPL_v3_%2F_Commercial-red.svg?style=for-the-badge)](LICENSE)

<p align="center">
  <b>AdamOS</b> is an AI-native, multitasking-ready operating system built from scratch in freestanding C and x86 assembly.<br/>
  It executes machine learning inference, tensor algebra, and intent classification directly on bare-metal hardware without standard C library runtime dependencies.
</p>

</div>

---

## 🌟 Overview

AdamOS bridges the gap between low-level systems programming and on-device artificial intelligence through a unified dual-paradigm architecture:

1. **Bare-Metal Operating System (`OS/`)**:
   - Monolithic 32-bit protected mode kernel booted via Multiboot 1 standard.
   - Native **MicroTensor AI Engine**: Freestanding neural network inference, fast activation functions (GELU, ReLU, Softmax), intent classification, on-kernel gradient descent training demo, and MFLOPS benchmarking.
   - Comprehensive hardware abstraction: VGA 80x25 text console, PS/2 keyboard driver, PIT 8254 timer (100Hz), 8259 PIC remapping, UART 16550 serial interface, and CMOS RTC driver.
   - Dynamic memory management: Boundary-tag coalescing heap allocator (`kmalloc`, `kfree`, `kcalloc`, `krealloc`).
   - Virtual File System (RAMFS) with live file creation, inspection, and system configuration nodes.
   - Full interactive shell with color-coded CLI and system diagnostics.

2. **Desktop Voice Assistant Layer (`core/`, `voice/`)**:
   - Python-based speech-to-text (`faster-whisper`), text-to-speech (`pyttsx3`), and native offline neural network inference (`core/neural_net.py`) with zero external API calls or cloud dependencies.

---

## 🏗️ System Architecture

```mermaid
graph TD
    subgraph "User & Application Interface"
        CLI["Interactive AdamOS Shell<br/>(adam> prompt)"]
        AI_CMD["AI Query & Conversational Mode<br/>('ai <prompt>', 'chat')"]
        SYS_TOOLS["System Tools & Diagnostics<br/>(sysinfo, mem, date, panic)"]
        FS_TOOLS["Virtual File System Tools<br/>(ls, cat, touch, write, rm)"]
        AI_TOOLS["AI Profiling & Training<br/>(ai-bench, ai-models, ai-train)"]
    end

    subgraph "Adam-AI Core (MicroTensor Engine)"
        TENSOR_CORE["Tensor Math Core<br/>(Matrix Multiplication, Bias Add)"]
        ACTIVATIONS["Fast Activations<br/>(Fast GELU, ReLU, Softmax, Sigmoid)"]
        INTENT_NET["Multi-Layer Perceptron (MLP)<br/>Intent Classifier (32 -> 64 -> 8)"]
        TOKENIZER["Semantic Tokenizer & Vocabulary Matcher"]
        TRAIN_CORE["On-Kernel Backprop & Gradient Descent Demo"]
    end

    subgraph "Kernel Subsystems & Storage"
        VFS["Virtual File System (RAMFS)<br/>(/etc, /data, /models nodes)"]
        HEAP["Dynamic Heap Allocator<br/>(kmalloc, kfree, free-list coalescing)"]
    end

    subgraph "Hardware Abstraction & Drivers"
        VGA["VGA Text Console Driver<br/>(0xB8000, 80x25, Color Formatting)"]
        KBD["PS/2 Keyboard Driver<br/>(IRQ1, Scan Code Ring Buffer)"]
        TIMER["PIT 8254 Timer Driver<br/>(IRQ0, 100Hz System Ticks & Sleep)"]
        SERIAL["UART 16550 Serial Driver<br/>(COM1 0x3F8, 38400 Baud)"]
        RTC["CMOS Real-Time Clock Driver<br/>(Ports 0x70/0x71, UTC Date & Time)"]
        PIC["8259 PIC Driver<br/>(Master 0x20..0x27, Slave 0x28..0x2F)"]
        IDT_DRV["IDT Subsystem<br/>(256 Interrupt Gates & ISRs)"]
        GDT_DRV["GDT Subsystem<br/>(4GB Flat Code/Data Segments)"]
    end

    subgraph "Bootstrap & CPU"
        BOOT["Multiboot 1 Bootstrap (boot.asm)"]
        FPU_SSE["x87 FPU & SSE SIMD Enablement (CR0/CR4)"]
        CPU_HW["x86 / x86_64 Hardware CPU & Bus"]
    end

    CLI --> AI_CMD
    CLI --> SYS_TOOLS
    CLI --> FS_TOOLS
    CLI --> AI_TOOLS

    AI_CMD --> INTENT_NET
    AI_TOOLS --> TENSOR_CORE
    AI_TOOLS --> TRAIN_CORE
    INTENT_NET --> TOKENIZER
    INTENT_NET --> TENSOR_CORE
    INTENT_NET --> ACTIVATIONS

    CLI --> VFS
    SYS_TOOLS --> HEAP
    SYS_TOOLS --> RTC
    SYS_TOOLS --> TIMER

    INTENT_NET --> HEAP
    VFS --> HEAP

    CLI --> VGA
    CLI --> KBD
    SYS_TOOLS --> SERIAL

    VGA --> CPU_HW
    KBD --> PIC
    TIMER --> PIC
    SERIAL --> CPU_HW
    RTC --> CPU_HW
    PIC --> IDT_DRV
    IDT_DRV --> CPU_HW
    GDT_DRV --> CPU_HW
    BOOT --> FPU_SSE
    FPU_SSE --> GDT_DRV
```

---

## ⚡ Bare-Metal Kernel Features

### 🧠 Adam-AI Engine (`MicroTensor`)
- **Freestanding Math Runtime**: Implements embedded Taylor-series math approximations (`fast_exp`, `fast_tanh`, `fast_gelu`, `fast_softmax`, `fast_sqrt`) without linking `libm` or `libc`.
- **Feedforward Neural Network**: 32-dimensional input feature space $\rightarrow$ 64-neuron hidden layer with GELU activation $\rightarrow$ 8-class softmax intent classification head.
- **On-Kernel Learning**: In-memory backpropagation and gradient descent demo (`ai-train`) running directly on kernel memory.
- **Benchmarking Suite**: Real-time matrix multiplication throughput and MFLOPS performance benchmark (`ai-bench`).

### ⚙️ Core Kernel Subsystems
- **CPU Bootstrap & Initialization**: Multiboot 1 standard compliant header, stack configuration, enabling x87 FPU and SSE SIMD vector units via `CR0` and `CR4` control registers.
- **Memory Segmentation & Interrupts**:
  - **GDT**: 5-descriptor flat memory model (Null, Kernel Code `0x08`, Kernel Data `0x10`, User Code `0x18`, User Data `0x20`).
  - **IDT & ISRs**: 256 interrupt gates handling CPU faults (0–31) with register dump diagnostics and hardware IRQs (32–47).
- **Hardware Drivers**:
  - **VGA Text Mode Console**: Memory-mapped I/O at `0x000B8000`, 80x25 resolution, 16-color support, hardware cursor tracking, and smooth scrolling.
  - **PS/2 Keyboard**: IRQ1 interrupt-driven ring buffer with US QWERTY scancode set 1 decoding and modifier key tracking (Shift, Caps Lock).
  - **PIT 8254 Timer**: IRQ0 programmed at 100Hz (10ms tick interval), system uptime counter, and `timer_sleep` delay routines.
  - **UART 16550 Serial**: COM1 port (`0x3F8`) configured at 38400 baud, 8N1 for kernel debugging, headless execution, and telemetry mirroring.
  - **CMOS RTC**: Real-Time Clock reader via ports `0x70`/`0x71` with BCD-to-binary conversion and UTC timestamp generation.
- **Dynamic Heap Memory Allocator**: Free-list memory manager with block headers/footers, automatic adjacent chunk coalescing (`kmalloc`, `kfree`, `kcalloc`, `krealloc`), and memory statistics telemetry.
- **Virtual File System (RAMFS)**: In-memory filesystem supporting node creation, file read/write, deletion, and pre-populated system configuration files (`/etc/os-release`, `/etc/adam.conf`, `/data/knowledge.txt`, `/models/intent.bin`).

---

## 💻 Interactive Shell Commands

The AdamOS kernel includes a built-in shell accessible via the VGA terminal or serial console:

| Command | Category | Description |
|---|---|---|
| `help` | General | Display list of all available kernel commands |
| `ai <prompt>` | AI Core | Query the bare-metal neural network inference engine |
| `chat` | AI Core | Enter interactive conversational AI mode |
| `ai-bench` | AI Core | Run MicroTensor matrix operations and MFLOPS performance benchmark |
| `ai-models` | AI Core | Display active neural network architecture and parameter count |
| `ai-train [epochs]` | AI Core | Execute on-kernel backpropagation & gradient descent training demo |
| `sysinfo` | System | Display kernel version, uptime, hardware drivers, and system telemetry |
| `mem` | System | Display physical and dynamic kernel heap allocation statistics |
| `date` | System | Read formatted date and time from the CMOS Real-Time Clock |
| `ls` | Storage | List all files and directories in the Virtual File System (RAMFS) |
| `cat <path>` | Storage | Display contents of a file in RAMFS |
| `touch <path>` | Storage | Create a new empty file in RAMFS |
| `write <path> <msg>` | Storage | Write text content to a file |
| `rm <path>` | Storage | Delete a file from RAMFS |
| `clear` | Terminal | Clear the VGA screen buffer |
| `color <0-15>` | Terminal | Change the terminal foreground text color |
| `echo <text>` | Terminal | Print text to the console |
| `reboot` | Power | Trigger software reboot via 8042 keyboard controller |
| `panic` | Diagnostics | Trigger a kernel CPU exception to demonstrate fault handler |

---

## 📁 Repository Layout

```
AdamOS/
├── OS/                         # Bare-Metal x86 Kernel Subsystem
│   ├── arch/
│   │   └── x86_64/
│   │       ├── boot.asm        # Multiboot header, stack setup, FPU/SSE enablement
│   │       ├── gdt.asm         # GDT descriptor flush & 32-bit segment reload
│   │       ├── idt.asm         # lidt instruction loader
│   │       ├── isr.asm         # CPU exception stubs (0-31) & IRQ handlers (32-47)
│   │       └── io.asm          # Low-level port I/O routines (inb, outb, inw, outw, inl, outl)
│   ├── kernel/
│   │   ├── types.h             # Integer types, register structs, boolean definitions
│   │   ├── io.h                # Port I/O inline helper functions
│   │   ├── string.h / .c       # Freestanding C string runtime (memcpy, memset, vsnprintf)
│   │   ├── terminal.h / .c     # VGA 80x25 text console driver & formatted kprintf
│   │   ├── serial.h / .c       # UART 16550 COM1 serial driver & logging
│   │   ├── gdt.h / .c          # Global Descriptor Table setup
│   │   ├── idt.h / .c          # Interrupt Descriptor Table & gate installation
│   │   ├── interrupts.h / .c   # 8259 PIC, PIT 8254 timer (100Hz), PS/2 keyboard driver
│   │   ├── rtc.h / .c          # CMOS Real-Time Clock driver
│   │   ├── memory.h / .c       # Dynamic heap allocator (kmalloc, kfree, kcalloc, krealloc)
│   │   ├── vfs.h / .c          # In-memory RAMFS Virtual File System
│   │   ├── ai.h / .c           # Adam-AI MicroTensor neural network & inference engine
│   │   ├── shell.h / .c        # Interactive kernel shell CLI
│   │   └── kernel.c            # Kernel bootstrap sequence & subsystem orchestrator
│   ├── linker.ld               # 1MB kernel load address linker script
│   ├── Makefile                # Build targets, ISO creation, and QEMU runners
│   └── README.md               # Kernel-specific technical overview
├── core/                       # Desktop Assistant: Main loop & neural network core
│   ├── adam.py                 # Interactive voice loop orchestration
│   └── neural_net.py           # Self-contained offline neural network engine
├── voice/                      # Audio I/O pipeline
│   ├── stt.py                  # Speech-to-Text using faster-whisper & sounddevice
│   └── tts.py                  # Text-to-Speech using pyttsx3
├── memory/                     # Persistent assistant memory module
├── actions/                    # System automation & tool action handlers
├── docs/                       # Technical Specifications & Architecture Documentation
│   ├── README.md               # Documentation map & index
│   ├── architecture.md         # Full system architecture, lifecycles, and subsystem guide
│   ├── ai-engine.md            # MicroTensor mathematical formulations & pipeline
│   └── drivers-and-hardware.md # I/O port assignments, PIC/PIT/VGA/UART driver specs
├── requirements.txt            # Python dependencies for desktop assistant
├── LICENSE                     # AGPL v3 Open Source License
└── COMMERCIAL-LICENSE.md       # Commercial Licensing Terms
```

---

## 🚀 Quick Start Guide

### 1. Prerequisites

To build and emulate the bare-metal kernel, install the following tools:

```bash
# Ubuntu / Debian
sudo apt update
sudo apt install build-essential nasm qemu-system-x86 grub-pc-bin xorriso

# Arch Linux
sudo pacman -S base-devel nasm qemu-system-x86 grub libisoburn

# macOS (Homebrew)
brew install nasm qemu x86_64-elf-gcc
```

---

### 2. Building & Running the Kernel (`OS/`)

Navigate to the `OS/` directory:

```bash
cd OS
```

#### Compile the Kernel
```bash
make clean
make all
```
*This generates the 32-bit ELF kernel binary `adam_os.bin`.*

#### Run in QEMU

- **Standard Graphical Mode (VGA Window + Serial in Terminal)**:
  ```bash
  make run
  ```

- **Terminal Curses Mode**:
  ```bash
  make run-curses
  ```

- **Headless Serial Mode (Pure CLI / Cloud VMs)**:
  ```bash
  make run-headless
  ```

- **Generate Bootable GRUB ISO**:
  ```bash
  make iso
  ```
  *Produces `adam_os.iso` for flashing to physical media or USB drives.*

---

### 3. Running the Desktop Assistant (`core/`)

To run the voice-enabled AI assistant on your desktop (100% offline, zero API keys):

```bash
# 1. Create and activate a Python virtual environment
python3 -m venv venv
source venv/bin/activate

# 2. Install dependencies (all offline, no external AI cloud SDKs)
pip install -r requirements.txt

# 3. Launch the assistant
python core/adam.py
```

---

## 📖 Deep-Dive Technical Documentation

For in-depth architectural specifications and subsystem references, see the [`docs/`](docs/) directory:

- 📑 [**Complete Architecture Specification**](docs/architecture.md) — Boot sequence sequence diagrams, subsystem component model, memory layouts, and exhaustive file-by-file explanations.
- 🧠 [**Adam-AI (MicroTensor) Engine**](docs/ai-engine.md) — Mathematical formulations of forward pass, fast Taylor-series approximations, on-kernel gradient descent, and benchmark results.
- 🔌 [**Hardware Drivers & Low-Level Interfaces**](docs/drivers-and-hardware.md) — Comprehensive I/O port maps, 8259 PIC remapping, PIT 8254 timer, PS/2 keyboard ring buffer, and UART serial communication.
- 💻 [**Kernel Subsystem Guide**](OS/README.md) — Kernel build system, multiboot specifications, and shell commands.

---

## 📜 Licensing

AdamOS is dual-licensed:

- **Open Source Use**: Licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)** for personal and non-commercial development. See [LICENSE](LICENSE) for details.
- **Commercial Use**: For commercial deployment, proprietary hardware integration, or closed-source distribution, contact the maintainers for a commercial license. See [COMMERCIAL-LICENSE.md](COMMERCIAL-LICENSE.md).

---

<div align="center">
  <sub>Built with ❤️ from scratch for bare-metal intelligence.</sub>
</div>
