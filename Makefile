# Build file for the Icarus project. Run from the project root (or use: make -C <project root>).
#
#   make [icarus_kernel]   build the kernel ELF and stage it in the ISO directory
#   make icarus_iso        kernel + bootable ISO (without initramfs)
#   make icarus_full_iso   kernel + user programs + initramfs + bootable ISO
#   make icarus_clean      remove the build directory
#   make icarus_qemu       boot the existing ISO in QEMU
#   make icarus_run        clean + integrate newlib (with syscalls.c) + full ISO + QEMU
#
#   make libc_build        compile syscalls.c and crt1.S into objects
#   make libc_install      libc_build + copy the objects into the newlib stubs directory
#   make libc_clean        remove those objects
#
#   make newlib_setup      download, build and install newlib (setup-icarus-newlib.sh)
#   make newlib_integrate  copy headers, libraries and startup files into the cross compiler
#   make newlib_clean      remove the newlib build output
#   make newlib_distclean  also remove the downloaded sources and installed newlib (keeps stubs)
#
# Overridable: ICARUS_CC, ICARUS_NASM, BUILD_DIR, NEWLIB_ROOT, SYSCALLS_SOURCE,
#              TARGET, CROSS_PREFIX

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
QEMU_FLAGS := -cdrom $(ISO_FILE) -boot d -m 2048 -machine q35 -no-reboot -no-shutdown \
              -d int -D ./qemu-debug-log

NEWLIB_ROOT     ?= $(HOME)/opt/icarus-newlib
STUBS_DIR       := $(NEWLIB_ROOT)/stubs
SYSCALLS_SOURCE ?= $(LIBC_DIR)/syscalls.c

TARGET              ?= x86_64-icarus
CROSS_PREFIX        ?= $(HOME)/opt/icarus-cross
NEWLIB_SETUP_SCRIPT := setup-icarus-newlib.sh
NEWLIB_BUILD_DIR    := $(NEWLIB_ROOT)/build
NEWLIB_SYSROOT      := $(NEWLIB_ROOT)/$(TARGET)
TOOLCHAIN_SYSROOT   := $(CROSS_PREFIX)/$(TARGET)
CRT1_SOURCE         := $(SOURCE_ROOT)/icarus-libc/crt1.S
LIBC_BUILD_DIR      := $(BUILD_DIR)/libc
LIBC_OBJECTS        := $(LIBC_BUILD_DIR)/syscalls.o $(LIBC_BUILD_DIR)/crt1.o
# -idirafter: shared headers in x64/include are found, but never replace a newlib header.
STUB_FLAGS          := -O2 -g -Wall -Wextra -isystem $(NEWLIB_SYSROOT)/include -idirafter $(INCLUDE_DIR)
MERGED_LIBC         := $(NEWLIB_BUILD_DIR)/libc-with-stubs.a

INCLUDE_FLAGS := -I$(INCLUDE_DIR)/ -I$(LIBC_INCLUDE_DIR)/

C_FLAGS := -m64 -ffreestanding -fno-pie -fno-pic -fno-stack-protector \
           -fno-asynchronous-unwind-tables -mno-red-zone -mgeneral-regs-only \
           -Wall -Wextra -mcmodel=kernel $(INCLUDE_FLAGS)
ASM_FLAGS  := -m64 $(INCLUDE_FLAGS)
NASM_FLAGS := -f elf64 $(INCLUDE_FLAGS)
LINK_FLAGS := -m64 -nostdlib -static -no-pie -fno-pie -fno-pic \
              -z max-page-size=0x1000 -T $(LINKER_SCRIPT)

find_sources = $(sort $(shell find $(1) -name '*.c' -o -name '*.S' -o -name '*.asm'))

KERNEL_SOURCES := $(call find_sources,$(KERNEL_DIR))
# syscalls.c belongs to newlib (see libc_install), so the kernel does not compile it.
LIBC_SOURCES   := $(filter-out $(SYSCALLS_SOURCE),$(call find_sources,$(LIBC_DIR)))

