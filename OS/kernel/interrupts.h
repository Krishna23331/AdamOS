#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include "types.h"

typedef void (*isr_t)(registers_t *);

void interrupts_init(void);
void register_interrupt_handler(uint8_t n, isr_t handler);

// PIC operations
void pic_remap(void);
void pic_send_eoi(uint8_t irq);

// Timer functions (IRQ 0)
void     timer_init(uint32_t frequency);
uint32_t timer_get_ticks(void);
uint32_t timer_get_uptime_sec(void);
void     timer_sleep(uint32_t ticks);

// Keyboard functions (IRQ 1)
void keyboard_init(void);
bool keyboard_has_char(void);
char kgetchar(void);
int  kgetline(char *buffer, size_t max_len);

// Exception handler
void isr_handler(registers_t *regs);
void irq_handler(registers_t *regs);

#endif /* INTERRUPTS_H */
