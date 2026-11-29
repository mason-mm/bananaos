/* Copyright (c) 2026 Mason Maday */

#include <kernel/gdt.h>
#include <kernel/idt.h>
#include <kernel/pic.h>
#include <kernel/pit.h>
#include <stdio.h>
#include <stdlib.h>

#define IDT_VECTOR_COUNT 48
#define IDT_GATE_INTERRUPT_64 0x8E

struct __attribute__((packed)) idt_gate {
    uint16_t base_lo;
    uint16_t sel;
    uint8_t ist;
    uint8_t flags;
    uint16_t base_mid;
    uint32_t base_hi;
    uint32_t reserved;
};

struct __attribute__((packed)) idt_descriptor {
    uint16_t size;
    uint64_t offset;
};

extern void stub_0(void);
extern void stub_1(void);
extern void stub_2(void);
extern void stub_3(void);
extern void stub_4(void);
extern void stub_5(void);
extern void stub_6(void);
extern void stub_7(void);
extern void stub_8(void);
extern void stub_9(void);
extern void stub_10(void);
extern void stub_11(void);
extern void stub_12(void);
extern void stub_13(void);
extern void stub_14(void);
extern void stub_15(void);
extern void stub_16(void);
extern void stub_17(void);
extern void stub_18(void);
extern void stub_19(void);
extern void stub_20(void);
extern void stub_21(void);
extern void stub_22(void);
extern void stub_23(void);
extern void stub_24(void);
extern void stub_25(void);
extern void stub_26(void);
extern void stub_27(void);
extern void stub_28(void);
extern void stub_29(void);
extern void stub_30(void);
extern void stub_31(void);

extern void stub_32(void);
extern void stub_33(void);
extern void stub_34(void);
extern void stub_35(void);
extern void stub_36(void);
extern void stub_37(void);
extern void stub_38(void);
extern void stub_39(void);
extern void stub_40(void);
extern void stub_41(void);
extern void stub_42(void);
extern void stub_43(void);
extern void stub_44(void);
extern void stub_45(void);
extern void stub_46(void);
extern void stub_47(void);

static const char* const cpu_exception_names[32] = {
    "Division Error",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 Floating-Point Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved"
};

static struct idt_gate idt_table[256];
static struct idt_descriptor idt_ptr;

static void idt_set_gate(uint8_t vector, uint64_t handler_addr) {
    idt_table[vector].base_lo = (uint16_t)(handler_addr & 0xFFFFULL);
    idt_table[vector].sel = GDT_KERNEL_CODE_SEL;
    idt_table[vector].ist = 0;
    idt_table[vector].flags = IDT_GATE_INTERRUPT_64;
    idt_table[vector].base_mid = (uint16_t)((handler_addr >> 16) & 0xFFFFULL);
    idt_table[vector].base_hi = (uint32_t)((handler_addr >> 32) & 0xFFFFFFFFULL);
    idt_table[vector].reserved = 0;
}

static uint64_t read_cr2(void) {
    uint64_t val;
    __asm__ volatile("mov %%cr2, %0" : "=r"(val));
    return val;
}

void idt_install(void) {
    void (*stubs[IDT_VECTOR_COUNT])(void) = {
        stub_0,  stub_1,  stub_2,  stub_3,  stub_4,  stub_5,  stub_6,  stub_7,
        stub_8,  stub_9,  stub_10, stub_11, stub_12, stub_13, stub_14, stub_15,
        stub_16, stub_17, stub_18, stub_19, stub_20, stub_21, stub_22, stub_23,
        stub_24, stub_25, stub_26, stub_27, stub_28, stub_29, stub_30, stub_31,
        stub_32, stub_33, stub_34, stub_35, stub_36, stub_37, stub_38, stub_39,
        stub_40, stub_41, stub_42, stub_43, stub_44, stub_45, stub_46, stub_47
    };

    for (uint8_t i = 0; i < IDT_VECTOR_COUNT; i++) {
        idt_set_gate(i, (uint64_t)(uintptr_t)stubs[i]);
    }

    idt_ptr.size = (uint16_t)(sizeof(idt_table) - 1);
    idt_ptr.offset = (uint64_t)(uintptr_t)&idt_table[0];

    __asm__ volatile("lidt (%0)" : : "r"(&idt_ptr) : "memory");
    kprintf("[IDT] Installed %u interrupt/exception gates at %p\n",
            (unsigned int)IDT_VECTOR_COUNT, (void*)(uintptr_t)idt_ptr.offset);
}

void exception_dispatch(struct cpu_regs_frame* regs) {
    uint64_t vec = regs->int_no;
    const char* name = (vec < 32u) ? cpu_exception_names[vec] : "Unknown";

    kprintf("\n[PANIC] CPU Exception %llu (%s) | err=%llu | RIP=0x%llx | RSP=0x%llx\n",
            (unsigned long long)vec,
            name,
            (unsigned long long)regs->err_code,
            (unsigned long long)regs->rip,
            (unsigned long long)regs->rsp);

    if (vec == 14u) {
        kprintf("[PANIC] Page Fault CR2=0x%llx\n", (unsigned long long)read_cr2());
    }

    kprintf("[PANIC] RAX=0x%llx RBX=0x%llx RCX=0x%llx RDX=0x%llx\n",
            (unsigned long long)regs->rax,
            (unsigned long long)regs->rbx,
            (unsigned long long)regs->rcx,
            (unsigned long long)regs->rdx);

    abort();
}

void irq_dispatch(struct cpu_regs_frame* regs) {
    uint8_t irq = (uint8_t)(regs->int_no - PIC1_OFFSET);

    if (irq == 0u) {
        pit_on_tick();
    }

    pic_send_eoi(irq);
}
