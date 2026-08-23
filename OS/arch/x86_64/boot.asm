; ==============================================================================
; AdamOS - Multiboot Kernel Bootstrap
; ==============================================================================

MBALIGN     equ 1 << 0                   ; Align loaded modules on page boundaries
MEMINFO     equ 1 << 1                   ; Provide memory map
MBFLAGS     equ MBALIGN | MEMINFO        ; Multiboot flags
MAGIC       equ 0x1BADB002               ; Multiboot 1 Magic number
CHECKSUM    equ -(MAGIC + MBFLAGS)       ; Checksum to verify multiboot header

section .multiboot
align 4
    dd MAGIC
    dd MBFLAGS
    dd CHECKSUM

section .bss
align 16
stack_bottom:
    resb 65536                           ; 64 KiB kernel stack
stack_top:

section .text
global _start
extern kmain

_start:
    ; Explicitly disable interrupts during initial boot
    cli

    ; Set up kernel stack pointer
    mov esp, stack_top

    ; Reset EFLAGS
    push dword 0
    popfd

    ; --------------------------------------------------------------------------
    ; Enable x87 FPU and SSE instructions (for Adam-AI Float/Tensor Engine)
    ; --------------------------------------------------------------------------
    ; 1. Configure CR0: Clear EM (bit 2), Set MP (bit 1) and NE (bit 5)
    mov eax, cr0
    and eax, 0xFFFFFFFB         ; Clear EM
    or eax, 0x00000022          ; Set MP and NE
    mov cr0, eax

    ; 2. Configure CR4: Set OSFXSR (bit 9) and OSXMMEXCPT (bit 10)
    mov eax, cr4
    or eax, 0x00000600          ; Set OSFXSR and OSXMMEXCPT
    mov cr4, eax

    ; 3. Initialize FPU state
    fninit

    ; Push parameters for kmain(uint32_t magic, uint32_t addr)
    push ebx
    push eax

    ; Call kernel main function
    call kmain

    ; If kmain returns, disable interrupts and halt CPU indefinitely
    cli
.hang:
    hlt
    jmp .hang
