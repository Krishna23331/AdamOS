; ==============================================================================
; AdamOS - Interrupt Service Routine Stubs
; ==============================================================================

extern isr_handler
extern irq_handler

%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    push dword 0            ; Push dummy error code
    push dword %1           ; Push interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
global isr%1
isr%1:
    ; CPU automatically pushed error code
    push dword %1           ; Push interrupt number
    jmp isr_common_stub
%endmacro

%macro IRQ 2
global irq%1
irq%1:
    push dword 0            ; Push dummy error code
    push dword %2           ; Push interrupt number (32 + irq)
    jmp irq_common_stub
%endmacro

; ------------------------------------------------------------------------------
; CPU Exception ISRs (0 - 31)
; ------------------------------------------------------------------------------
ISR_NOERRCODE 0   ; 0: Divide By Zero
ISR_NOERRCODE 1   ; 1: Debug
ISR_NOERRCODE 2   ; 2: Non Maskable Interrupt
ISR_NOERRCODE 3   ; 3: Breakpoint
ISR_NOERRCODE 4   ; 4: Overflow
ISR_NOERRCODE 5   ; 5: Bound Range Exceeded
ISR_NOERRCODE 6   ; 6: Invalid Opcode
ISR_NOERRCODE 7   ; 7: Device Not Available
ISR_ERRCODE   8   ; 8: Double Fault (has error code)
ISR_NOERRCODE 9   ; 9: Coprocessor Segment Overrun
ISR_ERRCODE   10  ; 10: Invalid TSS (has error code)
ISR_ERRCODE   11  ; 11: Segment Not Present (has error code)
ISR_ERRCODE   12  ; 12: Stack Segment Fault (has error code)
ISR_ERRCODE   13  ; 13: General Protection Fault (has error code)
ISR_ERRCODE   14  ; 14: Page Fault (has error code)
ISR_NOERRCODE 15  ; 15: Reserved
ISR_NOERRCODE 16  ; 16: x87 Floating Point Exception
ISR_ERRCODE   17  ; 17: Alignment Check (has error code)
ISR_NOERRCODE 18  ; 18: Machine Check
ISR_NOERRCODE 19  ; 19: SIMD Floating Point Exception
ISR_NOERRCODE 20  ; 20: Virtualization Exception
ISR_ERRCODE   21  ; 21: Control Protection Exception
ISR_NOERRCODE 22  ; 22: Reserved
ISR_NOERRCODE 23  ; 23: Reserved
ISR_NOERRCODE 24  ; 24: Reserved
ISR_NOERRCODE 25  ; 25: Reserved
ISR_NOERRCODE 26  ; 26: Reserved
ISR_NOERRCODE 27  ; 27: Reserved
ISR_NOERRCODE 28  ; 28: Hypervisor Injection Exception
ISR_ERRCODE   29  ; 29: VMM Communication Exception
ISR_ERRCODE   30  ; 30: Security Exception
ISR_NOERRCODE 31  ; 31: Reserved

; ------------------------------------------------------------------------------
; Hardware IRQs (0 - 15 mapped to 32 - 47)
; ------------------------------------------------------------------------------
IRQ 0,  32        ; Programmable Interval Timer (PIT)
IRQ 1,  33        ; Keyboard
IRQ 2,  34        ; Cascade (8259A-2)
IRQ 3,  35        ; COM2 (if enabled)
IRQ 4,  36        ; COM1 (Serial Port)
IRQ 5,  37        ; LPT2
IRQ 6,  38        ; Floppy Disk
IRQ 7,  39        ; LPT1 / Spurious
IRQ 8,  40        ; CMOS Real Time Clock
IRQ 9,  41        ; Free / Open Interrupt
IRQ 10, 42        ; Free / Open Interrupt
IRQ 11, 43        ; Free / Open Interrupt
IRQ 12, 44        ; PS2 Mouse
IRQ 13, 45        ; FPU / Coprocessor
IRQ 14, 46        ; Primary ATA Hard Disk
IRQ 15, 47        ; Secondary ATA Hard Disk

; ------------------------------------------------------------------------------
; Common Exception Dispatcher
; ------------------------------------------------------------------------------
isr_common_stub:
    pusha                   ; Pushes edi, esi, ebp, esp, ebx, edx, ecx, eax
    cld                     ; Clear direction flag for C calling convention

    mov ax, ds              ; Save the data segment descriptor
    push eax

    mov ax, 0x10            ; Load kernel data segment descriptor
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp                ; Pass pointer to registers_t struct to C handler
    call isr_handler
    add esp, 4              ; Clean up passed pointer

    pop eax                 ; Restore original data segment descriptor
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                    ; Pops edi, esi, ebp, esp, ebx, edx, ecx, eax
    add esp, 8              ; Cleans up the pushed error code and interrupt number
    iret                    ; Return from interrupt

; ------------------------------------------------------------------------------
; Common IRQ Dispatcher
; ------------------------------------------------------------------------------
irq_common_stub:
    pusha
    cld                     ; Clear direction flag for C calling convention

    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call irq_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    iret
