/* ReUnix project code; not part of original Research Unix V7. */
ENTRY(flat_start)
SECTIONS
{
    . = 0x10000;
    .text : { *(.text.start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(COMMON) *(.bss*) }
}