# x64/src/kernel/file.c -> build/obj/kernel/file.c.o
KERNEL_OBJECTS := $(patsubst $(SOURCE_ROOT)/%,$(OBJECT_DIR)/%.o,$(KERNEL_SOURCES) $(LIBC_SOURCES))

.DEFAULT_GOAL := icarus_kernel
.DELETE_ON_ERROR:
.PHONY: icarus_kernel icarus_iso icarus_full_iso icarus_clean icarus_stage icarus_user
.PHONY: libc_build libc_install libc_clean icarus_qemu icarus_run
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

icarus_qemu:
	$(QEMU) $(QEMU_FLAGS)

# Separate make calls keep this order, even with -j.
icarus_run:
	$(MAKE) icarus_clean
	$(MAKE) libc_install
	$(MAKE) newlib_integrate
	$(MAKE) icarus_full_iso
	$(MAKE) icarus_qemu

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

libc_build libc_install: export PATH := $(CROSS_PREFIX)/bin:$(PATH)

libc_build: $(LIBC_OBJECTS)

# -MD also records headers found through -idirafter, so a changed shared header rebuilds.
$(LIBC_BUILD_DIR)/syscalls.o: $(SYSCALLS_SOURCE) Makefile
	@mkdir -p $(@D)
	$(TARGET)-gcc $(STUB_FLAGS) -MD -MP -c $< -o $@

$(LIBC_BUILD_DIR)/crt1.o: $(CRT1_SOURCE) Makefile
	@mkdir -p $(@D)
	$(TARGET)-gcc -c $< -o $@

-include $(LIBC_BUILD_DIR)/syscalls.d

libc_install: libc_build
	mkdir -p $(STUBS_DIR)
	cp $(LIBC_OBJECTS) $(STUBS_DIR)/

libc_clean:
	rm -rf $(LIBC_BUILD_DIR)
	rm -f $(STUBS_DIR)/syscalls.o $(STUBS_DIR)/crt1.o

# ---------------------------------------------------------------- newlib

# MAKEFLAGS is removed so newlib's own build is not affected by the flags of this make.
newlib_setup:
	env -u MAKEFLAGS -u MAKELEVEL TARGET='$(TARGET)' INSTALL_ROOT='$(NEWLIB_ROOT)' \
		CROSS_PREFIX='$(CROSS_PREFIX)' bash $(NEWLIB_SETUP_SCRIPT)

newlib_integrate: export PATH := $(CROSS_PREFIX)/bin:$(PATH)

newlib_integrate:
	@test -f $(NEWLIB_SYSROOT)/lib/libc.a || { echo "error: newlib is not installed, run: make newlib_setup" >&2; exit 1; }
	@test -f $(STUBS_DIR)/syscalls.o && test -f $(STUBS_DIR)/crt1.o || { echo "error: objects missing, run: make libc_install" >&2; exit 1; }
	mkdir -p $(TOOLCHAIN_SYSROOT)/include $(TOOLCHAIN_SYSROOT)/lib $(NEWLIB_BUILD_DIR)
	cp -a $(NEWLIB_SYSROOT)/include/. $(TOOLCHAIN_SYSROOT)/include/
	rm -f $(MERGED_LIBC)
	printf 'create %s\naddlib %s\naddmod %s\nsave\nend\n' $(MERGED_LIBC) \
		$(NEWLIB_SYSROOT)/lib/libc.a $(STUBS_DIR)/syscalls.o | $(TARGET)-ar -M
	$(TARGET)-ranlib $(MERGED_LIBC)
	install -m 644 $(MERGED_LIBC) $(TOOLCHAIN_SYSROOT)/lib/libc.a
	install -m 644 $(NEWLIB_SYSROOT)/lib/libm.a $(TOOLCHAIN_SYSROOT)/lib/libm.a
	@# Startup files in the stubs directory (crt1.o etc.) come along.
	@set -e; for startup_file in $(STUBS_DIR)/*.o; do \
		[ "$${startup_file##*/}" = syscalls.o ] && continue; \
		install -m 644 "$$startup_file" $(TOOLCHAIN_SYSROOT)/lib/; \
	done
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