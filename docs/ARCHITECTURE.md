# BananaOS Architecture

Copyright (c) 2026 Mason Maday

## Vision
BananaOS is an `x86_64` operating system written in Assembly and freestanding C,
combining Arch Linux-style customization and terminal-first control with
Windows-grade hardware support, graphics, and gaming compatibility.

## Boot & Execution Model
- **Bootloader:** Limine (`limine` protocol) entering 64-bit Long Mode.
- **Kernel Virtual Base:** Higher-half kernel mapped at `0xffffffff80000000`.
- **Stack:** 16-byte aligned initial kernel stack in `.bss` (`stack_top`).
- **Freestanding Runtime (`libk`):** Minimal C runtime implemented inside the
  kernel without host `libc` dependencies.
