/* ReUnix project code; not part of original Research Unix V7. */
/* AT&T SVR4.2 (UnixWare 1.0) i386 ELF layout.  No PT_PHDR segment: the SVR4.2
   kernel rejects PT_PHDR without PT_INTERP (i386/uts/proc/obj/elf.c). */

ENTRY(start)

SECTIONS
{
    . = 0x08049000;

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
    .init_array : {
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
        KEEP(*(.init_array))
        KEEP(*(.ctors))
        __init_array_end = .;
    }

    . = ALIGN(16);
    .fini_array : {
        __fini_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*)))
        KEEP(*(.fini_array))
        __fini_array_end = .;
    }

    . = ALIGN(16);
    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(16);
        _end = .;
    }

    /DISCARD/ : {
        *(.note*)
        *(.gnu.version*)
    }
}
