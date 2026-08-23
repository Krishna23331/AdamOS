#ifndef TERMINAL_H
#define TERMINAL_H

#include "types.h"
#include <stdarg.h>

/* Hardware text mode color constants */
typedef enum {
    VGA_COLOR_BLACK         = 0,
    VGA_COLOR_BLUE          = 1,
    VGA_COLOR_GREEN         = 2,
    VGA_COLOR_CYAN          = 3,
    VGA_COLOR_RED           = 4,
    VGA_COLOR_MAGENTA       = 5,
    VGA_COLOR_BROWN         = 6,
    VGA_COLOR_LIGHT_GREY    = 7,
    VGA_COLOR_DARK_GREY     = 8,
    VGA_COLOR_LIGHT_BLUE    = 9,
    VGA_COLOR_LIGHT_GREEN   = 10,
    VGA_COLOR_LIGHT_CYAN    = 11,
    VGA_COLOR_LIGHT_RED     = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_LIGHT_BROWN   = 14,
    VGA_COLOR_WHITE         = 15,
} vga_color_t;

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

static inline uint8_t vga_entry_color(vga_color_t fg, vga_color_t bg) {
    return fg | (bg << 4);
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t)uc | ((uint16_t)color << 8);
}

void terminal_init(void);
void terminal_clear(void);
void terminal_set_color(vga_color_t fg, vga_color_t bg);
uint8_t terminal_get_color(void);
void terminal_put_char(char c);
void terminal_write_str(const char *data);
void terminal_write_color(const char *data, vga_color_t fg, vga_color_t bg);
void terminal_backspace(void);
void terminal_update_cursor(void);
void terminal_get_cursor(size_t *row, size_t *col);
void terminal_set_cursor(size_t row, size_t col);

void kprintf(const char *fmt, ...);
void kprintf_color(vga_color_t fg, vga_color_t bg, const char *fmt, ...);

#endif /* TERMINAL_H */
