//
// Created by cocon on 24.10.2026.
//

#ifndef ICARUS_CORE_LOCAL_STORAGE_H
#define ICARUS_CORE_LOCAL_STORAGE_H
#include <stdint.h>
#include "kernel/Processes/thread.h"

typedef struct LOCAL_CORE_KERNEL_INFORMATION_TABLE {
     uint64_t selfPointer;        // offset 0: address of this structure itself
     uint64_t kernelStackTop;     // offset 8
     uint64_t savedUserStack;     // offset 16
     tcb_t *  current_thread;
     uint64_t scratchSpace;       // offset 32
}lcore_ktable_t;

static_assert(offsetof(lcore_ktable_t, savedUserStack) == 0x10);
static_assert(offsetof(lcore_ktable_t, kernelStackTop) == 0x8);
static_assert(offsetof(lcore_ktable_t, scratchSpace) == 0x20);


#endif //ICARUS_CORE_LOCAL_STORAGE_H
