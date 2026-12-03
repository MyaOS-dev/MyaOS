BITS 64
GLOBAL _start
EXTERN kernel_main
SECTION .text
_start:
    cli
    cld
    lea rsp, [rel stack_top]
    and rsp, -16
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang
SECTION .bss
align 16
stack_bottom:
    resb 65536
stack_top:
