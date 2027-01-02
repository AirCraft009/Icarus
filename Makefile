# Build file for the Icarus project. Run from the project root (or use: make -C <project root>).
#
#   make [icarus_kernel]   build the kernel ELF and stage it in the ISO directory
#   make icarus_iso        kernel + bootable ISO (without initramfs)
#   make icarus_full_iso   kernel + user programs + initramfs + bootable ISO
#   make icarus_clean      remove the build directory
#   make icarus_qemu       boot the existing ISO in QEMU
#   make icarus_run        clean + integrate newlib (with syscalls.c) + full ISO + QEMU
#
#   make libc_install      copy syscalls.c and the shared syscall header into newlib
#   make libc_clean        remove those copies
#
#   make newlib_setup      libc_install + download, build and install newlib (newlib-setup.sh)
#   make newlib_integrate  build stubs and crt1.S, copy headers, libraries and startup files into the cross compiler
#   make newlib_clean      remove the newlib build output
#   make newlib_distclean  also remove the downloaded sources and installed newlib (keeps stubs)
#
# Overridable: ICARUS_CC, ICARUS_NASM, BUILD_DIR, NEWLIB_ROOT, SYSCALLS_SOURCE,
#              SYSCALLS_HEADER, TARGET, CROSS_PREFIX

ICARUS_CC   ?= x86_64-icarus-gcc
ICARUS_NASM ?= nasm
QEMU        ?= qemu-system-x86_64
BUILD_DIR   ?= build

SOURCE_ROOT      := x64/src
KERNEL_DIR       := $(SOURCE_ROOT)/kernel
LIBC_DIR         := $(SOURCE_ROOT)/icarus-libc
USER_DIR         := $(SOURCE_ROOT)/userland
INCLUDE_DIR      := x64/include
LIBC_INCLUDE_DIR := $(INCLUDE_DIR)/icarus-libc
LINKER_SCRIPT    := $(KERNEL_DIR)/linker.ld
GRUB_CONFIG      := grub.cfg
INIT_RAM_FS      := root-fs

OBJECT_DIR := $(BUILD_DIR)/obj
KERNEL_ELF := $(BUILD_DIR)/Icarus_kernel.elf
ISO_DIR    := $(BUILD_DIR)/iso
ISO_FILE   := $(BUILD_DIR)/icarus.iso
DISK	   := $(BUILD_DIR)/disk.img
QEMU_FLAGS := -cdrom $(ISO_FILE) -boot d -m 2048 -machine q35 -no-reboot -no-shutdown \
              -d int -D ./qemu-debug-log \
              -drive file=$(DISK),if=none,id=disk0,format=raw \
              -device pcie-root-port,id=rp1 \
              -device nvme,drive=disk0,serial=1234,bus=rp1

NEWLIB_ROOT     ?= $(HOME)/opt/icarus-newlib
STUBS_DIR       := $(NEWLIB_ROOT)/stubs
SYSCALLS_SOURCE ?= $(LIBC_DIR)/syscalls.c

TARGET              ?= x86_64-icarus
CROSS_PREFIX        ?= $(HOME)/opt/icarus-cross
NEWLIB_SETUP_SCRIPT := newlib-setup.sh
NEWLIB_BUILD_DIR    := $(NEWLIB_ROOT)/build
NEWLIB_SYSROOT      := $(NEWLIB_ROOT)/$(TARGET)
TOOLCHAIN_SYSROOT   := $(CROSS_PREFIX)/$(TARGET)
CRT1_SOURCE         := $(LIBC_DIR)/crt1.S
SYSCALLS_HEADER     ?= $(INCLUDE_DIR)/syscalls_definitions.h
INSTALLED_HEADER    := $(NEWLIB_SYSROOT)/include/$(notdir $(SYSCALLS_HEADER))
MERGED_LIBC         := $(NEWLIB_BUILD_DIR)/libc-with-stubs.a

INCLUDE_FLAGS := -I$(INCLUDE_DIR)/ -I$(LIBC_INCLUDE_DIR)/

C_FLAGS := -m64 -ffreestanding -fno-pie -fno-pic -fno-stack-protector \
           -fno-asynchronous-unwind-tables -mno-red-zone -mgeneral-regs-only \
           -Wall -Wextra -mcmodel=kernel $(INCLUDE_FLAGS) -g
ASM_FLAGS  := -m64 $(INCLUDE_FLAGS)
NASM_FLAGS := -f elf64 $(INCLUDE_FLAGS)
LINK_FLAGS := -m64 -nostdlib -static -no-pie -fno-pie -fno-pic \
              -z max-page-size=0x1000 -T $(LINKER_SCRIPT)

find_sources = $(sort $(shell find $(1) -name '*.c' -o -name '*.S' -o -name '*.asm'))

