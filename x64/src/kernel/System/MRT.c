//
// Created by cocon on 02.01.2027.
//

#include "MRT.h"
//getter & setter generated w/ AI

static mrt_t master_record_table;

/* ACPI */

const struct ACPI_MCFG *mrt_get_mcfg(void)
{
    return &master_record_table.MCFG;
}

void mrt_set_mcfg(const struct ACPI_MCFG *mcfg)
{
    master_record_table.MCFG = *mcfg;
}

const struct FADT_TABLE *mrt_get_fadt(void)
{
    return &master_record_table.FADT;
}

void mrt_set_fadt(const struct FADT_TABLE *fadt)
{
    master_record_table.FADT = *fadt;
}

/* APIC */

const madt_info *mrt_get_apic_info(void)
{
    return &master_record_table.APIC_INFO;
}

void mrt_set_apic_info(const madt_info *apic_info)
{
    master_record_table.APIC_INFO = *apic_info;
}

ioapic_descriptor *mrt_get_ioapic_infos(void)
{
    return master_record_table.ioapic_infos;
}

void mrt_set_ioapic_infos(ioapic_descriptor *ioapic_infos)
{
    master_record_table.ioapic_infos = ioapic_infos;
}

void *mrt_get_lapic_addr(void)
{
    return master_record_table.LAPIC_ADDR;
}

void mrt_set_lapic_addr(void *lapic_addr)
{
    master_record_table.LAPIC_ADDR = lapic_addr;
}

uint32_t mrt_get_lapic_ticks_per_ms(void)
{
    return master_record_table.LAPIC_TICKS_PER_MS;
}

void mrt_set_lapic_ticks_per_ms(uint32_t lapic_ticks_per_ms)
{
    master_record_table.LAPIC_TICKS_PER_MS = lapic_ticks_per_ms;
}

/* TAR */

struct tar_header **mrt_get_tar_files(void)
{
    return master_record_table.tar_files;
}

void mrt_set_tar_files(struct tar_header **tar_files)
{
    master_record_table.tar_files = tar_files;
}

/* SYSINFO */

const void *mrt_get_kernel_stack_top(void)
{
    return master_record_table.KERNEL_STACK_TOP;
}

void mrt_set_kernel_stack_top(const void *kernel_stack_top)
{
    master_record_table.KERNEL_STACK_TOP = kernel_stack_top;
}

void *mrt_get_kernel_end(void)
{
    return master_record_table.kernel_end;
}

void mrt_set_kernel_end(void *kernel_end)
{
    master_record_table.kernel_end = kernel_end;
}

void *mrt_get_kernel_start(void)
{
    return master_record_table.kernel_start;
}

void mrt_set_kernel_start(void *kernel_start)
{
    master_record_table.kernel_start = kernel_start;
}

void *mrt_get_kernel_end_phys(void)
{
    return master_record_table.kernel_end_phys;
}

void mrt_set_kernel_end_phys(void *kernel_end_phys)
{
    master_record_table.kernel_end_phys = kernel_end_phys;
}

void *mrt_get_kernel_start_phys(void)
{
    return master_record_table.kernel_start_phys;
}

void mrt_set_kernel_start_phys(void *kernel_start_phys)
{
    master_record_table.kernel_start_phys = kernel_start_phys;
}

void *mrt_get_isr(uint8_t vector)
{
    return master_record_table.isr_table[vector];
}

void mrt_set_isr(uint8_t vector, void *handler)
{
    master_record_table.isr_table[vector] = handler;
}

lcore_ktable_t *mrt_get_ktable(void)
{
    return master_record_table.ktable;
}

void mrt_set_ktable(lcore_ktable_t *ktable)
{
    master_record_table.ktable = ktable;
}

uint64_t *mrt_get_gdt_descriptor(void)
{
    return master_record_table.gdt_descriptor;
}

void mrt_set_gdt_descriptor(uint64_t *gdt_descriptor)
{
    master_record_table.gdt_descriptor = gdt_descriptor;
}

/* PCIE */

pcie_dev_list_t *mrt_get_pcie_devices(void)
{
    return master_record_table.PCIE_DEVICES;
}

void mrt_set_pcie_devices(pcie_dev_list_t *pcie_devices)
{
    master_record_table.PCIE_DEVICES = pcie_devices;
}

/* PS2 */

const PS2_info_t *mrt_get_ps2_info(void)
{
    return &master_record_table.PS2_info;
}

void mrt_set_ps2_info(const PS2_info_t *ps2_info)
{
    master_record_table.PS2_info = *ps2_info;
}
