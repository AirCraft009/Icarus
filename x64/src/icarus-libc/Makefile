TARGET  := x86_64-icarus
PREFIX  := $(HOME)/opt/icarus-cross
CC      := $(PREFIX)/bin/$(TARGET)-gcc
AR      := $(PREFIX)/bin/$(TARGET)-ar
INSTALL_ROOT := $(HOME)/opt/icarus-newlib}
STUBS_DIR := $(INSTALL_ROOT)/stubs

SOURCES := $(wildcard ./*.c) $(wildcard ./*/*.c)
OBJECTS := $(SOURCES:src/%.c=build-libc/%.o)

SOURCES := $(wildcard ./*.c) $(wildcard ./*/*.c)
OBJECTS := $(SOURCES:./%.c=build-libc/%.o)

.PHONY: all install

all: $(BASEDIR)build-libc/libc.a

build-libc/libc.a: $(OBJECTS)
	$(AR) rcs $@ $(OBJECTS)

build-libc/%.o: ./%.c
	mkdir -p build-libc
	$(CC) -ffreestanding -O2 -I "x64/include/" -c $< -o $@

install: $(BASEDIR)build-libc/libc.a
	mkdir -p $(PREFIX)/$(TARGET)/include $(PREFIX)/$(TARGET)/lib
	rm -rf $(PREFIX)/$(TARGET)/include/*
	cp -r $(BASEDIR)x64/include/icarus-libc/* $(PREFIX)/$(TARGET)/include/
	cp $(BASEDIR)/build-libc/libc.a $(PREFIX)/$(TARGET)/lib/

clean:
	rm -rf build