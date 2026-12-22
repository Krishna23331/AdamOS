# AdamOS on RISC-V (QEMU `virt`)

Needs `riscv64-unknown-elf-gcc` and `qemu-system-riscv32`.

    make -f Makefile.riscv run            # Ctrl-A then X quits
    make -f Makefile.riscv run HEAP_KB=64

- New code: `arch/riscv32/`. Board addresses: `arch/riscv32/platform.h`.
- Shared files changed (guarded by `#ifdef __riscv` / `HEAP_KB`):
  `kernel/memory.c`, `shell.c`, `ai.c`, `vfs.c`.
- x86 build is unchanged in use: `make`.
- Not yet supported: Vajra-Core hardware (its UART register map and memory
  map differ), VGA, PS/2.
