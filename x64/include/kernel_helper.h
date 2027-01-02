//
// Created by cocon on 22.09.2026.
//

#ifndef ICARUS_KERNEL_HELPER_H
#define ICARUS_KERNEL_HELPER_H
#pragma once

#include <stdint.h>
#include "page_definitions.h"

#define KERNEL_VMA 0xFFFFFFFF80000000ULL
#define KERNEL_HEAP_ADDR 0xFFFFFF0000000000ULL
#define KERNEL_MMIO 0xFFFFFE0000000000ULL
#define KERNEL_MODULE 0xFFFFFD0000000000ULL
#define SYSCALL_STACK_PAGE_COUNT 0x4
#define SYSCALL_STACK_PAGE_SIZE DEFAULT_PAGE
#define SYSCALL_STACK (0xFFFFFCFFFFFFFFF0UL)
#define SYSCALL_STACK_BOTTOM (SYSCALL_STACK - SYSCALL_STACK_PAGE_COUNT * PAGE_TYPE_TO_SIZE(SYSCALL_STACK_PAGE_SIZE))

#define KERNEL_CS 0x08
#define USER_CS 0x23
#define KERNEL_SS 0x10
#define USER_SS 0x1b

#define INVALID_PHYS_ADDR UINT64_MAX
// page size for each bitmap entry
#define DEFAULT_PAGE_SIZE 4096ULL

#define ALIGN_UP(addr, align)   (((addr) + (align) - 1) & ~((align) - 1))
#define ALIGN_DOWN(addr, align) ((addr) & ~((align) - 1))
#define KERNEL_PHYS_TO_VIRT(p) ((uintptr_t)(p) + KERNEL_VMA)
#define KERNEL_VIRT_TO_PHYS(p) ((uintptr_t)(p) - KERNEL_VMA)

#define MMIO_PHYS_TO_VIRT(p) ((uintptr_t)(p) + KERNEL_MMIO)
#define MMIO_VIRT_TO_PHYS(p) ((uintptr_t)(p) - KERNEL_MMIO)

#define MODULE_PHYS_TO_VIRT(p) ((uintptr_t)(p) + KERNEL_MMIO)
#define MODULE_VIRT_TO_PHYS(p) ((uintptr_t)(p) - KERNEL_MMIO)

#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT 0xCFC

#define MSR_EFER            0xC0000080
#define MSR_STAR            0xC0000081
#define MSR_LSTAR           0xC0000082
#define MSR_FMASK           0xC0000084
#define MSR_FSBASE          0xC0000100
#define MSR_GSBASE          0xC0000101
#define MSR_KernelGSBase    0xC0000102

static __inline uint64_t read_cr3(void){
    uint64_t value;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(value));
    return value;
}

static __inline void write_cr3(uint64_t value) {
    __asm__ volatile ("mov %0, %%cr3" : : "r"(value) : "memory");
}

static __inline uint64_t read_cr4(void){
    uint64_t value;
    __asm__ volatile ("mov %%cr4, %0" : "=r"(value));
    return value;
}

static __inline void write_cr4(uint64_t value) {
    __asm__ volatile ("mov %0, %%cr4" : : "r"(value) : "memory");
}

/**
 *reads the ptr to the lcore_ktable currently in use
 */
static __inline uintptr_t read_gs(void){
    uintptr_t value;
    __asm__ volatile ("mov %%gs:0x0 , %0" : "=r"(value));
    return value;
}

static __inline uint32_t read_cs(void) {
    uint32_t value;
    __asm__ volatile ("mov %%cs , %0" : "=r"(value));
    return value;
}

static __inline void pci_set_index(uint32_t index){
    __asm__ volatile ("outl %0, %1"
                      :
                      : "a"(index), "Nd"(PCI_INDEX_PORT));
}

static __inline void pci_write_val(uint32_t value){
    __asm__ volatile ("outl %0, %1"
                      :
                      : "a"(value), "Nd"(PCI_DATA_PORT));
}

static __inline uint32_t pci_read_val(){
    uint32_t value;
    __asm__ volatile ("inl %1, %0"
                      :
                      : "a"(value), "Nd"(PCI_DATA_PORT));
    return value;
}

static __inline void invlpg(const void *addr) {
    __asm__ volatile ("invlpg (%0)" : : "r"(addr) : "memory");
}


static __inline void cpuSetMSR(uint32_t msr, uint32_t lo, uint32_t hi) {
    __asm__ __volatile__(
        "wrmsr"
        :
        : "c"(msr), "a"(lo), "d"(hi)
    );
}

static __inline void cpuGetMSR(uint32_t msr, uint32_t *lo, uint32_t *hi) {
    __asm__ __volatile__(
        "rdmsr"
        : "=a"(*lo), "=d"(*hi)
        : "c"(msr)
    );
}

static __inline void wrmsr(uint32_t msr, uint64_t val) {
    cpuSetMSR(msr, (uint32_t) val, val >> 0x20);
}

static __inline uint64_t rdmsr(uint32_t msr) {
    uint32_t eax, edx;
    cpuGetMSR(msr, &eax, &edx);
    return ((uint64_t) (edx ) << 32) | eax;
}




// outb and inb from https://www.osdev.org/howtos/2/

/* Input a byte from a port */
static __inline unsigned char inportb(unsigned int port)
{
    unsigned char ret;
    asm volatile ("inb %%dx,%%al":"=a" (ret):"d" (port));
    return ret;
}

/* Output a byte to a port */
/* July 6, 2001 added space between :: to make code compatible with gpp */

static __inline void outportb(unsigned int port,unsigned char value)
{
    asm volatile ("outb %%al,%%dx": :"d" (port), "a" (value));
}


static __inline uint32_t inportl(unsigned int port)
{
    uint32_t ret;
    __asm__ volatile ("inl %w1, %0"
                      : "=a"(ret)
                      : "Nd"(port));
    return ret;
}

static __inline void outportl(unsigned int port,uint32_t value)
{
    __asm__ volatile ("outl %0, %1"
                  :
                  : "a"(value), "Nd"(port));
}
#endif //ICARUS_KERNEL_HELPER_H
