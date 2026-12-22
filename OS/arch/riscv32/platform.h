/* Board addresses. Shared by QEMU "virt" and the Vajra SoC (-DVAJRA). */
#ifndef PLATFORM_H
#define PLATFORM_H

#define UART_BASE        0x10000000u   /* NS16550A, byte registers */
#define UART_IRQ         10
#define CLINT_BASE       0x02000000u
#define PLIC_BASE        0x0C000000u
#define RTC_BASE         0x00101000u   /* Goldfish RTC */
#define TEST_BASE        0x00100000u   /* reset / poweroff device */
#ifdef VAJRA
#ifndef CPU_HZ
#define CPU_HZ           50000000u
#endif
#define TIMEBASE_HZ      CPU_HZ                  /* mtime counts clocks */
#define RAM_SIZE_BYTES   (256u * 1024)
#else
#define TIMEBASE_HZ      10000000u
#define RAM_SIZE_BYTES   (128u * 1024 * 1024)    /* matches -m 128M */
#endif

#define MMIO8(a)  (*(volatile unsigned char *)(a))
#define MMIO32(a) (*(volatile unsigned int *)(a))

#endif
