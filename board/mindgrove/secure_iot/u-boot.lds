/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (C) 2026
 * Written by Biancaa Ramesh <biancaa2210329@ssn.edu.in>
 * To deal with static compiling of u-boot with No PIC support.
 * Allocated data section and dedicated global_pointer address region.
 * No relocation support till now in SecureIoT production.
 */

OUTPUT_ARCH("riscv")
ENTRY(_start)

SECTIONS
{   
    . = 0x90200000; 
	/* Set the location counter to your CONFIG_TEXT_BASE (0x90200000) */
	. = ALIGN(4);
	__image_copy_start = .;
	.text : {
		arch/riscv/cpu/start.o	(.text)
		*(.text*)
	}

	/* This needs to come before *(.text*) */
	.efi_runtime : {
		__efi_runtime_start = .;
		*(.text.efi_runtime*)
		*(.rodata.efi_runtime*)
		*(.data.efi_runtime*)
		__efi_runtime_stop = .;
	}

	.text_rest : {
		*(.text*)
	}

	. = ALIGN(4);
	.rodata : { *(SORT_BY_ALIGNMENT(SORT_BY_NAME(.rodata*))) }

	. = ALIGN(4);
	.data : {
		__data_start = .;       /* start of .data in RAM */
		*(.data*)
		. = ALIGN(8);
		__data_end = .;
		/* 
		 * MANDATORY: Define the Global Pointer symbol.
		 * This ensures 'gp' points to writable RAM in U-Boot's space.
		 */
		__global_pointer$ = . + 0x800;
	}

	.got : {
		__got_start = .;
		*(.got.plt) *(.got)
		__got_end = .;
	}

	. = ALIGN(4);

	__u_boot_list : {
		KEEP(*(SORT(__u_boot_list*)));
	}

	. = ALIGN(8);

	.efi_runtime_rel : {
		__efi_runtime_rel_start = .;
		*(.rel*.efi_runtime)
		*(.rel*.efi_runtime.*)
		__efi_runtime_rel_stop = .;
	}

	__image_copy_end = .;

	/DISCARD/ : { *(.rela.plt*) }
	.rela.dyn : {
		__rel_dyn_start = .;
		*(.rela*)
		__rel_dyn_end = .;
	}

	. = ALIGN(8);

	.dynsym : {
		__dyn_sym_start = .;
		*(.dynsym)
		__dyn_sym_end = .;
	}

	. = ALIGN(8);

	_end = .;

	.bss : {
		__bss_start = .;
		*(.bss*)
		. = ALIGN(8);
		__bss_end = .;
	}
}
