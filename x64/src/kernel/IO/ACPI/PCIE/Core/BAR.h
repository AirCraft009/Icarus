//
// Created by cocon on 31.12.2026.
//

#ifndef ICARUS_BAR_H
#define ICARUS_BAR_H
#include "kernel/Memory/PMM/mem_map.h"
#include <stdint.h>


// ALL THE BARs https://vlsitrainers.com/pcie-base-address-registers-bars/
#define BAR_TYPE_BIT 1
#define BAR_PREFETCH_BIT 2

#define BAR_TYPE_32BIT 0
#define BAR_TYPE_LEGACY 1
#define BAR_TYPE_64BIT 2

#define BAR_FLAG_MASK 0xFFFFFFF0

uint64_t get_BAR_size(volatile uint32_t * bar);
bool bar_is_64bit(volatile uint32_t *bar);
uint64_t decode_phys_BAR(volatile uint32_t * bar);
void encode_phys_BAR(volatile uint32_t * bar, uint64_t bar_val);


#endif //ICARUS_BAR_H
