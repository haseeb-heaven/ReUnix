/* ReUnix project code; not part of original Research Unix V7. */
ENTRY(_start)

SECTIONS
{
    . = 1M;
    .text : ALIGN(4K)
    {
        *(.multiboot)
        *(.text*)
    }
    .rodata : ALIGN(4K)
    {
        *(.rodata*)
    }
    .data : ALIGN(4K)
    {
        *(.data*)
    }
    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss*)
    }
}