KERNEL_SOURCES := $(call find_sources,$(KERNEL_DIR))
# syscalls.c and crt1.S belong to userspace, so the kernel does not compile them.
LIBC_SOURCES   := $(filter-out $(SYSCALLS_SOURCE) %/crt1.S,$(call find_sources,$(LIBC_DIR)))

# x64/src/kernel/file.c -> build/obj/kernel/file.c.o
KERNEL_OBJECTS := $(patsubst $(SOURCE_ROOT)/%,$(OBJECT_DIR)/%.o,$(KERNEL_SOURCES) $(LIBC_SOURCES))

.DEFAULT_GOAL := icarus_kernel
.DELETE_ON_ERROR:
.PHONY: icarus_kernel icarus_iso icarus_full_iso icarus_clean icarus_stage icarus_user
.PHONY: libc_install libc_clean icarus_qemu icarus_run
.PHONY: newlib_setup newlib_integrate newlib_clean newlib_distclean

# ---------------------------------------------------------------- icarus

icarus_kernel: icarus_stage

icarus_iso: icarus_stage
	grub-mkrescue -o $(ISO_FILE) $(ISO_DIR)

icarus_full_iso: icarus_stage icarus_user
	tar --format=ustar --owner=0 --group=0 --numeric-owner -cvf $(INIT_RAM_FS)/initramfs.tar -C $(INIT_RAM_FS)/bin .
	cp $(INIT_RAM_FS)/initramfs.tar $(ISO_DIR)/boot/initramfs.tar
	grub-mkrescue -o $(ISO_FILE) $(ISO_DIR)

icarus_clean:
	rm -rf $(BUILD_DIR)

icarus_qemu: $(DISK)
	$(QEMU) $(QEMU_FLAGS)

icarus_qemu_debug: $(DISK)
	$(QEMU) $(QEMU_FLAGS) -s -S

# Separate make calls keep this order, even with -j.
icarus_run:
	$(MAKE) icarus_clean
	$(MAKE) libc_install
	$(MAKE) newlib_integrate
	$(MAKE) icarus_full_iso
	$(MAKE) icarus_qemu

icarus_run_debug:
	$(MAKE) icarus_clean
	$(MAKE) libc_install
	$(MAKE) newlib_integrate
	$(MAKE) icarus_full_iso
	$(MAKE) icarus_qemu_debug

# Internal: the ISO directory is recreated so no old initramfs ends up in a new ISO.
icarus_stage: $(KERNEL_ELF)
	rm -rf $(ISO_DIR)
	mkdir -p $(ISO_DIR)/boot/grub
	cp $(KERNEL_ELF) $(ISO_DIR)/boot/Icarus_kernel.elf
	cp $(GRUB_CONFIG) $(ISO_DIR)/boot/grub/grub.cfg

# Internal: user programs are always rebuilt from scratch.
icarus_user:
	rm -rf $(INIT_RAM_FS)
	mkdir -p $(INIT_RAM_FS)/bin
	@set -e; for source_file in $$(find $(USER_DIR) -name '*main.c' -o -name '*main.S' | sort); do \
		binary_file="$(INIT_RAM_FS)/bin/$${source_file#$(USER_DIR)/}"; \
		mkdir -p "$$(dirname "$$binary_file")"; \
		echo "CC  $$source_file"; \
		$(ICARUS_CC) -static "$$source_file" -o "$$binary_file"; \
	done

$(DISK):
	qemu-img create -f raw $(DISK) 64M

$(KERNEL_ELF): $(KERNEL_OBJECTS) $(LINKER_SCRIPT) Makefile
	$(if $(KERNEL_SOURCES),,$(error no .c, .S or .asm files found in $(KERNEL_DIR)))
	$(if $(LIBC_SOURCES),,$(error no .c, .S or .asm files found in $(LIBC_DIR)))
	$(ICARUS_CC) $(LINK_FLAGS) $(KERNEL_OBJECTS) -o $@

# -MMD/-MD write a .d file next to each object, listing the headers it depends on.
$(OBJECT_DIR)/%.c.o: $(SOURCE_ROOT)/%.c Makefile
	@mkdir -p $(@D)
	$(ICARUS_CC) $(C_FLAGS) -MMD -MP -c $< -o $@

$(OBJECT_DIR)/%.S.o: $(SOURCE_ROOT)/%.S Makefile
	@mkdir -p $(@D)
	$(ICARUS_CC) $(ASM_FLAGS) -MMD -MP -c $< -o $@

$(OBJECT_DIR)/%.asm.o: $(SOURCE_ROOT)/%.asm Makefile
	@mkdir -p $(@D)
	$(ICARUS_NASM) $(NASM_FLAGS) -MD $(@:.o=.d) -MP $< -o $@

-include $(KERNEL_OBJECTS:.o=.d)

# ------------------------------------------------------------------ libc

