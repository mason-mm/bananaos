; Copyright (c) 2026 Mason Maday

bits 64
section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kmain

_start:
    cli
    mov rsp, stack_top
    xor rbp, rbp

    call kmain

.hang:
    hlt
    jmp .hang
