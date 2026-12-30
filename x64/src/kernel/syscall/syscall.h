//
// Created by cocon on 23.10.2026.
//

#ifndef ICARUS_SYSCALL_H
#define ICARUS_SYSCALL_H
#pragma once
#include <stdint.h>

#define EFER_SCE                    (1ULL << 0)

#define RFLAGS_TF                   0x100ULL
#define RFLAGS_IF                   0x200ULL
#define RFLAGS_DF                   0x400ULL
#define SYSCALL_RFLAGS_MASK         (RFLAGS_TF | RFLAGS_IF | RFLAGS_DF)

#define KERNEL_CODE_SELECTOR        0x08ULL
#define KERNEL_DATA_SELECTOR        0x10ULL
#define USER_DATA_SELECTOR          0x18ULL
#define USER_CODE_SELECTOR          0x20ULL

#define STAR_SYSRET_BASE            0x10ULL
#define STAR_SYSCALL_SHIFT          32
#define STAR_SYSRET_SHIFT           48
#define STAR_VALUE                  ((STAR_SYSRET_BASE << STAR_SYSRET_SHIFT) | \
(KERNEL_CODE_SELECTOR << STAR_SYSCALL_SHIFT))

#define INITIAL_USER_GS_BASE        0x10ULL
#define KERNEL_STACK_ALIGNMENT      16

// checked against the bit positions, so a mangled hex constant can't pass
_Static_assert(RFLAGS_TF == (1ULL << 8), "RFLAGS.TF is bit 8");
_Static_assert(RFLAGS_IF == (1ULL << 9), "RFLAGS.IF is bit 9");
_Static_assert(RFLAGS_DF == (1ULL << 10), "RFLAGS.DF is bit 10");
_Static_assert((SYSCALL_RFLAGS_MASK & RFLAGS_TF) != 0, "syscall must clear TF");
_Static_assert((SYSCALL_RFLAGS_MASK & RFLAGS_IF) != 0, "syscall must clear IF");
_Static_assert((SYSCALL_RFLAGS_MASK & RFLAGS_DF) != 0, "syscall must clear DF");

_Static_assert(KERNEL_DATA_SELECTOR == KERNEL_CODE_SELECTOR + 0x8, "syscall loads SS = CS + 8");
_Static_assert(USER_DATA_SELECTOR == STAR_SYSRET_BASE + 0x8, "sysret loads SS = base + 8");
_Static_assert(USER_CODE_SELECTOR == STAR_SYSRET_BASE + 0x10, "64-bit sysret loads CS = base + 16");

int syscall_init();
uint64_t syscall_handler(uint64_t number, uint64_t first, uint64_t second,uint64_t third, uint64_t fourth, uint64_t fifth);


#endif //ICARUS_SYSCALL_H