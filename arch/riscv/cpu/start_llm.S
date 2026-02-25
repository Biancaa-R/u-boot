/* SPDX-License-Identifier: GPL-2.0+ */
/* Minimal U-Boot start for direct PSRAM load (no relocation) */

.section .text
.globl _start
_start:
    # ------------------------
    # Set trap handler
    # ------------------------
    la      t0, trap_entry
    csrw    mtvec, t0

    # ------------------------
    # Disable interrupts
    # ------------------------
    li      t0, 0x8          # clear MIE in mstatus
    csrrc   zero, mstatus, t0
    csrrc   zero, mie, t0

    # ------------------------
    # Zero general-purpose registers
    # ------------------------
    li x1,0; li x2,0; li x3,0; li x4,0
    li x5,0; li x6,0; li x7,0; li x8,0
    li x9,0; li x10,0; li x11,0; li x12,0
    li x13,0; li x14,0; li x15,0; li x16,0
    li x17,0; li x18,0; li x19,0; li x20,0
    li x21,0; li x22,0; li x23,0; li x24,0
    li x25,0; li x26,0; li x27,0; li x28,0
    li x29,0; li x30,0; li x31,0

    # ------------------------
    # Setup global pointer
    # ------------------------
    la gp, __global_pointer$

    # ------------------------
    # Initialize .data from flash
    # ------------------------
    la a0, __data_start       # RAM target (PSRAM)
    la a1, __data_end-4
    la a2, _la_data           # flash source
1:  lw a3, 0(a2)
    sw a3, 0(a0)
    addi a0, a0, 4
    addi a2, a2, 4
    blt a0, a1, 1b

    # ------------------------
    # Zero .bss
    # ------------------------
    la a0, __bss_start
    la a1, __bss_end-4
2:  sw x0, 0(a0)
    addi a0, a0, 4
    blt a0, a1, 2b

    # ------------------------
    # Setup stack (16-byte aligned)
    # ------------------------
    la sp, __stack_pointer$
    and sp, sp, -16

    # ------------------------
    # Jump to board_init_f
    # ------------------------
    la a0, board_init_f
    jalr a0
