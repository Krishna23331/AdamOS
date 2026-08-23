#ifndef IDT_H
#define IDT_H

#include "types.h"

struct idt_entry_struct {
    uint16_t base_lo;       // Lower 16 bits of address to jump to
    uint16_t sel;           // Kernel segment selector (0x08)
    uint8_t  always0;       // Must always be zero
    uint8_t  flags;         // Flags (Present, Ring, Type)
    uint16_t base_hi;       // Upper 16 bits of address to jump to
} __attribute__((packed));
typedef struct idt_entry_struct idt_entry_t;

struct idt_ptr_struct {
    uint16_t limit;
    uint32_t base;          // Address of the first idt_entry_t
} __attribute__((packed));
typedef struct idt_ptr_struct idt_ptr_t;

void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);

#endif /* IDT_H */
