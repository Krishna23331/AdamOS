/* Traps, CLINT timer, PLIC and console input (replaces IDT, PIC, PIT, PS/2). */
#include "interrupts.h"
#include "terminal.h"
#include "serial.h"
#include "platform.h"

#define TIMER_HZ     100
#define RX_SIZE      256
#define MTIMECMP_LO  MMIO32(CLINT_BASE + 0x4000)
#define MTIMECMP_HI  MMIO32(CLINT_BASE + 0x4004)
#define MTIME_LO     MMIO32(CLINT_BASE + 0xBFF8)
#define MTIME_HI     MMIO32(CLINT_BASE + 0xBFFC)

static volatile uint32_t ticks;
static uint64_t next_deadline;
static volatile char rx[RX_SIZE];
static volatile uint32_t rx_head, rx_tail;

static uint64_t mtime_read(void) {
    uint32_t hi, lo;
    do { hi = MTIME_HI; lo = MTIME_LO; } while (hi != MTIME_HI);
    return ((uint64_t)hi << 32) | lo;
}

static void mtimecmp_write(uint64_t v) {
    MTIMECMP_HI = 0xFFFFFFFFu;          /* no spurious IRQ mid-update */
    MTIMECMP_LO = (uint32_t)v;
    MTIMECMP_HI = (uint32_t)(v >> 32);
}

void timer_init(uint32_t frequency) {
    next_deadline = mtime_read() + TIMEBASE_HZ / frequency;
    mtimecmp_write(next_deadline);
}

uint32_t timer_get_ticks(void)      { return ticks; }
uint32_t timer_get_uptime_sec(void) { return ticks / TIMER_HZ; }

void timer_sleep(uint32_t n) {
    uint32_t start = ticks;
    while (ticks - start < n) asm volatile("wfi");
}

static void uart_isr(void) {
    while (serial_has_data()) {
        char c = serial_read_char();
        uint32_t next = (rx_head + 1) % RX_SIZE;
        if (next != rx_tail) { rx[rx_head] = c; rx_head = next; }
    }
}

void keyboard_init(void) {
    MMIO32(PLIC_BASE + 4 * UART_IRQ) = 1;                 /* priority */
    MMIO32(PLIC_BASE + 0x2000) = 1u << UART_IRQ;          /* hart0 M enable */
    MMIO32(PLIC_BASE + 0x200000) = 0;                     /* threshold */
    MMIO8(UART_BASE + 1) = 0x01;                          /* RX interrupt */
}

bool keyboard_has_char(void) { return rx_head != rx_tail; }

char kgetchar(void) {
    for (;;) {
        asm volatile("csrci mstatus, 8");
        if (rx_head != rx_tail) break;
        asm volatile("wfi");             /* wakes on a pending IRQ */
        asm volatile("csrsi mstatus, 8");
    }
    char c = rx[rx_tail];
    rx_tail = (rx_tail + 1) % RX_SIZE;
    asm volatile("csrsi mstatus, 8");
    return c == '\r' ? '\n' : c;
}

int kgetline(char *buffer, size_t max_len) {
    if (!buffer || max_len == 0) return 0;
    size_t count = 0;
    for (;;) {
        char c = kgetchar();
        if (c == '\n') {
            terminal_put_char('\n');
            buffer[count] = '\0';
            return (int)count;
        } else if (c == '\b' || c == 127) {
            if (count > 0) { count--; terminal_backspace(); }
        } else if (c >= 32 && c <= 126 && count + 1 < max_len) {
            buffer[count++] = c;
            terminal_put_char(c);
        }
    }
}

static void panic_trap(const uint32_t *x, uint32_t cause) {
    uint32_t epc, tval;
    asm volatile("csrr %0, mepc" : "=r"(epc));
    asm volatile("csrr %0, mtval" : "=r"(tval));
    kprintf_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK,
                  "\n=== [AdamOS KERNEL PANIC: CPU EXCEPTION] ===\n");
    kprintf("mcause: %u  mepc: 0x%x  mtval: 0x%x\n", cause, epc, tval);
    kprintf("ra: 0x%x  sp: 0x%x  gp: 0x%x\n", x[1], x[2], x[3]);
    kprintf("a0: 0x%x  a1: 0x%x  a2: 0x%x  a3: 0x%x\n", x[10], x[11], x[12], x[13]);
    kprintf("System halted.\n");
    for (;;) asm volatile("wfi");
}

void trap_handler(uint32_t *frame) {
    uint32_t cause;
    asm volatile("csrr %0, mcause" : "=r"(cause));

    if (cause == 0x80000007u) {                 /* machine timer */
        ticks++;
        next_deadline += TIMEBASE_HZ / TIMER_HZ;
        mtimecmp_write(next_deadline);
    } else if (cause == 0x8000000Bu) {          /* machine external */
        uint32_t id = MMIO32(PLIC_BASE + 0x200004);
        if (id == UART_IRQ) uart_isr();
        if (id) MMIO32(PLIC_BASE + 0x200004) = id;
    } else {
        panic_trap(frame, cause);
    }
}

void interrupts_init(void) {
    timer_init(TIMER_HZ);
    keyboard_init();
    asm volatile("csrs mie, %0" : : "r"((1u << 7) | (1u << 11)));
    asm volatile("csrsi mstatus, 8");
}
