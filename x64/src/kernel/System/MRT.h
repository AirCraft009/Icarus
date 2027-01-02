//
// Created by cocon on 02.01.2027.
//

#ifndef ICARUS_MRT_H
#define ICARUS_MRT_H
#include "kernel/interrupts/APIC.h"
#include "kernel/IO/ACPI/ACPI_helpers.h"
#include "kernel/IO/ACPI/MADT.h"
#include "kernel/IO/ACPI/PCIE/PCIE.h"
#include "kernel/IO/PS2/PS2_Controller.h"
#include "kernel/syscall/core_information_table.h"


/**
 * Master Record Table
 *
 * keeps record of all important system details
 * - ACPI
 * - (INITRAMFS) TAR
 * - General System Info
 * - PCIE
 * - PS2
 */
typedef struct MASTER_RECORD_TABLE {
    //ACPI
    struct ACPI_MCFG MCFG;
    struct FADT_TABLE FADT;
    // - // APIC
    madt_info APIC_INFO;
    ioapic_descriptor * ioapic_infos;
    void *LAPIC_ADDR;
    uint32_t LAPIC_TICKS_PER_MS;

    //TAR
    struct tar_header **tar_files;

    // SYSINFO
    const void * KERNEL_STACK_TOP;
    void * kernel_end;
    void * kernel_start;
    void * kernel_end_phys;
    void * kernel_start_phys;
    void *isr_table[256];
    lcore_ktable_t * ktable;
    uint64_t *gdt_descriptor;

    //PCIE
    pcie_dev_list_t * PCIE_DEVICES;
    //PS2
    PS2_info_t PS2_info;
} mrt_t;


//exports generated w/ AI
/* ACPI */
const struct ACPI_MCFG *mrt_get_mcfg(void);
void mrt_set_mcfg(const struct ACPI_MCFG *mcfg);
const struct FADT_TABLE *mrt_get_fadt(void);
void mrt_set_fadt(const struct FADT_TABLE *fadt);

/* APIC */
const madt_info *mrt_get_apic_info(void);
void mrt_set_apic_info(const madt_info *apic_info);
ioapic_descriptor *mrt_get_ioapic_infos(void);
void mrt_set_ioapic_infos(ioapic_descriptor *ioapic_infos);
void *mrt_get_lapic_addr(void);
void mrt_set_lapic_addr(void *lapic_addr);
uint32_t mrt_get_lapic_ticks_per_ms(void);
void mrt_set_lapic_ticks_per_ms(uint32_t lapic_ticks_per_ms);

/* TAR */
struct tar_header **mrt_get_tar_files(void);
void mrt_set_tar_files(struct tar_header **tar_files);

/* SYSINFO */
const void *mrt_get_kernel_stack_top(void);
void mrt_set_kernel_stack_top(const void *kernel_stack_top);
void *mrt_get_kernel_end(void);
void mrt_set_kernel_end(void *kernel_end);
void *mrt_get_kernel_start(void);
void mrt_set_kernel_start(void *kernel_start);
void *mrt_get_kernel_end_phys(void);
void mrt_set_kernel_end_phys(void *kernel_end_phys);
void *mrt_get_kernel_start_phys(void);
void mrt_set_kernel_start_phys(void *kernel_start_phys);
void *mrt_get_isr(uint8_t vector);
void mrt_set_isr(uint8_t vector, void *handler);
lcore_ktable_t *mrt_get_ktable(void);
void mrt_set_ktable(lcore_ktable_t *ktable);
uint64_t *mrt_get_gdt_descriptor(void);
void mrt_set_gdt_descriptor(uint64_t *gdt_descriptor);

/* PCIE */
pcie_dev_list_t *mrt_get_pcie_devices(void);
void mrt_set_pcie_devices(pcie_dev_list_t *pcie_devices);

/* PS2 */
const PS2_info_t *mrt_get_ps2_info(void);
void mrt_set_ps2_info(const PS2_info_t *ps2_info);

#endif //ICARUS_MRT_H
