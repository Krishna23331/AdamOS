#include "terminal.h"
#include "io.h"
#include "serial.h"
#include "string.h"

#define VGA_BUFFER ((volatile uint16_t *)0xB8000)

static size_t terminal_row = 0;
static size_t terminal_column = 0;
static uint8_t terminal_color = 0x03; // Light Cyan on Black

void terminal_init(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    terminal_clear();
}

void terminal_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            VGA_BUFFER[index] = vga_entry(' ', terminal_color);
        }
    }
    terminal_row = 0;
    terminal_column = 0;
    terminal_update_cursor();
}

void terminal_set_color(vga_color_t fg, vga_color_t bg) {
    terminal_color = vga_entry_color(fg, bg);
}

uint8_t terminal_get_color(void) {
    return terminal_color;
}

void terminal_update_cursor(void) {
    uint16_t pos = terminal_row * VGA_WIDTH + terminal_column;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

void terminal_get_cursor(size_t *row, size_t *col) {
    if (row) *row = terminal_row;
    if (col) *col = terminal_column;
}

void terminal_set_cursor(size_t row, size_t col) {
    if (row < VGA_HEIGHT) terminal_row = row;
    if (col < VGA_WIDTH) terminal_column = col;
    terminal_update_cursor();
}

void terminal_scroll(void) {
    for (size_t y = 0; y < VGA_HEIGHT - 1; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            VGA_BUFFER[y * VGA_WIDTH + x] = VGA_BUFFER[(y + 1) * VGA_WIDTH + x];
        }
    }
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        VGA_BUFFER[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', terminal_color);
    }
    terminal_row = VGA_HEIGHT - 1;
    terminal_column = 0;
}

void terminal_backspace(void) {
    if (terminal_column > 0) {
        terminal_column--;
        const size_t index = terminal_row * VGA_WIDTH + terminal_column;
        VGA_BUFFER[index] = vga_entry(' ', terminal_color);
        terminal_update_cursor();
        serial_write_char('\b');
        serial_write_char(' ');
        serial_write_char('\b');
    }
}

static void terminal_put_entry_at(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * VGA_WIDTH + x;
    VGA_BUFFER[index] = vga_entry(c, color);
}

void terminal_put_char(char c) {
    serial_write_char(c);

    if (c == '\n') {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_scroll();
        }
    } else if (c == '\r') {
        terminal_column = 0;
    } else if (c == '\t') {
        size_t tab_len = 4 - (terminal_column % 4);
        for (size_t i = 0; i < tab_len; i++) {
            terminal_put_char(' ');
        }
    } else if (c == '\b') {
        terminal_backspace();
    } else {
        terminal_put_entry_at(c, terminal_color, terminal_column, terminal_row);
        if (++terminal_column == VGA_WIDTH) {
            terminal_column = 0;
            if (++terminal_row == VGA_HEIGHT) {
                terminal_scroll();
            }
        }
    }
    terminal_update_cursor();
}

void terminal_write_str(const char *data) {
    if (!data) return;
    for (size_t i = 0; data[i] != '\0'; i++) {
        terminal_put_char(data[i]);
    }
}

void terminal_write_color(const char *data, vga_color_t fg, vga_color_t bg) {
    uint8_t old_color = terminal_color;
    terminal_set_color(fg, bg);
    terminal_write_str(data);
    terminal_color = old_color;
}

void kprintf(const char *fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    terminal_write_str(buf);
}

void kprintf_color(vga_color_t fg, vga_color_t bg, const char *fmt, ...) {
    uint8_t old_color = terminal_color;
    terminal_set_color(fg, bg);
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    terminal_write_str(buf);
    terminal_color = old_color;
}
