; Copyright (c) 2026 Mason Maday

bits 64
section .text
extern exception_dispatch
extern irq_dispatch

%macro STUB_WITHOUT_ERR 1
global stub_%1
stub_%1:
    push qword 0
    push qword %1
    jmp common_stub
%endmacro

%macro STUB_WITH_ERR 1
global stub_%1
stub_%1:
    push qword %1
    jmp common_stub
%endmacro

STUB_WITHOUT_ERR 0
STUB_WITHOUT_ERR 1
STUB_WITHOUT_ERR 2
STUB_WITHOUT_ERR 3
STUB_WITHOUT_ERR 4
STUB_WITHOUT_ERR 5
STUB_WITHOUT_ERR 6
STUB_WITHOUT_ERR 7
STUB_WITH_ERR    8
STUB_WITHOUT_ERR 9
STUB_WITH_ERR    10
STUB_WITH_ERR    11
STUB_WITH_ERR    12
STUB_WITH_ERR    13
STUB_WITH_ERR    14
STUB_WITHOUT_ERR 15
STUB_WITHOUT_ERR 16
STUB_WITH_ERR    17
STUB_WITHOUT_ERR 18
STUB_WITHOUT_ERR 19
STUB_WITHOUT_ERR 20
STUB_WITH_ERR    21
STUB_WITHOUT_ERR 22
STUB_WITHOUT_ERR 23
STUB_WITHOUT_ERR 24
STUB_WITHOUT_ERR 25
STUB_WITHOUT_ERR 26
STUB_WITHOUT_ERR 27
STUB_WITHOUT_ERR 28
STUB_WITH_ERR    29
STUB_WITH_ERR    30
STUB_WITHOUT_ERR 31

; Remapped PIC IRQs (32..47)
STUB_WITHOUT_ERR 32
STUB_WITHOUT_ERR 33
STUB_WITHOUT_ERR 34
STUB_WITHOUT_ERR 35
STUB_WITHOUT_ERR 36
STUB_WITHOUT_ERR 37
STUB_WITHOUT_ERR 38
STUB_WITHOUT_ERR 39
STUB_WITHOUT_ERR 40
STUB_WITHOUT_ERR 41
STUB_WITHOUT_ERR 42
STUB_WITHOUT_ERR 43
STUB_WITHOUT_ERR 44
STUB_WITHOUT_ERR 45
STUB_WITHOUT_ERR 46
STUB_WITHOUT_ERR 47

common_stub:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp
    cmp qword [rsp + 120], 32
    jae .call_irq
    call exception_dispatch
    jmp .after_dispatch

.call_irq:
    call irq_dispatch

.after_dispatch:
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16
    iretq
