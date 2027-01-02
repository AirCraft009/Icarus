//
// Created by cocon on 02.01.2027.
//

#ifndef ICARUS_NVME_H
#define ICARUS_NVME_H

// test for Drive here (if non-existent check "VMD" or "RAID/RST" in firmware)
#define NVMe_CLASS 0x1
#define NVMe_SUBCLASS 0x8
#define NVMe_PROGRAMMING_INT 0x2
#include "kernel/IO/ACPI/ACPI_helpers.h"

pci_dev_t * NVMe_find_controller();
#endif //ICARUS_NVME_H
