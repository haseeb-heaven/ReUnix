; ReUnix project code; not part of original Research Unix V7.
BITS 32

section .multiboot
align 4
    dd 0x1BADB002
    dd 0x00000003
    dd -(0x1BADB002 + 0x00000003)

section .text
global _start
extern reunix_x86_main

_start:
    cli
    mov esp, stack_top
    push ebx
    call reunix_x86_main
.hang:
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
