#include "interrupts.h"
#include "io.h"
#include "terminal.h"
#include "serial.h"
#include "string.h"

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define ICW1_INIT    0x10
#define ICW1_ICW4    0x01
#define ICW4_8086    0x01
#define PIC_EOI      0x20

#define KB_BUFFER_SIZE 256

static isr_t interrupt_handlers[256];

// Timer state
static volatile uint32_t timer_ticks = 0;
static uint32_t timer_frequency = 100;

// Keyboard state
static char kb_buffer[KB_BUFFER_SIZE];
static volatile size_t kb_head = 0;
static volatile size_t kb_tail = 0;
static bool shift_pressed = false;
static bool caps_lock = false;

// US QWERTY Scan-code mapping tables
static const char kbd_us_base[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, /* Ctrl */
   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, /* Left Shift */
   '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
    0, /* Right Shift */
   '*',
    0, /* Alt */
   ' ', /* Space */
    0, /* Caps lock */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, /* F1 - F10 */
    0, /* Num lock */
    0, /* Scroll lock */
    0, /* Home */
    0, /* Up Arrow */
    0, /* Page Up */
   '-',
    0, /* Left Arrow */
    0,
    0, /* Right Arrow */
   '+',
    0, /* End */
    0, /* Down Arrow */
    0, /* Page Down */
    0, /* Insert */
    0, /* Delete */
    0, 0, 0,
    0, 0, /* F11, F12 */
    0
};

static const char kbd_us_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
  '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, /* Ctrl */
   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '\"', '~',
    0, /* Left Shift */
   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?',
    0, /* Right Shift */
   '*',
    0, /* Alt */
   ' ', /* Space */
    0, /* Caps lock */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, /* F1 - F10 */
    0, /* Num lock */
    0, /* Scroll lock */
    0, /* Home */
    0, /* Up Arrow */
    0, /* Page Up */
   '-',
    0, /* Left Arrow */
    0,
    0, /* Right Arrow */
   '+',
    0, /* End */
    0, /* Down Arrow */
    0, /* Page Down */
    0, /* Insert */
    0, /* Delete */
    0, 0, 0,
    0, 0, /* F11, F12 */
    0
};

static const char *exception_messages[] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Hypervisor Injection",
    "VMM Communication", "Security Exception", "Reserved"
};

void pic_remap(void) {
    uint8_t a1 = inb(PIC1_DATA);
    io_wait();
    uint8_t a2 = inb(PIC2_DATA);
    io_wait();

    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();

    outb(PIC1_DATA, 0x20); // Master -> 32
    io_wait();
    outb(PIC2_DATA, 0x28); // Slave  -> 40
    io_wait();

    outb(PIC1_DATA, 0x04);
    io_wait();
    outb(PIC2_DATA, 0x02);
    io_wait();

    outb(PIC1_DATA, ICW4_8086);
    io_wait();
    outb(PIC2_DATA, ICW4_8086);
    io_wait();

    outb(PIC1_DATA, a1);
    outb(PIC2_DATA, a2);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, PIC_EOI);
    }
    outb(PIC1_COMMAND, PIC_EOI);
}

void register_interrupt_handler(uint8_t n, isr_t handler) {
    interrupt_handlers[n] = handler;
}

static void timer_callback(registers_t *regs) {
    (void)regs;
    timer_ticks++;
}

void timer_init(uint32_t frequency) {
    timer_frequency = frequency;
    register_interrupt_handler(32, timer_callback); // IRQ0 = 32

    uint32_t divisor = 1193182 / frequency;
    outb(0x43, 0x36);

    uint8_t l = (uint8_t)(divisor & 0xFF);
    uint8_t h = (uint8_t)((divisor >> 8) & 0xFF);
    outb(0x40, l);
    outb(0x40, h);

    serial_printf("[PIT] Initialized timer at %d Hz.\n", frequency);
}

uint32_t timer_get_ticks(void) {
    return timer_ticks;
}

uint32_t timer_get_uptime_sec(void) {
    return timer_ticks / timer_frequency;
}

void timer_sleep(uint32_t ticks) {
    uint32_t start = timer_ticks;
    while ((timer_ticks - start) < ticks) {
        for (volatile int i = 0; i < 500; i++) {
            asm volatile("pause");
        }
    }
}

