; ==============================================================================
; AdamOS - Hardware Port I/O Assembly Functions
; ==============================================================================

global inb
global outb
global inw
global outw
global inl
global outl
global io_wait

section .text

; uint8_t inb(uint16_t port);
inb:
    xor eax, eax
    mov dx, [esp + 4]
    in al, dx
    ret

; void outb(uint16_t port, uint8_t val);
outb:
    mov dx, [esp + 4]
    mov al, [esp + 8]
    out dx, al
    ret

; uint16_t inw(uint16_t port);
inw:
    xor eax, eax
    mov dx, [esp + 4]
    in ax, dx
    ret

; void outw(uint16_t port, uint16_t val);
outw:
    mov dx, [esp + 4]
    mov ax, [esp + 8]
    out dx, ax
    ret

; uint32_t inl(uint16_t port);
inl:
    mov dx, [esp + 4]
    in eax, dx
    ret

; void outl(uint16_t port, uint32_t val);
outl:
    mov dx, [esp + 4]
    mov eax, [esp + 8]
    out dx, eax
    ret

; void io_wait(void);
io_wait:
    out 0x80, al
    ret
