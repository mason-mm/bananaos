# Copyright (c) 2026 Mason Maday

export PATH := /home/mason/opt/cross/bin:$(PATH)

CC := x86_64-elf-gcc
HOST_CC := gcc
AS := nasm
LD := x86_64-elf-ld

CFLAGS := -std=gnu11 -ffreestanding -fno-stack-protector -fno-stack-check \
          -fno-lto -m64 -march=x86-64 -mno-80387 -mno-mmx -mno-sse \
          -mno-sse2 -mno-red-zone -mcmodel=kernel -Wall -Wextra -Werror \
          -Isrc/libk/include -Isrc/kernel/include -Ilimine

HOST_CFLAGS := -O2 -Wall -Wextra
ASFLAGS := -f elf64
LDFLAGS := -m elf_x86_64 -nostdlib -static -z text -z max-page-size=0x1000 \
           -T src/arch/x86_64/linker.ld

C_SOURCES := $(wildcard src/kernel/*.c src/libk/string/*.c src/libk/stdlib/*.c)
ASM_SOURCES := $(wildcard src/arch/x86_64/*.asm)

OBJ := $(patsubst src/%.c,build/%.c.o,$(C_SOURCES)) \
       $(patsubst src/%.asm,build/%.asm.o,$(ASM_SOURCES))

KERNEL := build/bananaos.elf
ISO := build/bananaos.iso
ISO_ROOT := build/iso_root
LIMINE_TOOL := limine/limine
EFI_BOOT := $(firstword $(wildcard limine/BOOTX64.EFI limine/limine-uefi.x64.efi limine/limine-x64.efi))

all: $(ISO)

$(LIMINE_TOOL): limine/limine.c
	$(HOST_CC) $(HOST_CFLAGS) $< -o $@

$(KERNEL): $(OBJ)
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) $(OBJ) -o $@

$(ISO): $(KERNEL) limine.conf $(LIMINE_TOOL)
	@rm -rf $(ISO_ROOT)
	@mkdir -p $(ISO_ROOT)/boot/limine $(ISO_ROOT)/EFI/BOOT
	cp $(KERNEL) $(ISO_ROOT)/boot/bananaos.elf
	cp limine.conf $(ISO_ROOT)/boot/limine/limine.conf
	cp limine/limine-bios.sys limine/limine-bios-cd.bin limine/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	@if [ -n "$(EFI_BOOT)" ]; then cp "$(EFI_BOOT)" $(ISO_ROOT)/EFI/BOOT/BOOTX64.EFI; fi
	xorriso -as mkisofs -b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISO_ROOT) -o $(ISO)
	$(LIMINE_TOOL) bios-install $(ISO)

run: $(ISO)
	qemu-system-x86_64 -M q35 -m 256M -cdrom $(ISO) -serial stdio -no-reboot -no-shutdown

uefi-run: $(ISO)
	@OVMF_CODE=$$(find /usr/share -name "OVMF_CODE*.fd" 2>/dev/null | head -n 1); \
	OVMF_VARS_SRC=$$(find /usr/share -name "OVMF_VARS*.fd" 2>/dev/null | head -n 1); \
	if [ -z "$$OVMF_CODE" ]; then echo "Install edk2-ovmf first: sudo pacman -Syu --needed edk2-ovmf"; exit 1; fi; \
	if [ -n "$$OVMF_VARS_SRC" ]; then cp "$$OVMF_VARS_SRC" /tmp/OVMF_VARS.fd; \
		qemu-system-x86_64 -M q35 -m 256M -cdrom $(ISO) -serial stdio -no-reboot -no-shutdown \
			-drive if=pflash,format=raw,readonly=on,file="$$OVMF_CODE" \
			-drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd; \
	else \
		qemu-system-x86_64 -M q35 -m 256M -cdrom $(ISO) -serial stdio -no-reboot -no-shutdown \
			-drive if=pflash,format=raw,readonly=on,file="$$OVMF_CODE"; \
	fi

build/%.c.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.asm.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -rf build $(LIMINE_TOOL)

.PHONY: all run uefi-run clean
