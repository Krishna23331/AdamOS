## Flie Structure
```
AdamOS/
│
├── boot/
│   └── grub.cfg
│
├── kernel/
│   ├── kernel.c
│   ├── terminal.c
│   ├── terminal.h
│   ├── gdt.c
│   ├── gdt.h
│   ├── idt.c
│   ├── idt.h
│   ├── interrupts.c
│   ├── interrupts.h
│   └── types.h
│
├── arch/
│   └── x86_64/
│       ├── boot.asm
│       ├── gdt.asm
│       ├── idt.asm
│       ├── isr.asm
│       └── io.asm
│
├── linker.ld
├── Makefile
└── README.md
```