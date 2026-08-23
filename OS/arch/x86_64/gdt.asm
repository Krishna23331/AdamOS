; ==============================================================================
; AdamOS - GDT Flush Routine
; ==============================================================================

global gdt_flush

section .text
gdt_flush:
    mov eax, [esp + 4]      ; Get pointer to gdt_ptr passed from C
    lgdt [eax]              ; Load new GDT pointer

    mov ax, 0x10            ; 0x10 is kernel data segment offset in GDT
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; 32-bit far return to reload CS with kernel code segment 0x08
    push dword 0x08
    push dword .flush_cs
    retf

.flush_cs:
    ret
