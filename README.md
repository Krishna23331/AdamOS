# AdamOS — AI-Native Operating System & Intelligent Assistant

AdamOS is an AI-native operating system designed to run local artificial intelligence directly on bare metal as well as provide an intelligent voice-first assistant layer.

---

## 🚀 Repository Structure

```
AdamOS/
├── OS/             # Bare-metal x86 Operating System (Built from scratch)
│   ├── arch/       # Assembly bootstrap, GDT, IDT, ISRs, hardware I/O
│   ├── kernel/     # Drivers, Memory heap, RAMFS, Shell, MicroTensor AI Engine
│   ├── linker.ld   # 1MB Kernel Linker Script
│   └── Makefile    # Build and QEMU execution targets
├── core/           # Desktop orchestration layer: main loop, LLM integration
├── voice/          # Wake word, speech-to-text (faster-whisper), text-to-speech
├── memory/         # Persistent memory (SQLite)
├── actions/        # System-control functions
└── docs/           # Architecture and build logs
```

---

## ⚡ 1. Bare-Metal Operating System (`OS/`)

AdamOS features a from-scratch 32-bit protected mode kernel equipped with:
- **Multiboot 1 standard bootstrap** with FPU/SSE vector math enablement.
- **Global Descriptor Table (GDT)** & **Interrupt Descriptor Table (IDT)** for 256 gates with CPU exception handling.
- **Hardware Drivers**:
  - VGA Color Text Mode Display (`0xB8000`)
  - PS/2 Keyboard Driver with IRQ1 interrupt-driven ring buffer
  - PIT 8254 Timer at 100Hz with sleep & uptime tracking
  - UART 16550 Serial Driver (COM1 at 38400 baud)
  - CMOS Real-Time Clock (RTC) date/time synchronization
- **Memory Management**:
  - Dynamic kernel heap allocator (`kmalloc`, `kfree`, `kcalloc`, `krealloc`) with free-list coalescing.
- **Virtual File System (RAMFS)**:
  - In-memory filesystem supporting `/etc/os-release`, `/etc/adam.conf`, `/data/knowledge.txt`, etc.
- **Adam-AI Bare-Metal Inference Engine (MicroTensor)**:
  - Matrix multiplication, dense linear layers, non-linear activations (ReLU, GELU, Softmax).
  - Neural intent classifier and local autoregressive synthesis.
  - On-kernel gradient descent training demo (`ai-train`) and MFLOPS performance benchmark (`ai-bench`).

### Quick Start (OS Kernel)

```bash
cd OS
make clean
make all
make run          # Runs in QEMU with VGA and Serial
```

---

## 🎙️ 2. Desktop Assistant Layer

```bash
python -m venv venv
source venv/bin/activate
pip install -r requirements.txt
python core/adam.py
```

---

## 📜 License

Dual-licensed:
- **AGPL v3** for open-source / personal use — see [LICENSE](file:///home/krishna/Projects/AdamOS/LICENSE)
- **Commercial license** required for closed-source or embedded commercial use — see [COMMERCIAL-LICENSE.md](file:///home/krishna/Projects/AdamOS/COMMERCIAL-LICENSE.md)
