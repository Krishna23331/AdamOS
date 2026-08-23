; ==============================================================================
; AdamOS - IDT Load Routine
; ==============================================================================

global idt_load

section .text
idt_load:
    mov eax, [esp + 4]      ; Get pointer to idt_ptr passed from C
    lidt [eax]              ; Load IDT pointer
    ret
