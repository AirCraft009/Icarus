//
// Created by cocon on 06.10.2026.
//

#ifndef ICARUS_PCIE_H
#define ICARUS_PCIE_H
#pragma once
#include "../ACPI_helpers.h"

typedef struct PCIE_DEV_LIST {
    uint32_t dev_count;
    pci_dev_t devices[];
}pcie_dev_list_t;

extern pcie_dev_list_t * PCIE_DEVICES;

int discoverPCIE();

#endif //ICARUS_PCIE_H
