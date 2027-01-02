//
// Created by cocon on 02.01.2027.
//

#include "kernel/IO/ACPI/PCIE/NVMe/NVMe.h"

#include "kernel/IO/ACPI/PCIE/PCIE.h"

pci_dev_t * NVMe_find_controller() {
    for (uint32_t i = 0; i < PCIE_DEVICES->dev_count; ++i) {
        pci_dev_t * dev = &PCIE_DEVICES->devices[i];
        if (NVMe_CLASS != dev->class_code)
            continue;
        if (NVMe_SUBCLASS != dev->subclass)
            continue;
        if (NVMe_PROGRAMMING_INT != dev->prog_if)
            continue;

        return dev;
    }

    return NULL;
}
