ENTRY(_start)

SECTIONS
{
    . = 0x80000000;
    _kernel_start = .;

    .text   : { KEEP(*(.text.init)) *(.text .text.*) }
    .rodata : ALIGN(16) { *(.rodata .rodata.* .srodata .srodata.*) }
    .data   : ALIGN(16) { *(.data .data.*)
                          __global_pointer$ = . + 0x800;
                          *(.sdata .sdata.*) }
    .bss    : ALIGN(16) { _sbss = .;
                          *(.sbss .sbss.* .bss .bss.*) *(COMMON)
                          . = ALIGN(16);
                          _ebss = .; }

    . = ALIGN(4K);
    _kernel_end = .;
}
