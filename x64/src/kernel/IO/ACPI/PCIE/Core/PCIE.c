//
// Created by cocon on 06.10.2026.
//

#include "kernel/IO/ACPI/PCIE/PCIE.h"

#include "BAR.h"
#include "kernel/IO/ACPI/ACPI_helpers.h"
#include "kernel/IO/ACPI/ACPI.h"
#include "kernel/Memory/MMIO.h"
#include "kernel/util/shellio.h"
#include "kernel_helper.h"
#include "../../../../System/MRT.h"
#include "kernel/Memory/alloc.h"
#include "kernel/Memory/memory_mapping.h"

pcie_dev_list_t * PCIE_DEVICES;


uint32_t get_fn_count() {
        //TODO: impl old

        uint32_t fn_count = 0;

        // modern route
        for (int i = 0; i < MAX_MCFG_ENTRIES; ++i) {
            const struct ACPI_MCFG* mcfg = mrt_get_mcfg();
            if (mcfg->conf_space_addrs[i].conf_base_addr == 0)
                continue;

            const ECAM *ecam =  &mcfg->conf_space_addrs[i];
            uint64_t base =  ecam->conf_base_addr;
            uint64_t start_bus = ecam->start_pci;
            //Iprintf("entering at MCFG[%i]; (%x) & (%x)\n", i, ecam->start_pci, ecam->end_pci);

            for (int bus = ecam->start_pci; bus < ecam->end_pci + 1; ++bus) {
                for (int dev_n = 0; dev_n < 32; ++dev_n) {
                    // get the start addr of the device block
                    volatile phys_addr_t dev_phys = (phys_addr_t)  ecam_addr(base, start_bus, bus, dev_n, 0, 0);
                    volatile pci_hdr_common_t * dev = (pci_hdr_common_t *) map_mmio(dev_phys, DEFAULT_PAGE_SIZE, PT_CACHE_DISABLED | PT_WRITEABLE);

                    uint16_t vendor = dev->vendor_id;
                    if (vendor == 0xFFFF)
                        continue;       // no device here


                    uint8_t header = dev->header_type;
                    uint8_t functions = (header & 0x80) ? 8 : 1;        // bit 7 is multifunction bit


                    for (int fn = 0; fn < functions; ++fn) {
                        //Iprintf("fn %i at b = %i d = %i\n", fn, bus, dev_n);
                        dev_phys = (phys_addr_t)  ecam_addr(base, start_bus, bus, dev_n, fn, 0);
                        dev = (pci_hdr_common_t *) map_mmio(dev_phys, DEFAULT_PAGE_SIZE, PT_CACHE_DISABLED | PT_WRITEABLE);
                        vendor = dev->vendor_id;
                        if (vendor == 0xFFFF)
                            continue;       // no device here

                        ++fn_count;
                    }
                }
            }
        }
        return fn_count;
}

int decode_bar(pci_dev_t *conf_dev, volatile uint32_t * active_bar, int bar) {
    uint64_t addr = decode_phys_BAR(active_bar);
    if (addr == FRAME_ALLOC_FAILED)
        return bar;

    // conf_dev->bar[bar].prefetchable = active_bar[0];
    active_bar[0] = 0xFFFFFFFF;
    conf_dev->bars[(bar)].prefetchable =  (active_bar[0] >> BAR_PREFETCH_BIT) & 0x1;
    conf_dev->bars[(bar)].is_io = active_bar[0] & 0x1;
    conf_dev->bars[(bar)].is_64bit = true;
    uint64_t size = 0;

    // write all 1's to upper addr of BAR
    // the register now contains the size after masking non addr bits
    if (bar_is_64bit(active_bar)) {
        active_bar[1] = 0xFFFFFFFF;

        size = get_BAR_size(active_bar);
        encode_phys_BAR(active_bar, addr);
        // increment bar by again bc 64 bit uses two
        ++bar;
        goto allocate;
    }

    conf_dev->bars[(bar)].is_64bit = false;
    size = get_BAR_size(active_bar);
    active_bar[0] = addr;

allocate:
    conf_dev->bars[(bar)].base = addr;
    conf_dev->bars[(bar)].size = size;
    map_mmio(addr, size, PT_WRITEABLE | PT_CACHE_DISABLED);
    return bar;
}

