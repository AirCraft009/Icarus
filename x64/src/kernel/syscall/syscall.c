//
// Created by cocon on 23.10.2026.
//

#include "syscall.h"

#include "kernel_helper.h"
#include "syscalls_definitions.h"
#include "kernel/Datapoints/Datapoint.h"
#include "kernel/Memory/alloc.h"
#include "kernel/Memory/memory_mapping.h"
#include "kernel/Memory/paging.h"
#include "kernel/Processes/Scheduling/scheduler.h"
#include "kernel/syscall/core_information_table.h"
#include "kernel/util/shellio.h"


extern void syscall_entry(void);
static lcore_ktable_t * ktable;
int syscall_check_init();

/**
 * initialises syscalls and the nec MSR regs for one core
 */
int syscall_init() {
    //read and patch instead of directly writing EFER.SCE as it can lead to an invalid 
    uint64_t efer = rdmsr(MSR_EFER);
     efer |= EFER_SCE;                  // EFER.SCE
    wrmsr(MSR_EFER, efer);

    // [47:32] AND 0xFFFC is the cs selector for kernel space
    // [47:32] + 0x8 is the cs selector for kernel space
    // ([63:48] + 0x8) or 3 is ss user space
    // ([63:48] + 0x10) or 3 is cs user space
    wrmsr(MSR_STAR, STAR_VALUE);     // cs selector = 0x8; ss = 0x10;
    wrmsr(MSR_LSTAR, (uint64_t) syscall_entry);                                  // entry point for the syscall
    wrmsr(MSR_FMASK, SYSCALL_RFLAGS_MASK);  // TF (0x100) | IF (0x200) | DF (0x400)    disable IF flags so that syscall isn't interrupted
    wrmsr(MSR_GSBASE, INITIAL_USER_GS_BASE);                                 // GSBASE for the usr can be 0 on init per core

    //KERNEL GSBASE
    // has scratch space & holds kernel rsp and usr rsp on syscall
    ktable = Imalloc(sizeof(lcore_ktable_t));
    ktable->selfPointer = (uint64_t)ktable;
    ktable->kernelStackTop = ALIGN_DOWN(SYSCALL_STACK, KERNEL_STACK_ALIGNMENT);
    wrmsr(MSR_KernelGSBase, ktable->selfPointer);
    asm volatile ("swapgs");
    return 0;
}

/**
 * writes data at 'buf' with length 'len' to a data_consumer 'output_id'
 */
uint64_t syscall_write(int data_id, uint8_t *buf, uint64_t len) {
    //return 0;
    // for now js write to console and ignore the output_id
    lcore_ktable_t * gs = (lcore_ktable_t *) read_gs();
    data_table_write_descriptor(gs->current_thread->data_table, data_id, buf, len, 0);
    return 0;
}

/**
 * read data into 'buf' with length 'len' to a data_consumer 'output_id'
 */
uint64_t syscall_read(uint64_t data_id, uint8_t *buf, uint64_t len) {
    // for now js write to console and ignore the output_id
    lcore_ktable_t * gs = (lcore_ktable_t *) read_gs();
    struct DATAPOINT_DESCRIPTOR entry = gs->current_thread->data_table->datapoint_ids[data_id];
    datapoint_read(entry.datapoint_id, buf, len, entry.offset);
    return 0;
}

uint64_t syscall_get_pid() {
    lcore_ktable_t * gs = (lcore_ktable_t *) read_gs();
    return gs->current_thread->pid;
}

uint64_t syscall_exit_thread() {
    return 0;
}

uint64_t syscall_exit_process() {
    lcore_ktable_t * gs = (lcore_ktable_t *) read_gs();
    process_exit(gs->current_thread->pid);
    return 0;
}
uint64_t syscall_fexit_process() {
    lcore_ktable_t * gs = (lcore_ktable_t *) read_gs();
    process_fexit(gs->current_thread->pid);
    return 0;
}

uint64_t syscall_kill(uint64_t pid, uint64_t sig) {
    if (pid == 0)
        return 0;

    //TODO: actual kill signal.
    return process_fexit(pid);
}

uint64_t syscall_fork(uint64_t number, uint64_t first, uint64_t second,uint64_t third, uint64_t fourth, uint64_t fifth) {
    switch (number) {
        case SYS_WRITE:
            return syscall_write((int) first, (uint8_t *) second, third);
        case SYS_READ:
            return syscall_read(first, (uint8_t *) second, third);
        case SYS_EXIT_THREAD:
            return syscall_exit_thread();
        case SYS_EXIT_PROCESS:
            return syscall_fexit_process();
        case SYS_EXIT:
            return syscall_exit_process();
        case SYS_GET_PID:
            return syscall_get_pid();
        case SYS_KILL:
            return syscall_kill(first, second);
        case SYS_EMPTY:
            return 0;
        default:
            return 0x900;
    }
}

uint64_t syscall_handler(uint64_t number, uint64_t first, uint64_t second,uint64_t third, uint64_t fourth, uint64_t fifth) {
    if (syscall_check_init() != 0)
        return 0;

    __asm__ volatile ("sti");
    uint64_t res = syscall_fork(number, first, second, third, fourth, fifth);
    return res;
}

int syscall_check_init() {
    //TODO: impl per core init stack that get's replaced w/ thread specific
    page_map_l4_entry * pml4 = (page_map_l4_entry *) KERNEL_PHYS_TO_VIRT(read_cr3());
    if
    (
        !is_mapped
        (
            pml4,
            SYSCALL_STACK_BOTTOM       // check if the syscall stack unique to each process is set up.
        )
    ){
        // page one less bc 1 page is paged per process anyways
        struct_page_t * pt = ialloc_frames(SYSCALL_STACK_PAGE_COUNT, SYSCALL_STACK_PAGE_SIZE-1);
        if (pt == (void *) FRAME_ALLOC_FAILED)
            return -1;

        for (int i = 1; i <= pt->page_count; i++) {
            uint64_t stack_addr = (SYSCALL_STACK - i * PAGE_TYPE_TO_SIZE(SYSCALL_STACK_PAGE_SIZE));
            page_in
            (
                pml4,
                (void *) ALIGN_DOWN(stack_addr, PAGE_TYPE_TO_SIZE(SYSCALL_STACK_PAGE_SIZE)),
                (void *) pt->page_addr[i],
                PAGE_TYPE_TO_SIZE(SYSCALL_STACK_PAGE_SIZE),
                PT_WRITEABLE
            );
        }
    }
    return 0;
}