static void kb_push(char c) {
    size_t next = (kb_head + 1) % KB_BUFFER_SIZE;
    if (next != kb_tail) {
        kb_buffer[kb_head] = c;
        kb_head = next;
    }
}

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    uint8_t scancode = inb(0x60);

    if (scancode & 0x80) {
        scancode &= 0x7F;
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = false;
        }
    } else {
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = true;
        } else if (scancode == 0x3A) {
            caps_lock = !caps_lock;
        } else if (scancode < 128) {
            char c;
            if (shift_pressed) {
                c = kbd_us_shift[scancode];
            } else {
                c = kbd_us_base[scancode];
            }

            if (caps_lock && c >= 'a' && c <= 'z') {
                c = toupper(c);
            } else if (caps_lock && shift_pressed && c >= 'A' && c <= 'Z') {
                c = tolower(c);
            }

            if (c != 0) {
                kb_push(c);
            }
        }
    }
}

void keyboard_init(void) {
    register_interrupt_handler(33, keyboard_callback); // IRQ1 = 33
    outb(PIC1_DATA, inb(PIC1_DATA) & ~0x13);
    serial_printf("[PS2] Keyboard driver registered on IRQ1.\n");
}

bool keyboard_has_char(void) {
    return (kb_head != kb_tail) || serial_has_data();
}

char kgetchar(void) {
    while (1) {
        if (kb_head != kb_tail) {
            char c = kb_buffer[kb_tail];
            kb_tail = (kb_tail + 1) % KB_BUFFER_SIZE;
            return c;
        }
        if (serial_has_data()) {
            char c = serial_read_char();
            if (c != 0) {
                if (c == '\r') c = '\n';
                return c;
            }
        }
        for (volatile int i = 0; i < 500; i++) {
            asm volatile("pause");
        }
    }
}

int kgetline(char *buffer, size_t max_len) {
    if (!buffer || max_len == 0) return 0;
    size_t count = 0;

    while (1) {
        char c = kgetchar();

        if (c == '\n' || c == '\r') {
            terminal_put_char('\n');
            buffer[count] = '\0';
            return (int)count;
        } else if (c == '\b' || c == 127) {
            if (count > 0) {
                count--;
                terminal_backspace();
            }
        } else if (c >= 32 && c <= 126) {
            if (count + 1 < max_len) {
                buffer[count++] = c;
                terminal_put_char(c);
            }
        }
    }
}

void isr_handler(registers_t *regs) {
    if (regs->int_no < 256 && interrupt_handlers[regs->int_no] != 0) {
        isr_t handler = interrupt_handlers[regs->int_no];
        handler(regs);
    } else {
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "\n\n=== [AdamOS KERNEL PANIC: CPU EXCEPTION] ===\n");
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "Exception [%d]: %s (Error Code: 0x%x)\n",
            regs->int_no,
            (regs->int_no < 32) ? exception_messages[regs->int_no] : "Unknown Exception",
            regs->err_code);
        kprintf("EIP: 0x%x  CS: 0x%x  EFLAGS: 0x%x\n", regs->eip, regs->cs, regs->eflags);
        kprintf("EAX: 0x%x  EBX: 0x%x  ECX: 0x%x  EDX: 0x%x\n", regs->eax, regs->ebx, regs->ecx, regs->edx);
        kprintf("ESP: 0x%x  EBP: 0x%x  ESI: 0x%x  EDI: 0x%x\n", regs->esp, regs->ebp, regs->esi, regs->edi);
        kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK, "System halted.\n");

        serial_printf("\n[KERNEL PANIC] Exception %d (%s) at EIP 0x%x. System halted.\n",
            regs->int_no, (regs->int_no < 32) ? exception_messages[regs->int_no] : "Unknown", regs->eip);

        asm volatile("cli");
        while (1) {
            asm volatile("hlt");
        }
    }
}

void irq_handler(registers_t *regs) {
    pic_send_eoi(regs->int_no - 32);

    if (regs->int_no < 256 && interrupt_handlers[regs->int_no] != 0) {
        isr_t handler = interrupt_handlers[regs->int_no];
        handler(regs);
    }
}

void interrupts_init(void) {
    memset(interrupt_handlers, 0, sizeof(isr_t) * 256);
    pic_remap();
    timer_init(100);    // 100 Hz timer tick
    keyboard_init();
    asm volatile("sti"); // Enable interrupts
    serial_printf("[INTERRUPTS] Hardware interrupts enabled (STI).\n");
}
