/* ReUnix project code; not part of original Research Unix V7. */

.text
.globl _start_ld
_start_ld:
    mov %esp, %ebx
    push %ebx
    call ld_bootstrap
    add $4, %esp
    mov %ebx, %esp
    jmp *%eax
