/* ReUnix project code; not part of original Research Unix V7. */
/* Test-only V7 syscall stubs that the base runtime does not wrap. */

.text
.globl t_signal
.globl t_alarm
.globl t_pause
.globl t_getppid

.macro T_SYSCALL name, num
.globl \name
\name:
    mov $\num, %eax
    int $0x30
    jc cerror
    ret
.endm

T_SYSCALL t_signal, 48
T_SYSCALL t_alarm, 27
T_SYSCALL t_pause, 29

/* getpid(20) returns pid in eax and ppid in edx. */
t_getppid:
    mov $20, %eax
    int $0x30
    mov %edx, %eax
    ret
