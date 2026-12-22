# Nexus OS

An operating system built from scratch by **Odiwuor Zacharia Omollo** (Lordgrim Labs) — assembly boot sector, freestanding C kernel, no libc, no runtime.

This repo previously held an AI Studio UI simulator. That was a placeholder. This is the real thing: code that boots on bare metal (verified in QEMU, 19 December 2026).

## What works (v0.7)

- **Boot sector** (`boot/boot.asm`) — 16-bit real mode, loads the kernel from disk, hands over control
- **Kernel** (`kernel/kernel.c`) — VGA text mode driver, cursor, scrolling, string helpers
- **GDT** (`kernel/gdt.c`) — flat 4 GB code/data segments
- **IDT + ISR stubs** (`kernel/idt.c`, `kernel/isr.asm`) — CPU exceptions 0–31, hardware IRQs remapped to vectors 32–47, `int 0x80` gate
- **PIC/IRQ** (`kernel/irq.c`) and **timer** (`kernel/timer.c`)
- **Keyboard** (`kernel/keyboard.c`) — PS/2 input
- **Shell** (`kernel/shell.c`) — interactive command line
- **Memory** (`kernel/memory.c`) — frame allocator and `kmalloc`/`kfree`
- **Paging** (`kernel/paging.c`) — virtual memory, ring-3 accessible region
- **User mode** (`kernel/user.c`) — ring 3 and syscalls
- **ATA disk** (`kernel/ata.c`) and **persistent filesystem** (`kernel/fs.c`) — files survive reboot

## Status

Honest limits: this is an early research kernel, not a daily-driver OS. The scheduler (v0.8) is in progress and not in this tree yet. Build/boot verification was done in QEMU on the development machine; the entry glue and Makefile live with that setup and will be committed once consolidated.

All kernel C files compile freestanding:

```bash
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c kernel/*.c
```

## Vision

Nexus OS aims at a modern OS that can work with any device — including new, unseen ones — through device self-description and interface negotiation rather than pre-written drivers for everything.

## Author

Odiwuor Zacharia Omollo — [omollohzack.github.io](https://omollohzack.github.io) · Lordgrim Labs
