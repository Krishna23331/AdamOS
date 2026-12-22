/* terminal.h on a serial console: VGA colours become ANSI escapes. */
#include "terminal.h"
#include "serial.h"
#include "string.h"

static uint8_t terminal_color = 0x0B;

static void ansi_color(uint8_t c) {
    /* VGA order (blue=1, red=4) to ANSI order (red=1, blue=4) */
    static const uint8_t map[8] = {0, 4, 2, 6, 1, 5, 3, 7};
    uint8_t fg = c & 0x0F;
    char buf[16];
    snprintf(buf, sizeof(buf), "\033[%dm", (fg < 8 ? 30 : 90) + map[fg & 7]);
    serial_write_str(buf);
}

void terminal_clear(void) { serial_write_str("\033[2J\033[H"); }

void terminal_set_color(vga_color_t fg, vga_color_t bg) {
    terminal_color = vga_entry_color(fg, bg);
    ansi_color(terminal_color);
}

uint8_t terminal_get_color(void) { return terminal_color; }

void terminal_init(void) {
    terminal_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    terminal_clear();
}

void terminal_backspace(void) { serial_write_str("\b \b"); }

void terminal_put_char(char c) {
    if (c == '\n') serial_write_char('\r');
    serial_write_char(c);
}

void terminal_write_str(const char *data) {
    if (!data) return;
    while (*data) terminal_put_char(*data++);
}

void terminal_write_color(const char *data, vga_color_t fg, vga_color_t bg) {
    uint8_t old = terminal_color;
    terminal_set_color(fg, bg);
    terminal_write_str(data);
    terminal_set_color((vga_color_t)(old & 0x0F), (vga_color_t)(old >> 4));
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
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    terminal_write_color(buf, fg, bg);
}
