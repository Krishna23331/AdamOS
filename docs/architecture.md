# AdamOS — Complete Architecture & Subsystem Specification

AdamOS is a 32-bit x86 monolithic, AI-native bare-metal operating system engineered from scratch. It integrates low-level hardware control, memory allocation, an in-memory virtual filesystem, and a native C-based tensor and neural network inference runtime (`MicroTensor`) directly into kernel space.

---

## 1. High-Level System Architecture Diagram

```mermaid
graph TD
    subgraph "User & Application Layer"
        CLI["Interactive AdamOS Shell<br/>(adam> prompt)"]
        AI_CMD["AI Query & Conversational Mode<br/>('ai <prompt>', 'chat')"]
        SYS_TOOLS["System Tools & Diagnostics<br/>(sysinfo, mem, date, panic)"]
        FS_TOOLS["Virtual File System Tools<br/>(ls, cat, touch, write, rm)"]
        AI_TOOLS["AI Profiling & Training<br/>(ai-bench, ai-models, ai-train)"]
    end

    subgraph "Adam-AI Engine (MicroTensor)"
        TENSOR_CORE["Tensor Math Core<br/>(Matrix Multiplication, Bias Add)"]
        ACTIVATIONS["Activation Functions<br/>(Fast GELU, ReLU, Softmax, Sigmoid)"]
        INTENT_NET["Multi-Layer Perceptron (MLP)<br/>Intent Classifier (32 -> 64 -> 8)"]
        TOKENIZER["Semantic Tokenizer & Vocabulary Embedding"]
        TRAIN_CORE["On-Kernel Backprop & Gradient Descent Engine"]
    end

    subgraph "Kernel Core & Storage"
        VFS["Virtual File System (RAMFS)<br/>(/etc, /data, /models nodes)"]
        HEAP["Dynamic Heap Allocator<br/>(kmalloc, kfree, coalescing blocks)"]
        PMM["Physical Memory Manager<br/>(4KB Frame Allocator)"]
    end

    subgraph "Hardware Abstraction & Drivers"
        VGA["VGA Text Console Driver<br/>(0xB8000, 80x25, Color Formatting)"]
        KBD["PS/2 Keyboard Driver<br/>(IRQ1, Scan Code Translation, Ring Buffer)"]
        TIMER["PIT 8254 Timer Driver<br/>(IRQ0, 100Hz System Ticks & Sleep)"]
        SERIAL["UART 16550 Serial Driver<br/>(COM1 0x3F8, 38400 Baud Mirror)"]
        RTC["CMOS Real-Time Clock Driver<br/>(Ports 0x70/0x71, UTC Date & Time)"]
        PIC["8259 PIC Driver<br/>(Master 0x20->0x27, Slave 0x28->0x2F)"]
        IDT_DRV["IDT Subsystem<br/>(256 Interrupt Gates & ISR Dispatcher)"]
        GDT_DRV["GDT Subsystem<br/>(4GB Flat Code/Data Segments)"]
    end

    subgraph "Boot & Hardware"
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

## 2. Boot Lifecycle Flowchart

```mermaid
sequenceDiagram
    autonumber
    actor BIOS/QEMU as BIOS / Bootloader
    participant BootASM as arch/boot.asm
    participant GDT as kernel/gdt.c
    participant Terminal as kernel/terminal.c
    participant Serial as kernel/serial.c
    participant IDT_PIC as kernel/idt.c & interrupts.c
    participant Memory as kernel/memory.c
    participant RTC as kernel/rtc.c
    participant VFS as kernel/vfs.c
    participant AI as kernel/ai.c
    participant Shell as kernel/shell.c

    BIOS/QEMU->>BootASM: Load ELF binary at 1MB (0x00100000) & jump to _start
    Note over BootASM: Set CLI, setup 64KB stack, clear EFLAGS<br/>Enable CR0.MP/NE & CR4.OSFXSR/OSXMMEXCPT (FPU & SSE)<br/>Initialize FPU via fninit
    BootASM->>GDT: kmain() calls gdt_init()
    Note over GDT: Setup 5 descriptors (Null, Kernel Code 0x08, Kernel Data 0x10, User Code 0x18, User Data 0x20)<br/>Load GDTR via lgdt, reload segments, far retf to CS 0x08
    GDT->>Serial: serial_init()
    Note over Serial: Program 16550 UART COM1 (38400 baud, 8N1, FIFO enable)
    Serial->>Terminal: terminal_init()
    Note over Terminal: Map 0xB8000 buffer, clear screen, set light cyan theme, print ASCII banner
    Terminal->>IDT_PIC: idt_init() & interrupts_init()
    Note over IDT_PIC: Register 32 CPU Exception ISRs & 16 Hardware IRQs<br/>Remap 8259 PIC to vectors 32-47<br/>Init PIT timer at 100Hz & PS/2 keyboard on IRQ1<br/>Enable hardware interrupts via STI
    IDT_PIC->>Memory: memory_init()
    Note over Memory: Place 16MB dynamic heap immediately above _kernel_end<br/>Init block header free-list & coalescing structures
    Memory->>RTC: rtc_init()
    Note over RTC: Sync CMOS registers (0x70/0x71) for UTC date/time
    RTC->>VFS: vfs_init()
    Note over VFS: Mount RAMFS with /etc/os-release, /etc/adam.conf, /data/knowledge.txt, /models/adam_core.meta
    VFS->>AI: ai_init()
    Note over AI: Allocate weight tensors, Xavier normal weight initialization<br/>Load Adam-Core-v1 intent classifier & MicroTensor engine
    AI->>Shell: shell_init() & shell_run()
    Note over Shell: Display status summary & enter interactive command loop (adam> prompt)
