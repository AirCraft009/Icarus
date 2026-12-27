.section .text
.global _start
_start:
    xorl %ebp, %ebp          # mark the outermost stack frame
    movq (%rsp), %rdi        # argc, if your kernel places it on the stack
    leaq 8(%rsp), %rsi       # argv
    andq $-16, %rsp          # align the stack to 16 bytes
    call main
    movl %eax, %edi          # main's return value becomes the exit code
    call exit