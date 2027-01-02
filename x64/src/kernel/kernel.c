#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "kernel_helper.h"
#include "page_definitions.h"
#include "kernel/IO/ACPI/PCIE/NVMe/NVMe.h"
#include "kernel/GDT/gdt.h"
#include "kernel/interrupts/APIC.h"
#include "kernel/interrupts/IDT.h"
#include "kernel/util/shellio.h"
#include "kernel/Memory/memory_mapping.h"
#include "kernel/Datapoints/Datapoint.h"
#include "kernel/Datapoints/datapoint_registry.h"
#include "kernel/IO/PS2/PS2_Controller.h"
#include "kernel/IO/PS2/PS2_Keyboard.h"
#include "kernel/util/multiboot2.h"
#include "kernel/util/cpuid_helpers.h"
#include "kernel/Memory/alloc.h"
#include "kernel/Memory/paging.h"
#include "kernel/IO/ACPI/PCIE/PCIE.h"
#include "kernel/Processes/Process.h"
#include "kernel/System/system.h"
#include "kernel/util/Files/elf.h"
#include "kernel/util/Files/tar.h"
#include "syscall/syscall.h"
#include "System/MRT.h"

extern uint64_t *gdt_descriptor;


static page_map_l4_entry Kernel_PML4_TABLE[512] __attribute__((aligned(4096))) = {0};
static alloc_t * allocator;
static cpuid_info CPUID_TABLE = {0};

static const uint8_t color_vga[] = {
    0xB8, 0x11, 0x11, 0x11, 0x11,  // mov eax, 0x0720      (one cell: ' ' + attribute 0x07)
    0xFC,                          // cld
    0xBF, 0x00, 0x80, 0x0B, 0x00,  // mov edi, 0xB8000     (top-left cell)
    0x66, 0xAB,                    // stosw                (store AX, one 16-bit cell, no rep)
    0xEB, 0xF6                     // jmp -10 (back to cld, repeats forever)
};

//235372403 = 256809072
void kmain(uint32_t magic, struct multiboot_info *mboot) {
    //TODO: IMPLEMENT A PER CORE STACK INSTEAD OF GLOBAL
    cursor *cur = shellio_init("ICARUS\n");

    // initialize the Interrupt Descriptor table
    idt_init();

    memset(&Kernel_PML4_TABLE[0], 0, sizeof(Kernel_PML4_TABLE));

    //parse the struct given to use from the multiboot2 header
    //init the bitmap for free memory
    paging_init();
    if (handle_multiboot2(magic, mboot, &Kernel_PML4_TABLE[0]) != 0) {
        Iprintf("init_multiboot2 failed, error while parsing mulitboot2 struct\n");
        __asm__ volatile ("cli; hlt"); // Completely hangs the computer
    };
    // call lgdt from high addr again (addr: 0x1088FD)
    gdt_init();

    write_cr3((uint64_t) KERNEL_VIRT_TO_PHYS(&Kernel_PML4_TABLE[0]));
    allocator = alloc_init(DEFAULT_PAGE_SIZE * 510, (void *) KERNEL_HEAP_ADDR);
    handle_ACPI();
    parse_tar_module();

    init_cpuid(&CPUID_TABLE);
    if (!CHECK_CPUID_FEAT(CPUID_TABLE.features, CPUID_FEAT_EDX_MSR)) {
        Iprintf("MSR not supported: ICARUS cannot run\n");
        __asm__ volatile ("cli; hlt"); // Completely hangs the computer
    }


    if (syscall_init() != 0) {
        Iprintf("Syscalls can't be executed! !!!halting!!!\n");
        __asm__ volatile ("cli; hlt"); // Completely hangs the computer
    }
    enable_apic();
    enable_io_apics();

    Datapoint_init();
    if (ps2_controller_init() != 0)
        Iprintf("The PS2 Controller doesn't work\n");

    set_cpu_env();

    Iprintf("Ticks per Ms: (%i)\n", mrt_get_lapic_ticks_per_ms());
    page_in(Kernel_PML4_TABLE, (void *)0xB8000, (void *)0xB8000, DEFAULT_PAGE_SIZE, PT_WRITEABLE | 1 <<PT_USER_ACCESS_SHIFT);


    char * data = (void *) files[0] + 512;
    char * data1 = (void *) files[1] + 512;
    Iprintf("%s\n", files[0]->filename);
    pcb_t * a = load_init_elf((elf_header_t *) data1, 0, false, 10);
    pcb_t * b =  load_elf((elf_header_t *) data, 0, false, 109);

    create_vga_point();
    keyboard_ps2_init();
    //
    // Iprintf("%x PCIE devices: \n", PCIE_DEVICES->dev_count);
    // for (int i = 0; i < PCIE_DEVICES->dev_count; i++) {
    //     pci_dev_t *dev = &PCIE_DEVICES->devices[i];
    //     Iprintf("vendor: (%x), device(%x), bridge: (%b), (%i/%i/%i)\n",
    //         dev->vendor_id,
    //         dev->device_id,
    //         dev->header_type,
    //         dev->bus,
    //         dev->dev,
    //         dev->fn
    //     );
    // }

    //Iprintf("Keyboard initialized\n");

    //TODO: hide behind more storage abstraction
    pci_dev_t * dev = NVMe_find_controller();
    if (dev == NULL) {
        Iprintf("No NVMe controller found\n");
        __asm__ volatile ("cli; hlt");
    }
    Iprintf("NVMe controller: %i/%i/%i",
        dev->bus,
        dev->dev,
        dev->fn
    );


    __asm__ volatile ("sti");
    //scheduler_start(30);

    //TODO: build a table to hold all important subtables and system_statistics
    while (1)
        ;
}
