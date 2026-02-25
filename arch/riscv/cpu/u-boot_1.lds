OUTPUT_ARCH("riscv")
ENTRY(_start)

SECTIONS
{
    . = 0x90200000;
    . = ALIGN(4);
    
    __image_copy_start = .;

    .text : {
        arch/riscv/cpu/start.o (.text)
        *(.text .text.*)
    }

    .rodata : {
        *(SORT_BY_ALIGNMENT(SORT_BY_NAME(.rodata*)))
    }

    .data : {
        __data_start = .;
        *(.data .data.*)
        . = ALIGN(8);
        __data_end = .;
        __global_pointer$ = . + 0x800;
    }

    /* Discard ALL dynamic/relocation sections */
    /DISCARD/ : {
        *(.got*)
        *(.rela*)
        *(.dynsym*)
        *(.dyn*)
        *(.plt*)
    }

    __u_boot_list : {
        KEEP(*(SORT(__u_boot_list*)));
    }

    __image_copy_end = .;

    _end = .;
    __bss_start = .;

    .bss : {
        *(.bss .bss.*)
        . = ALIGN(8);
        __bss_end = .;
    }
}
