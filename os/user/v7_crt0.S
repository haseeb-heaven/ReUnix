/* ReUnix project code; not part of original Research Unix V7. */

.text
.globl start
.globl environ
.extern main
.extern v7_exit

start:
    cld
    mov (%esp), %ecx            /* argc */
    lea 4(%esp), %ebx           /* argv */
    lea 4(%ebx, %ecx, 4), %eax  /* envp */
    mov %eax, environ
    push %eax
    push %ebx
    push %ecx
    call main
    add $12, %esp
    push %eax
    call v7_exit
    hlt

.comm environ, 4, 4
