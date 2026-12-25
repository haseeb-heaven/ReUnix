/* ReUnix project code; not part of original Research Unix V7.
 * Linker script for the C11-modernized IA-32 V7/x86 kernel. */

ENTRY(_start)

SECTIONS
{
    . = 0x7fc00000;

    .text : {
        *mch.o(.text*)
        *mch.o(.rodata*)
        *mch.o(.data*)
        *(.text*)
        *(.rodata*)
    }

    . = ALIGN(4096);
    etext = .;

    .data : {
        *(.data*)
    }

    edata = .;

    .bss : {
        *(.bss*)
        *(COMMON)
    }

    . = ALIGN(4096);
    end = .;
}
