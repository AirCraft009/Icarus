//
// Created by cocon on 06.10.2026.
//

#include "../../../../include/kernel/Memory/ACPI/PCIE.h"

#include "BAR.h"
#include "kernel/Memory/DMA/ACPI_helpers.h"
#include "../../../../include/kernel/Memory/ACPI/ACPI.h"
#include "../../../../include/kernel/Memory/MMIO.h"
#include "kernel/util/shellio.h"
#include "kernel_helper.h"
#include "kernel/Memory/alloc.h"
#include "kernel/Memory/memory_mapping.h"

pcie_dev_list_t * PCIE_DEVICES;


uint32_t get_fn_count() {
        //TODO: impl old

        uint32_t fn_count = 0;

        // modern route
        for (int i = 0; i < MAX_MCFG_ENTRIES; ++i) {
            if (MCFG.conf_space_addrs[i].conf_base_addr == 0)
                continue;

            ECAM *ecam =  &MCFG.conf_space_addrs[i];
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

/**
 * discovers the endpoints on the PCI/PCIE bus
 * using either the MCFG table from ACPI or the legacy IO Ports
 */
int discoverPCIE() {
    Iprintf("discovering PCIE: (%x)\n", &MCFG);

    uint32_t fn = get_fn_count();
    PCIE_DEVICES = Imalloc(sizeof(pcie_dev_list_t) + sizeof(pci_dev_t) * fn);
    PCIE_DEVICES->dev_count = fn;

    // no MCFG table found, so read w/ the old regs
    if (MCFG.h.Signature[0] == '\0') {
        Iprintf("reading via legacy IO ports\n");
        return -1;
    }


    /*
     * Source for PCIE config space: https://support.microchip.com/s/article/What-is-PCIe-Config-Space
     */
    // brute force w/ ecam firmware / bios should've alr defined all
    uint32_t ptr = 0;
    for (int i = 0; i < MAX_MCFG_ENTRIES; ++i) {
        if (MCFG.conf_space_addrs[i].conf_base_addr == 0)
            continue;

        ECAM *ecam =  &MCFG.conf_space_addrs[i];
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
                    uint8_t type = header & 0x3;
                    vendor = dev->vendor_id;
                    if (vendor == 0xFFFF)
                        continue;       // no device here

                    pci_dev_t * conf_dev = &PCIE_DEVICES->devices[ptr];
                    conf_dev->bus = bus;
                    conf_dev->dev = dev_n;
                    conf_dev->fn = functions;
                    conf_dev->vendor_id = vendor;
                    conf_dev->device_id = dev->vendor_id;
                    conf_dev->subclass = dev->subclass;
                    conf_dev->header_type = type;


                    if (type == 0) {
                        volatile pci_hdr0_t * endpoint = (volatile pci_hdr0_t *) dev;
                        int bar_c = 0;

                        for (int bar = 0; bar < 6; ++bar) {
                            int bar_is_valid = 0;
                            volatile uint32_t * active_bar = &endpoint->bar[bar];
                            uint64_t addr = decode_phys_BAR(active_bar);
                            if (addr == FRAME_ALLOC_FAILED)
                                continue;

                            // conf_dev->bar[bar].prefetchable = active_bar[0];
                            active_bar[0] = 0xFFFFFFFF;
                            conf_dev->bar[bar_c].prefetchable =  (active_bar[0] >> BAR_PREFETCH_BIT) & 0x1;
                            conf_dev->bar[bar_c].is_io = active_bar[0] & 0x1;
                            conf_dev->bar[bar_c].is_64bit = true;

                            // write all 1's to upper addr of BAR
                            // the register now contains the size after masking non addr bits
                            if (bar_is_64bit(active_bar)) {
                                active_bar[1] = 0xFFFFFFFF;

                                uint64_t size = get_BAR_size(active_bar);
                                if (size != 0) {
                                    bar_is_valid = 1;
                                    //Iprintf("found PCI bar 64bit (%x)[%x] -> bus: (%x) dev: (%x) id: {%x}\n", bar, size, bus, dev_n, dev->device_id);
                                }
                                encode_phys_BAR(active_bar, addr);
                                // increment bar by again bc 64 bit uses two
                                ++bar;
                                goto allocate;
                            }

                            conf_dev->bar[bar_c].is_64bit = false;
                            uint32_t size = get_BAR_size(active_bar);
                            if (size != 0) {
                                bar_is_valid = 1;
                                //Iprintf("Active ptr: %x, Active Bar: %x\n", active_bar, active_bar[0]);
                                //Iprintf("found PCI bar 32bit (%x)[%x] -> bus: (%x) dev: (%x) id: {%x}\n", addr, size, bus, dev_n, dev->device_id);

                            }
                            active_bar[0] = addr;
                            allocate:
                                conf_dev->bar[bar_c].base = addr;
                                conf_dev->bar[bar_c].size = size;
                                map_mmio(addr, size, PT_WRITEABLE | PT_CACHE_DISABLED);
                                bar_c += bar_is_valid;
                        }
                    }else {
                        Iprintf("config of Bridge-dev\n");
                    }
                }
            }
        }
    }

    return 0;
}