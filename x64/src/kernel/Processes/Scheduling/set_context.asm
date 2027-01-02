global _switch_threads
extern KERNEL_STACK_TOP
page_table_offset equ 184
swapgs_flag_offset equ 192


_switch_threads:

    ; set_registers
    ;
    ; rdi has the ptr to the register struct
    ; layout:
    ;
    ;   starts: 0 bytes
    ;   uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    ;   : 64 bytes
    ;   uint64_t rdi, rsi, rbp, rbx, rdx, rcx, rax;
    ;
    ;   : 120 bytes
    ;   uint64_t rip
    ;   uint64_t cs
    ;   uint64_t rflags
    ;   uint64_t rsp
    ;   uint64_t ss
    ;   : 160 bytes
    ;
    ; : 184 bytes
    ; uint64_t page_table (phys addr)
    ;
    ; : 232 bytes
    ;  bool swapgs

    ; switch the page-table this means iretq is being built on the returning stack

    mov r15, qword [rdi + page_table_offset]
    mov cr3, r15

    mov rsp, qword [rdi + 144]       ; kernel thread: build below its saved rsp
    test byte [rdi + 128], 3         ; returning to ring 3?
    jz .stack_ready
    mov rsp, qword [KERNEL_STACK_TOP]        ; user thread: never use the user stack here
    .stack_ready:

    push qword [rdi + 152]       ; ss
    push qword [rdi + 144]       ; rsp
    push qword [rdi + 136]       ; rflags (IF must be set for user threads)
    push qword [rdi + 128]       ; cs
    push qword [rdi + 120]       ; rip

    cmp byte [rdi + swapgs_flag_offset], 1
    jne .swapgs_end
    swapgs              ; ffffffff8010dab7

    .swapgs_end:

    ; set registers to the values of the last execution
    mov r15, qword [rdi + 0]
    mov r14, qword [rdi + 8]
    mov r13, qword [rdi + 16]
    mov r12, qword [rdi + 24]
    mov r11, qword [rdi + 32]
    mov r10, qword [rdi + 40]
    mov r9,  qword [rdi + 48]
    mov r8,  qword [rdi + 56]
    mov rsi, qword [rdi + 72]
    mov rbp, qword [rdi + 80]
    mov rbx, qword [rdi + 88]
    mov rdx, qword [rdi + 96]
    mov rcx, qword [rdi + 104]
    mov rax, qword [rdi + 112]
    mov rdi, qword [rdi + 64]           ; restore rdi last, this destroys the ptr to the struct

    iretq