void bruteforce_bus(uint32_t *ptr, ECAM *ecam, uint64_t base, uint64_t start_bus) {
    for (int bus = ecam->start_pci; bus < ecam->end_pci + 1; ++bus) {
        for (int dev_n = 0; dev_n < 32; ++dev_n) {
            //Iprintf("dev: %x\n", dev_n);
            // get the start addr of the device block
            volatile phys_addr_t dev_phys = (phys_addr_t)  ecam_addr(base, start_bus, bus, dev_n, 0, 0);
            volatile pci_hdr_common_t * dev = (pci_hdr_common_t *) map_mmio(dev_phys, DEFAULT_PAGE_SIZE, PT_CACHE_DISABLED | PT_WRITEABLE);

            uint16_t vendor = dev->vendor_id;
            if (vendor == 0xFFFF)
                continue;       // no device here


            uint8_t header = dev->header_type;
            uint8_t functions = (header & 0x80) ? 8 : 1;        // bit 7 is multifunction bit
            uint8_t type = header & 0x7F;

            for (int fn = 0; fn < functions; fn++) {
                //Iprintf("fn %i at b = %i d = %i\n", fn, bus, dev_n);
                dev_phys = (phys_addr_t)  ecam_addr(base, start_bus, bus, dev_n, fn, 0);
                dev = (pci_hdr_common_t *) map_mmio(dev_phys, DEFAULT_PAGE_SIZE, PT_CACHE_DISABLED | PT_WRITEABLE);
                vendor = dev->vendor_id;
                if (vendor == 0xFFFF)
                    continue;       // no device here

                pci_dev_t * conf_dev = &PCIE_DEVICES->devices[(*ptr)++];
                conf_dev->bus = bus;
                conf_dev->dev = dev_n;
                conf_dev->fn = fn;
                conf_dev->vendor_id = vendor;
                conf_dev->device_id = dev->device_id;
                conf_dev->subclass = dev->subclass;
                conf_dev->class_code = dev->class_code;
                conf_dev->prog_if = dev->prog_if;
                conf_dev->revision = dev->revision_id;
                conf_dev->header_type = type;
                conf_dev->cfg = ecam_addr(base, start_bus, bus, dev_n, fn, 0);
                conf_dev->cap_ptr = 0;


                if (type == 0) {
                    volatile pci_hdr0_t * endpoint = (volatile pci_hdr0_t *) dev;
                    conf_dev->cap_ptr = endpoint->cap_ptr;
                    for (int bar = 0; bar < 6; ++bar) {
                        bar = decode_bar(conf_dev, &endpoint->bar[bar], bar);
                    }
                }else {
                    volatile pci_hdr1_t * bridge = (pci_hdr1_t *) dev;
                    for (int bar = 0; bar < 2; ++bar) {
                        bar = decode_bar(conf_dev, &bridge->bar[bar], bar);
                    }
                }
            }
        }
    }
}

/**
 * discovers the endpoints on the PCI/PCIE bus
 * using either the MCFG table from ACPI or the legacy IO Ports
 */
int discoverPCIE() {
    const struct ACPI_MCFG* mcfg = mrt_get_mcfg();
    Iprintf("discovering PCIE: (%x)\n", &mcfg);

    uint32_t f_count = get_fn_count();
    PCIE_DEVICES = Imalloc(sizeof(pcie_dev_list_t) + sizeof(pci_dev_t) * f_count);
    PCIE_DEVICES->dev_count = f_count;

    // no MCFG table found, so read w/ the old regs
    if (mcfg->h.Signature[0] == '\0') {
        Iprintf("reading via legacy IO ports\n");
        return -1;
    }


    /*
     * Source for PCIE config space: https://support.microchip.com/s/article/What-is-PCIe-Config-Space
     */
    // brute force w/ ecam firmware / bios should've alr defined all
    uint32_t ptr = 0;
    for (int i = 0; i < MAX_MCFG_ENTRIES; ++i) {
        if (mcfg->conf_space_addrs[i].conf_base_addr == 0)
            continue;

        ECAM *ecam =  &mcfg->conf_space_addrs[i];
        uint64_t base =  ecam->conf_base_addr;
        uint64_t start_bus = ecam->start_pci;
        //Iprintf("entering at MCFG[%i]; (%x) & (%x)\n", i, ecam->start_pci, ecam->end_pci);

        bruteforce_bus(&ptr, ecam, base, start_bus);
    }

    return 0;
}