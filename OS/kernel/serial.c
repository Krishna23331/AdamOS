#include "serial.h"
#include "io.h"
#include "string.h"
#include <stdarg.h>

void serial_init(void) {
    outb(COM1_PORT + 1, 0x00);    // Disable all interrupts
    outb(COM1_PORT + 3, 0x80);    // Enable DLAB (set baud rate divisor)
    outb(COM1_PORT + 0, 0x03);    // Set divisor to 3 (lo byte) 38400 baud
    outb(COM1_PORT + 1, 0x00);    //                  (hi byte)
    outb(COM1_PORT + 3, 0x03);    // 8 bits, no parity, one stop bit
    outb(COM1_PORT + 2, 0xC7);    // Enable FIFO, clear them, with 14-byte threshold
    outb(COM1_PORT + 4, 0x0B);    // IRQs enabled, RTS/DSR set
}

static int serial_is_transmit_empty(void) {
    return inb(COM1_PORT + 5) & 0x20;
}

void serial_write_char(char c) {
    int timeout = 100000;
    while ((serial_is_transmit_empty() == 0) && (timeout > 0)) {
        timeout--;
    }
    outb(COM1_PORT, c);
}

void serial_write_str(const char *str) {
    if (!str) return;
    while (*str) {
        if (*str == '\n') {
            serial_write_char('\r');
        }
        serial_write_char(*str);
        str++;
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

bool serial_has_data(void) {
    return (inb(COM1_PORT + 5) & 1) != 0;
}

char serial_read_char(void) {
    if (!serial_has_data()) return 0;
    return (char)inb(COM1_PORT);
}
