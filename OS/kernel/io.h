#ifndef IO_H
#define IO_H

#include "types.h"

/* Port I/O functions implemented in arch/x86_64/io.asm */
extern uint8_t  inb(uint16_t port);
extern void     outb(uint16_t port, uint8_t val);
extern uint16_t inw(uint16_t port);
extern void     outw(uint16_t port, uint16_t val);
extern uint32_t inl(uint16_t port);
extern void     outl(uint16_t port, uint32_t val);
extern void     io_wait(void);

#endif /* IO_H */
