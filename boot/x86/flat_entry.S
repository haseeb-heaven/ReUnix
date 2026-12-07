; ReUnix project code; not part of original Research Unix V7.
BITS 32
section .text.start
global flat_start
extern reunix_x86_main

flat_start:
    mov esp, 0x90000
    call reunix_x86_main
.hang:
    hlt
    jmp .hang
