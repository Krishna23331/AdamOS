# AdamOS Documentation Index

Welcome to the comprehensive technical documentation for **AdamOS**.

---

## 📚 Documentation Map

| Document | Description |
|---|---|
| 📑 [**Complete Architecture Specification**](architecture.md) | High-level system architecture diagram, boot lifecycle flowchart, subsystem model, local AI execution pipeline, heap memory mechanics, and exhaustive file-by-file descriptions for all kernel and assembly files. |
| 🧠 [**Adam-AI (MicroTensor) Engine**](ai-engine.md) | Deep dive into the bare-metal tensor engine, forward pass mathematics, activation functions (GELU, Softmax, ReLU), on-kernel gradient descent training demo, and MFLOPS performance benchmarks. |
| 🔌 [**Hardware Drivers & Low-Level Interfaces**](drivers-and-hardware.md) | Complete I/O port mapping, 8259 PIC remapping, PIT 8254 timer, PS/2 keyboard ring buffer, VGA text frame buffer (`0xB8000`), UART 16550 serial port, and CMOS Real-Time Clock specifications. |
| 💻 [**Kernel Subsystem Guide**](../OS/README.md) | Bare-metal x86 kernel build system, available shell commands, and execution modes. |
| 🏠 [**Project Root Readme**](../README.md) | High-level overview, quick start guides, features summary, and licensing. |

---

## 🚀 Quick Execution Guide

To build and run AdamOS in QEMU:

```bash
cd OS
make clean
make all
make run          # GUI mode with VGA display and serial console
```
