# AdamOS Documentation Index

Welcome to the comprehensive technical documentation for **AdamOS**.

---

## 📚 Documentation Map

| Document | Description |
|---|---|
| 📑 [**Complete Architecture Specification**](file:///home/krishna/Projects/AdamOS/docs/architecture.md) | High-level system architecture diagram, boot lifecycle flowchart, Entity-Relationship subsystem model, local AI execution pipeline, heap memory mechanics, and exhaustive file-by-file descriptions for all kernel and assembly files. |
| 🧠 [**Adam-AI (MicroTensor) Engine**](file:///home/krishna/Projects/AdamOS/docs/ai-engine.md) | Deep dive into the bare-metal tensor engine, forward pass mathematics, activation functions (GELU, Softmax, ReLU), on-kernel gradient descent training demo, and MFLOPS performance benchmarks. |
| 🔌 [**Hardware Drivers & Low-Level Interfaces**](file:///home/krishna/Projects/AdamOS/docs/drivers-and-hardware.md) | Complete I/O port mapping, 8259 PIC remapping, PIT 8254 timer, PS/2 keyboard ring buffer, VGA text frame buffer (0xB8000), UART 16550 serial port, and CMOS Real-Time Clock specifications. |
| 📝 [**Week 1 Build Log**](file:///home/krishna/Projects/AdamOS/docs/week-01.md) | Initial project build log and progress notes. |

---

## 🚀 Quick Execution Guide

To build and run AdamOS in QEMU:

```bash
cd OS
make clean
make all
make run          # GUI mode with VGA display and serial console
```