libc_install:
	mkdir -p $(STUBS_DIR) $(NEWLIB_SYSROOT)/include
	cp $(SYSCALLS_SOURCE) $(STUBS_DIR)/syscalls.c
	cp $(SYSCALLS_HEADER) $(INSTALLED_HEADER)

libc_clean:
	rm -f $(STUBS_DIR)/syscalls.c $(STUBS_DIR)/syscalls.o $(INSTALLED_HEADER)

# ---------------------------------------------------------------- newlib

# MAKEFLAGS is removed so newlib's own build is not affected by the flags of this make.
newlib_setup: libc_install
	env -u MAKEFLAGS -u MAKELEVEL TARGET='$(TARGET)' INSTALL_ROOT='$(NEWLIB_ROOT)' \
		CROSS_PREFIX='$(CROSS_PREFIX)' bash $(NEWLIB_SETUP_SCRIPT)

newlib_integrate: export PATH := $(CROSS_PREFIX)/bin:$(PATH)

newlib_integrate:
	@test -f $(NEWLIB_SYSROOT)/lib/libc.a || { echo "error: newlib is not installed, run: make newlib_setup" >&2; exit 1; }
	$(MAKE) -C $(STUBS_DIR) TARGET=$(TARGET) PREFIX=$(NEWLIB_ROOT) install
	mkdir -p $(TOOLCHAIN_SYSROOT)/include $(TOOLCHAIN_SYSROOT)/lib $(NEWLIB_BUILD_DIR)
	cp -a $(NEWLIB_SYSROOT)/include/. $(TOOLCHAIN_SYSROOT)/include/
	rm -f $(MERGED_LIBC)
	printf 'create %s\naddlib %s\naddlib %s\nsave\nend\n' $(MERGED_LIBC) \
		$(NEWLIB_SYSROOT)/lib/libc.a $(NEWLIB_SYSROOT)/lib/libicarus-stubs.a | $(TARGET)-ar -M
	$(TARGET)-ranlib $(MERGED_LIBC)
	install -m 644 $(MERGED_LIBC) $(TOOLCHAIN_SYSROOT)/lib/libc.a
	install -m 644 $(NEWLIB_SYSROOT)/lib/libm.a $(TOOLCHAIN_SYSROOT)/lib/libm.a
	@# Startup files in the stubs directory (crt1.o etc.) come along.
	@set -e; for startup_file in $(STUBS_DIR)/*.o; do \
		[ -f "$$startup_file" ] || continue; \
		[ "$${startup_file##*/}" = syscalls.o ] && continue; \
		install -m 644 "$$startup_file" $(TOOLCHAIN_SYSROOT)/lib/; \
	done
	$(TARGET)-gcc -c $(CRT1_SOURCE) -o $(TOOLCHAIN_SYSROOT)/lib/crt1.o
	@# gcc asks for crtbeginT.o with -static; a copy of its own crtbegin.o serves as that.
	@crtbegin_file="$$($(TARGET)-gcc -print-file-name=crtbegin.o)"; \
		test -f "$$crtbegin_file" || { echo "error: GCC's crtbegin.o not found" >&2; exit 1; }; \
		cp "$$crtbegin_file" "$${crtbegin_file%.o}T.o"
	@echo "link test without any -I/-L flags"
	@printf '#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n    char *buffer = malloc(64);\n    snprintf(buffer, 64, "%%s %%d", "icarus", 42);\n    puts(buffer);\n    free(buffer);\n    return 0;\n}\n' \
		| $(TARGET)-gcc -static -nostdlib -x c - -o $(NEWLIB_BUILD_DIR)/link-test.elf -Wl,-e,main -lc -lgcc \
		&& echo "link test passed" || echo "warning: link test failed, see output above" >&2
	@rm -f $(NEWLIB_BUILD_DIR)/link-test.elf

# crtbeginT.o is what gcc asks for with -static; a copy of its own crtbegin.o serves as that.
newlib_crt:
	mkdir -p $(TOOLCHAIN_SYSROOT)/lib
	$(TARGET)-gcc -c $(CRT1_SOURCE) -o $(TOOLCHAIN_SYSROOT)/lib/crt1.o
	@crtbegin_file="$$($(TARGET)-gcc -print-file-name=crtbegin.o)"; \
		test -f "$$crtbegin_file" || { echo "error: GCC's crtbegin.o not found" >&2; exit 1; }; \
		cp "$$crtbegin_file" "$${crtbegin_file%.o}T.o"

# Only build output; other files you put into the stubs directory stay.
newlib_clean:
	$(if $(and $(NEWLIB_ROOT),$(TARGET)),,$(error NEWLIB_ROOT and TARGET must not be empty))
	rm -rf $(NEWLIB_BUILD_DIR)
	rm -f $(STUBS_DIR)/syscalls.o $(STUBS_DIR)/libicarus-stubs.a

newlib_distclean: newlib_clean
	rm -rf $(NEWLIB_ROOT)/src $(NEWLIB_SYSROOT)