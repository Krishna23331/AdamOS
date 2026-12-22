    .section .text.init, "ax"
    .globl _start
_start:
    csrw mie, zero
    csrci mstatus, 8            /* MIE off */
    csrr t0, mhartid
    bnez t0, park               /* single hart only */

    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, stack_top

    la t0, trap_entry
    csrw mtvec, t0              /* direct mode */

    la t0, _sbss
    la t1, _ebss
1:  bgeu t0, t1, 2f
    sw zero, 0(t0)
    addi t0, t0, 4
    j 1b
2:  call kmain
park:
    wfi
    j park

    .section .bss.stack, "aw", @nobits
    .align 4
    .space 65536
stack_top:
