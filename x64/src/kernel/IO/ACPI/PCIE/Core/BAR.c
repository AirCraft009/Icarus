//
// Created by cocon on 31.12.2026.
//

#include "../BAR.h"

uint64_t get_BAR_size(volatile uint32_t * bar) {
    uint32_t original_low = bar[0];

    if (original_low & 1) {
        return 0;
    }

    uint32_t bar_type = (original_low >> BAR_TYPE_BIT) & 0x3;
    if (bar_type != BAR_TYPE_32BIT && bar_type != BAR_TYPE_64BIT) {
        return 0;
    }

    bar[0] = 0xFFFFFFFF;
    uint32_t mask_low = bar[0] & BAR_FLAG_MASK;
    bar[0] = original_low;

    // all 1s by default, so the upper half inverts to 0 for 32-bit BARs
    uint32_t mask_high = 0xFFFFFFFF;
    if (bar_type == BAR_TYPE_64BIT) {
        uint32_t original_high = bar[1];
        bar[1] = 0xFFFFFFFF;
        mask_high = bar[1];
        bar[1] = original_high;
    }

    // unimplemented BAR
    if (mask_low == 0 && (bar_type == BAR_TYPE_32BIT || mask_high == 0)) {
        return 0;
    }

    uint64_t full_mask = (uint64_t) mask_high << 32 | mask_low;
    return ~full_mask + 1;
}

bool bar_is_64bit(volatile uint32_t *bar) {
    return (bar[0] >> BAR_TYPE_BIT) == BAR_TYPE_64BIT;
}

/**
 *
 * @return the physical addr of the BAR value
 */
uint64_t decode_phys_BAR(volatile uint32_t * bar) {
    uint32_t bar_l = bar[0];

    if (bar_l & 1) {
        // old legacy IO BAR (invalid for now)
        return FRAME_ALLOC_FAILED;
    }

    uint32_t bar_type = (bar_l >> BAR_TYPE_BIT) & 0x3;
    if (bar_type == BAR_TYPE_LEGACY) {
        //not used in this OS bc idk what it does
        return FRAME_ALLOC_FAILED;
    }

    if (bar_type == BAR_TYPE_32BIT) {
        return bar_l & BAR_FLAG_MASK;
    }

    if (bar_type != BAR_TYPE_64BIT) {
        return FRAME_ALLOC_FAILED;
    }

    uint32_t bar_h = bar[1];
    return (uint64_t) bar_h << 32 | (bar_l & BAR_FLAG_MASK);
}

void encode_phys_BAR(volatile uint32_t * bar, uint64_t bar_val) {
    // assume this is a 64 bit value bc why else would you use this method???

    bar[0] = bar_val & 0xFFFFFFFF;
    bar[1] = bar_val >> 32;
}
