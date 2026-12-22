/* NS16550A driver: same serial.h API as the x86 port. */
#include "serial.h"
#include "string.h"
#include "platform.h"

#define REG(n) MMIO8(UART_BASE + (n))

void serial_init(void) {
    REG(1) = 0x00;              /* interrupts off */
    REG(3) = 0x80;              /* divisor latch */
    REG(0) = 0x03;
    REG(1) = 0x00;
    REG(3) = 0x03;              /* 8N1 */
    REG(2) = 0x07;              /* FIFO on, clear, 1-byte trigger */
}

void serial_write_char(char c) {
    int timeout = 100000;
    while (!(REG(5) & 0x20) && timeout > 0) timeout--;
    REG(0) = (unsigned char)c;
}

void serial_write_str(const char *str) {
    if (!str) return;
    while (*str) {
        if (*str == '\n') serial_write_char('\r');
        serial_write_char(*str++);
    }
}

void serial_printf(const char *fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    serial_write_str(buf);
}

bool serial_has_data(void) { return (REG(5) & 1) != 0; }

char serial_read_char(void) {
    return serial_has_data() ? (char)REG(0) : 0;
}
