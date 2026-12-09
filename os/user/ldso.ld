/* ReUnix project code; not part of original Research Unix V7. */
ENTRY(_start_ld)
SECTIONS
{
    . = 0x00401000;
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    _end = .;
}
