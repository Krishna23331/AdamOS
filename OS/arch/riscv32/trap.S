/* Saves x1..x31 into a 128-byte frame, then calls trap_handler(frame). */
    .section .text
    .align 2
    .globl trap_entry
trap_entry:
    addi sp, sp, -128
    .irp r,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    sw x\r, (4*\r)(sp)
    .endr
    addi t0, sp, 128
    sw t0, 8(sp)                /* original sp, for the panic dump */
    mv a0, sp
    call trap_handler
    .irp r,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lw x\r, (4*\r)(sp)
    .endr
    addi sp, sp, 128
    mret