```

---

## 3. Entity-Relationship & Subsystem Model

```mermaid
erDiagram
    KERNEL_CORE ||--|| GDT_DESCRIPTOR : "loads & enforces"
    KERNEL_CORE ||--|| IDT_TABLE : "dispatches interrupts"
    KERNEL_CORE ||--|| HEAP_ALLOCATOR : "manages dynamic memory"
    KERNEL_CORE ||--|| VIRTUAL_FS : "mounts root nodes"
    KERNEL_CORE ||--|| AI_ENGINE : "embeds inference runtime"
    KERNEL_CORE ||--|| SHELL : "executes interactive commands"

    IDT_TABLE ||--o{ CPU_EXCEPTIONS : "handles faults 0-31"
    IDT_TABLE ||--o{ PIC_HARDWARE_IRQS : "routes IRQs 0-15"

    PIC_HARDWARE_IRQS ||--|| PIT_TIMER : "IRQ0 (100Hz ticks)"
    PIC_HARDWARE_IRQS ||--|| PS2_KEYBOARD : "IRQ1 (ring buffer)"
    PIC_HARDWARE_IRQS ||--|| COM1_SERIAL : "IRQ4 (UART 16550)"
    PIC_HARDWARE_IRQS ||--|| CMOS_RTC : "IRQ8 (hardware clock)"

    HEAP_ALLOCATOR ||--o{ HEAP_BLOCK : "splits and coalesces"
    HEAP_BLOCK {
        size_t size
        bool is_free
        heap_block_ptr next
        heap_block_ptr prev
    }

    VIRTUAL_FS ||--o{ VFS_NODE : "stores in memory"
    VFS_NODE {
        string path
        string name
        uint8_ptr data
        size_t size
        size_t capacity
        bool is_readonly
    }

    AI_ENGINE ||--|| AI_MODEL : "executes forward pass"
    AI_MODEL ||--o{ TENSOR : "contains parameters"
    AI_MODEL {
        tensor W1_weights_32x64
        float b1_bias_64
        tensor W2_weights_64x8
        float b2_bias_8
        size_t param_count
        bool is_loaded
    }
    TENSOR {
        size_t rows
        size_t cols
        float_ptr data
    }
```

---

## 4. Local AI Execution & Intent Classification Pipeline

```mermaid
graph LR
    subgraph "Input Processing"
        USER_INPUT["User String Query<br/>(e.g., 'describe system hardware')"] --> LOWER["Lowercase Normalization"]
        LOWER --> VOCAB_MATCH["Vocabulary Scanner<br/>(32 semantic feature tokens)"]
        VOCAB_MATCH --> EMBEDDING["1x32 Feature Vector<br/>[0.0, 1.0, ..., 1.0]"]
    end

    subgraph "Dense Layer 1 (Feature Extraction)"
        EMBEDDING --> MATMUL1["Matrix Multiplication<br/>(1x32) * (32x64)"]
        BIAS1["Hidden Bias b1 (1x64)"] --> MATMUL1
        MATMUL1 --> GELU["Fast GELU Activation<br/>0.5x * (1 + tanh(sqrt(2/pi)*(x + 0.0447x^3)))"]
        GELU --> HIDDEN["1x64 Hidden Activations"]
    end

    subgraph "Dense Layer 2 & Output Head"
        HIDDEN --> MATMUL2["Matrix Multiplication<br/>(1x64) * (64x8)"]
        BIAS2["Output Bias b2 (1x8)"] --> MATMUL2
        MATMUL2 --> LOGITS["1x8 Intent Logits"]
        LOGITS --> SOFTMAX["Temperature Softmax<br/>P(intent_i) = exp(z_i) / sum(exp(z))"]
        SOFTMAX --> PROBS["Intent Probabilities & Confidence Score"]
    end

    subgraph "Synthesis & Response Generation"
        PROBS --> ARGMAX["Max Probability Intent Selector"]
        ARGMAX --> INTENT_SWITCH{"Intent Branch"}
        INTENT_SWITCH -->|GREETING| RESP_GREET["Synthesize Adam Introduction"]
        INTENT_SWITCH -->|SYSINFO| RESP_SYS["Query Kernel Uptime & Arch Info"]
        INTENT_SWITCH -->|HARDWARE| RESP_HW["Query VGA, PIT, KBD, RTC status"]
        INTENT_SWITCH -->|MEMORY| RESP_MEM["Query Heap & Bitmap Telemetry"]
        INTENT_SWITCH -->|AI_INFO| RESP_AI["Report MicroTensor Weight Count"]
        INTENT_SWITCH -->|FILESYSTEM| RESP_VFS["Query RAMFS Node Count & Paths"]
        INTENT_SWITCH -->|OPTIMIZATION| RESP_OPT["Report SIMD & Tensor Bench Advice"]
        INTENT_SWITCH -->|GENERAL| RESP_GEN["Synthesize General OS Knowledge"]
    end
```

---

## 5. Dynamic Heap Allocation Mechanics (`kmalloc` / `kfree`)

```mermaid
graph TD
    subgraph "Memory Map Layout"
        VGA_MEM["0x000B8000 - 0x000B8FA0: VGA Video Buffer (32KB)"]
        LOW_MEM["0x00000000 - 0x000FFFFF: Low Memory (BIOS, IVT, BDA)"]
        KERN_CODE["0x00100000 - _kernel_end: Kernel Multiboot Binary (~60KB)"]
        HEAP_MEM["_kernel_end (0x00122000) - (0x01122000): Dynamic Heap (16MB)"]
        FREE_RAM["0x01122000 - Upper Limit: Physical Extended RAM"]
    end

    subgraph "Heap Block Splitting & Coalescing"
        REQ["kmalloc(size) Request"] --> ALIGN["8-Byte Alignment Check"]
        ALIGN --> SEARCH["Search Free List (First-Fit Algorithm)"]
        SEARCH --> CHECK_FIT{"Block Size >= (size + sizeof(header))?"}
        CHECK_FIT -->|Yes| SPLIT{"Remaining Size >= sizeof(header) + 16?"}
        CHECK_FIT -->|No| NEXT["Advance to curr->next"]
        NEXT --> SEARCH
        SPLIT -->|Yes| DO_SPLIT["Split Block: Create new free block header at offset"]
        SPLIT -->|No| ALLOC["Mark current block is_free = false"]
        DO_SPLIT --> ALLOC
        ALLOC --> RET["Return pointer to (uint8_t*)block + sizeof(header)"]

        KFREE["kfree(ptr)"] --> GET_HDR["Retrieve block header at (ptr - sizeof(header))"]
        GET_HDR --> MARK_FREE["Set is_free = true"]
        MARK_FREE --> MERGE_NEXT{"Is block->next free?"}
        MERGE_NEXT -->|Yes| COALESCE_R["Merge with right neighbor"]
        MERGE_NEXT -->|No| MERGE_PREV{"Is block->prev free?"}
        COALESCE_R --> MERGE_PREV
        MERGE_PREV -->|Yes| COALESCE_L["Merge with left neighbor"]
        MERGE_PREV -->|No| STATS["Update mem_stats (used_heap, free_heap, free_count)"]
        COALESCE_L --> STATS
    end
```

---

## 6. Complete File-by-File Technical Specification

### 6.1 Assembly Source Files (`OS/arch/x86_64/`)

| File | Language | Purpose & Implementation Details |
|---|---|---|
| [`boot.asm`](file:///home/krishna/Projects/AdamOS/OS/arch/x86_64/boot.asm) | NASM x86 | Multiboot 1 compliant entry point. Declares magic `0x1BADB002`, flags `0x03`, checksum `0xE4524FFB`. Reserves 64KB kernel stack (`stack_top`). Disables interrupts via `cli`, clears EFLAGS with `push dword 0; popfd`. Configures Control Register 0 (`CR0.EM=0`, `CR0.MP=1`, `CR0.NE=1`) and Control Register 4 (`CR4.OSFXSR=1`, `CR4.OSXMMEXCPT=1`) to enable hardware FPU and SSE vector extensions for MicroTensor arithmetic. Initializes FPU with `fninit`, pushes multiboot arguments, and calls `kmain`. |
| [`gdt.asm`](file:///home/krishna/Projects/AdamOS/OS/arch/x86_64/gdt.asm) | NASM x86 | Global Descriptor Table assembly helper `gdt_flush`. Reads pointer to `gdt_ptr` from stack, executes `lgdt [eax]`, reloads data segments (`ds`, `es`, `fs`, `gs`, `ss`) with kernel data segment `0x10`, and executes a 32-bit far return (`push dword 0x08; push dword .flush_cs; retf`) to reload Code Segment selector `0x08`. |
| [`idt.asm`](file:///home/krishna/Projects/AdamOS/OS/arch/x86_64/idt.asm) | NASM x86 | Interrupt Descriptor Table helper `idt_load`. Reads pointer to `idt_ptr` at `[esp+4]` and executes `lidt [eax]` to register the 256 interrupt gates with the CPU. |
| [`isr.asm`](file:///home/krishna/Projects/AdamOS/OS/arch/x86_64/isr.asm) | NASM x86 | Defines assembly entry stubs for 32 CPU exceptions (`isr0` to `isr31`) and 16 hardware IRQs (`irq0` to `irq15`). Uses macros `ISR_NOERRCODE`, `ISR_ERRCODE`, and `IRQ`. Stubs push the interrupt number and error code, save all general-purpose registers via `pusha`, clear direction flag with `cld`, save data segment `ds`, switch to kernel segment `0x10`, pass stack frame pointer to C handlers (`isr_handler` / `irq_handler`), restore registers, cleanup stack with `add esp, 8`, and execute `iret`. |
| [`io.asm`](file:///home/krishna/Projects/AdamOS/OS/arch/x86_64/io.asm) | NASM x86 | Hardware port I/O primitives: `inb` (zero-extends EAX before reading 8-bit port), `outb` (writes 8-bit value to port DX), `inw` (reads 16-bit word), `outw` (writes 16-bit word), `inl` (reads 32-bit dword), `outl` (writes 32-bit dword), and `io_wait` (writes to unused port 0x80 for bus synchronization). |

---

### 6.2 Kernel Source Files (`OS/kernel/`)

| File | Component | Detailed Description |
|---|---|---|
| [`types.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/types.h) | Data Types | Defines fixed-width integer types (`uint8_t`, `int8_t`, `uint16_t`, `int16_t`, `uint32_t`, `int32_t`, `uint64_t`, `int64_t`, `size_t`, `uintptr_t`), boolean definitions (`bool`, `true`, `false`) compatible with both C11 and C23, `NULL` pointer, and the `registers_t` structure matching the CPU stack layout pushed during interrupt dispatch. |
| [`io.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/io.h) | Port I/O | C headers and prototypes for assembly port I/O functions implemented in `io.asm`. |
| [`string.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/string.h) / [`string.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/string.c) | Freestanding C Lib | Independent standard library implementation providing memory operations (`memset`, `memcpy`, `memmove`, `memcmp`), string operations (`strlen`, `strcmp`, `strncmp`, `strcpy`, `strncpy`, `strcat`, `strncat`, `strchr`, `strstr`), character classifiers (`isdigit`, `isalpha`, `isalnum`, `isspace`, `toupper`, `tolower`), conversions (`atoi`, `itoa`, `uitoa`, `ftoa`), and formatted string generation (`vsnprintf`, `snprintf`, `sprintf`) supporting left-alignment (`-`), padding (`0`), field widths, `%s`, `%d`, `%u`, `%x`, `%X`, `%p`, `%c`, `%f`, and `%%`. |
| [`terminal.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/terminal.h) / [`terminal.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/terminal.c) | Video Display | 80x25 VGA text mode driver operating directly on physical address `0xB8000`. Features full 16-color VGA palette support, automated 24-line screen scrolling, hardware blinking cursor management via CRT controller I/O ports `0x3D4` and `0x3D5`, backspace deletion, colored formatted printing (`kprintf`, `kprintf_color`), and simultaneous mirroring of all output to the serial console. |
| [`serial.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/serial.h) / [`serial.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/serial.c) | Serial Driver | UART 16550 serial port driver for COM1 (`0x3F8`). Configures DLAB divisor to 3 (38400 baud rate), 8 data bits, no parity, 1 stop bit (8N1), 14-byte FIFO threshold, and RTS/DSR lines. Implements bounded transmit wait loops to prevent CPU lockup, string transmitters, formatted printing (`serial_printf`), and non-blocking character reception (`serial_read_char`). |
| [`gdt.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/gdt.h) / [`gdt.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/gdt.c) | GDT Subsystem | Constructs a 5-descriptor Global Descriptor Table: 0 (Null descriptor), 1 (Kernel Code 0x08, base 0, limit 4GB, access 0x9A, gran 0xCF), 2 (Kernel Data 0x10, base 0, limit 4GB, access 0x92, gran 0xCF), 3 (User Code 0x18, access 0xFA), 4 (User Data 0x20, access 0xF2). Calls `gdt_flush` to reload hardware registers. |
| [`idt.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/idt.h) / [`idt.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/idt.c) | IDT Subsystem | Constructs the 256-entry Interrupt Descriptor Table. Configures interrupt gates with 32-bit segment selectors (`0x08`) and flags `0x8E` (Present, Ring 0, 32-bit interrupt gate). Populates gates for all 32 CPU exceptions and 16 hardware IRQs, then calls `idt_load`. |
| [`interrupts.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/interrupts.h) / [`interrupts.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/interrupts.c) | Interrupts & Drivers | Remaps the dual 8259 PICs (Master to 0x20-0x27, Slave to 0x28-0x2F) to avoid conflict with CPU exceptions. Implements PIC End-Of-Interrupt (`pic_send_eoi`). Configures the 8254 PIT (IRQ0) channel 0 at 100Hz for uptime and sleep tracking. Implements the PS/2 keyboard driver (IRQ1) with US QWERTY scan-code translation (normal & shift), CapsLock toggling, and a 256-character ring buffer. Includes CPU fault panic handler with full register dump (`EIP`, `EFLAGS`, `CS`, `EAX`, `EBX`, `ECX`, `EDX`, `ESP`, `EBP`, `ESI`, `EDI`). |
| [`rtc.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/rtc.h) / [`rtc.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/rtc.c) | CMOS RTC Driver | Interfaces with the Motorola MC146818 CMOS Real-Time Clock via I/O ports `0x70` (address) and `0x71` (data). Checks Status Register A (0x0A) for update-in-progress, reads seconds, minutes, hours, day, month, and year, converts BCD mode values to binary, adjusts 12/24-hour modes, and formats UTC timestamps. |
| [`memory.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/memory.h) / [`memory.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/memory.c) | Dynamic Heap | Memory manager providing 16MB kernel heap starting immediately above `_kernel_end`. Implements linked-list block headers (`size`, `is_free`, `next`, `prev`), 8-byte boundary alignment, first-fit allocation, block splitting when excess capacity exceeds header threshold, adjacent block coalescing during `kfree`, `kcalloc` zero-initialization, and `krealloc` memory expansion. Tracks telemetry (`used_heap_bytes`, `free_heap_bytes`, `alloc_count`, `free_count`). |
| [`vfs.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/vfs.h) / [`vfs.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/vfs.c) | RAMFS Filesystem | In-memory Virtual File System table managing up to 32 nodes. Pre-populated with `/etc/os-release`, `/etc/adam.conf`, `/data/knowledge.txt`, and `/models/adam_core.meta`. Provides full CRUD API (`vfs_create`, `vfs_read`, `vfs_write`, `vfs_delete`, `vfs_exists`, `vfs_get_node`, `vfs_get_by_index`). |
| [`ai.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/ai.h) / [`ai.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/ai.c) | MicroTensor Engine | Bare-metal tensor and neural network runtime. Features 2D tensor allocation, matrix multiplication ($C = A \times B$), vector bias addition, Taylor series fast exponential (`fast_exp`), fast hyperbolic tangent (`fast_tanh`), activation functions (ReLU, GELU approximation, Softmax), Xavier normal weight initialization, 32-word semantic token embedding, Multi-Layer Perceptron intent classifier (32 inputs $\rightarrow$ 64 hidden units with GELU $\rightarrow$ 8 output intent classes with Softmax), response generation, backpropagation training loop demo (`ai_train_demo`), and 15M+ operations MFLOPS performance benchmarker (`ai_run_benchmark`). |
| [`shell.h`](file:///home/krishna/Projects/AdamOS/OS/kernel/shell.h) / [`shell.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/shell.c) | Interactive CLI | Interactive command shell providing line reader (`kgetline`), command tokenizer, command routing, and automated fallback routing of unrecognized commands to the local AI assistant. Implements 17 built-in commands (`help`, `ai`, `chat`, `ai-bench`, `ai-models`, `ai-train`, `sysinfo`, `mem`, `date`, `clear`, `echo`, `color`, `reboot`, `panic`, `ls`, `cat`, `touch`, `write`, `rm`). |
| [`kernel.c`](file:///home/krishna/Projects/AdamOS/OS/kernel/kernel.c) | Kernel Bootstrap | System bootstrap entry point `kmain(uint32_t magic, uint32_t addr)`. Initializes subsystems in strictly ordered sequence (GDT $\rightarrow$ Serial $\rightarrow$ VGA Terminal $\rightarrow$ IDT $\rightarrow$ PIC/Timer/Keyboard $\rightarrow$ Memory Heap $\rightarrow$ RTC Clock $\rightarrow$ RAMFS $\rightarrow$ Adam-AI Engine). Displays system status diagnosis, ASCII boot banner, and launches interactive shell loop. |

---

### 6.3 Linker & Build Configuration

| File | Purpose & Configuration |
|---|---|
| [`linker.ld`](file:///home/krishna/Projects/AdamOS/OS/linker.ld) | GNU Linker script. Sets kernel load address to 1MB (`0x00100000`). Maps `.multiboot` section first (4KB aligned), followed by `.text` (code), `.rodata` (read-only constants & strings), `.data` (initialized global variables), and `.bss` (uninitialized variables & stack). Exports symbols `_kernel_start` and `_kernel_end` to demarcate heap memory boundary. |
| [`Makefile`](file:///home/krishna/Projects/AdamOS/OS/Makefile) | Compiles assembly sources with `nasm -f elf32`, compiles C sources with `gcc -m32 -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs -Wall -Wextra -O2 -Ikernel`, links with `ld -m elf_i386 -T linker.ld`, and provides execution targets (`make run`, `make run-curses`, `make run-headless`, `make clean`, `make iso`). |
