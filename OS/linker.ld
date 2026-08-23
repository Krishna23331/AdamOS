ENTRY(_start)

SECTIONS
{
    /* The kernel will be loaded at 1MB (0x00100000) */
    . = 0x00100000;
    _kernel_start = .;

    /* Multiboot header section placed first */
    .multiboot ALIGN(4K) :
    {
        *(.multiboot)
    }

    /* Kernel code */
    .text ALIGN(4K) :
    {
        *(.text)
        *(.text.*)
    }

    /* Read-only data */
    .rodata ALIGN(4K) :
    {
        *(.rodata)
        *(.rodata.*)
    }

    /* Initialized read-write data */
    .data ALIGN(4K) :
    {
        *(.data)
        *(.data.*)
    }

    /* Uninitialized data (BSS) and kernel stack */
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }

    . = ALIGN(4K);
    _kernel_end = .;
}
