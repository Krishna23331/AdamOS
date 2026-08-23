# AdamOS — Hardware Drivers & Low-Level Interfaces

This document provides complete technical specifications for all hardware drivers, I/O ports, interrupt mappings, and register structures implemented in the AdamOS kernel.

---

## 1. Hardware Map & I/O Port Allocations

| Subsystem | Base I/O Ports | IRQ | Vector | Description |
|---|---|---|---|---|
| **VGA CRT Controller** | `0x3D4`, `0x3D5` | — | — | Cursor positioning and CRT index/data registers |
| **VGA Framebuffer** | `0x000B8000` | — | — | 80x25 character and attribute memory (32KB) |
| **PIC 1 (Master)** | `0x20` (Cmd), `0x21` (Data) | — | `0x20` - `0x27` (32 - 39) | Programmable Interrupt Controller (Master) |
| **PIC 2 (Slave)** | `0xA0` (Cmd), `0xA1` (Data) | — | `0x28` - `0x2F` (40 - 47) | Programmable Interrupt Controller (Slave) |
| **PIT 8254 Timer** | `0x40` (Ch0), `0x43` (Cmd) | IRQ0 | `0x20` (32) | Programmable Interval Timer (100Hz square wave) |
| **PS/2 Keyboard** | `0x60` (Data), `0x64` (Status/Cmd) | IRQ1 | `0x21` (33) | 8042 Keyboard Controller |
| **UART 16550 Serial** | `0x3F8` - `0x3FF` (COM1) | IRQ4 | `0x24` (36) | Serial Port Communication (38400 baud, 8N1) |
| **CMOS Real-Time Clock** | `0x70` (Addr), `0x71` (Data) | IRQ8 | `0x28` (40) | Motorola MC146818 RTC & NVRAM |
| **I/O Delay Port** | `0x80` | — | — | Unused diagnostic port used for bus cycle delay |

---

## 2. Interrupt Subsystem & 8259 PIC Remapping

```mermaid
graph TD
    subgraph "Hardware Devices"
        PIT["PIT Timer (IRQ0)"]
        KBD["PS/2 Keyboard (IRQ1)"]
        SERIAL_DEV["COM1 Serial (IRQ4)"]
        RTC_DEV["CMOS RTC (IRQ8)"]
    end

    subgraph "8259 PIC (Remapped to 0x20..0x2F)"
        MASTER_PIC["Master PIC (Ports 0x20, 0x21)<br/>Vectors: 32 - 39"]
        SLAVE_PIC["Slave PIC (Ports 0xA0, 0xA1)<br/>Vectors: 40 - 47"]
        CASCADE["IRQ2 Cascade Link"]
    end

    subgraph "CPU & IDT"
        IDTR["IDT Pointer (256 Gates, 8 bytes each)"]
        CPU_CORE["x86 CPU Core"]
        ISR_DISPATCH["C Interrupt Dispatcher (irq_handler / isr_handler)"]
    end

    PIT -->|Line 0| MASTER_PIC
    KBD -->|Line 1| MASTER_PIC
    SERIAL_DEV -->|Line 4| MASTER_PIC
    RTC_DEV -->|Line 0| SLAVE_PIC

    SLAVE_PIC --> CASCADE
    CASCADE --> MASTER_PIC
    MASTER_PIC --> CPU_CORE
    CPU_CORE --> IDTR
    IDTR --> ISR_DISPATCH
```

### PIC Initialization Sequence (ICW1 - ICW4)
1. **ICW1** (`0x11` to `0x20` & `0xA0`): Begin initialization in cascade mode.
2. **ICW2** (`0x20` to `0x21`, `0x28` to `0xA1`): Set vector offsets (Master $\rightarrow$ 32, Slave $\rightarrow$ 40).
3. **ICW3** (`0x04` to `0x21`, `0x02` to `0xA1`): Inform Master of Slave on IRQ2; configure Slave identity.
4. **ICW4** (`0x01` to `0x21`, `0x01` to `0xA1`): Enable 8086 mode operation.

---

## 3. PS/2 Keyboard Driver (IRQ1) Flowchart

```mermaid
flowchart TD
    KEY_EVENT["Key Press / Release on Hardware"] --> INT_FIRED["CPU Interrupt 33 (IRQ1)"]
    INT_FIRED --> READ_PORT["Read Scan Code from Port 0x60"]
    READ_PORT --> CHECK_RELEASE{"Bit 7 Set (0x80)?"}
    
    CHECK_RELEASE -->|Yes (Key Release)| HANDLE_REL["Clear Shift State if Scancode is 0x2A or 0x36"]
    CHECK_RELEASE -->|No (Key Press)| CHECK_SPECIAL{"Special Key?"}

    CHECK_SPECIAL -->|Shift Pressed| SET_SHIFT["Set shift_pressed = true"]
    CHECK_SPECIAL -->|Caps Lock| TOGGLE_CAPS["Toggle caps_lock = !caps_lock"]
    CHECK_SPECIAL -->|Standard ASCII| MAP_ASCII["Lookup in kbd_us_base or kbd_us_shift Table"]

    MAP_ASCII --> APPLY_CASE["Apply Shift & CapsLock Transformations"]
    APPLY_CASE --> PUSH_RING["Push Character into 256-Byte Ring Buffer (kb_buffer)"]
    PUSH_RING --> PIC_EOI["Send EOI to Master PIC (0x20 -> Port 0x20)"]
    HANDLE_REL --> PIC_EOI
    SET_SHIFT --> PIC_EOI
    TOGGLE_CAPS --> PIC_EOI
    PIC_EOI --> RET_INT["iret"]
```

---

## 4. VGA Text Mode Console Driver (`0xB8000`)

The VGA text frame buffer starts at physical address `0x000B8000`. Each screen cell consists of two contiguous bytes:

```
┌─────────────────────────┬─────────────────────────┐
│     Byte 1: ASCII       │     Byte 2: Attribute   │
│  Character (0 - 255)    │  Background (4) | FG (4)│
└─────────────────────────┴─────────────────────────┘
```

- **Screen Dimensions**: 80 columns $\times$ 25 rows = 2,000 character cells (4,000 bytes).
- **Hardware Cursor Positioning**:
  ```c
  uint16_t pos = row * 80 + col;
  outb(0x3D4, 0x0F); outb(0x3D5, (uint8_t)(pos & 0xFF));        // Low byte
  outb(0x3D4, 0x0E); outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF)); // High byte
  ```

---

## 5. UART 16550 Serial Driver (COM1)

- **Port Base**: `0x3F8`
- **Baud Rate**: 38,400 (Divisor = 3, Base clock = 115,200 Hz).
- **Data Format**: 8 data bits, no parity bit, 1 stop bit (8N1).
- **Line Status Register (LSR, `0x3FD`)**:
  - Bit 0: Data Ready (Received data available in receiver buffer).
  - Bit 5: Transmitter Holding Register Empty (Ready to accept new byte).
- **Safe Transmit Routine**: Includes bounded timeout loop to guarantee the kernel never hangs if the serial interface is detached or busy.
