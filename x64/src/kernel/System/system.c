//
// Created by cocon on 28.12.2026.
//

#include "kernel/System/system.h"
#include "kernel_helper.h"
#define OSFXSR 0x9
#define PAE 0x5
#define NXE 11
#define IA32_EFER 0xC0000080

void set_cpu_env() {
    // set cr4 to enable SSE instructions
    // idk where to move this
    uint64_t cr4 = read_cr4();
    cr4 |= (1 << PAE) | (1 << OSFXSR);
    write_cr4(cr4);

    uint64_t efer = rdmsr(IA32_EFER);
    wrmsr(IA32_EFER, efer | (1 << NXE));
}
