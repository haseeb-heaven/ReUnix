/* ReUnix project code; not part of original Research Unix V7. */

ENTRY(start)

SECTIONS
{
    . = 0x00000000;

    .text : {
        *(.text*)
    }

    . = ALIGN(16);
    .rodata : {
        *(.rodata*)
    }

    . = ALIGN(16);
    .data : {
        *(.data*)
    }

    . = ALIGN(16);
    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(16);
        _end = .;
    }
}
