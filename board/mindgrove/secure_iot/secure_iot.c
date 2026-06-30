/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Mindgrove Secure IoT Board Header
 * Author : Biancaa Ramesh <biancaa2210329@ssn.edu.in>
 */

#include <asm/u-boot.h>
#include <asm/io.h>
#include <fdt_support.h>
#include <linux/sizes.h>
#include "board.h"
#include <wdt.h>
#include <led.h>
#include <dm.h>
#include <dm/device-internal.h>
#include <debug_uart.h>
#include <dm/lists.h>

#include <timer.h>
#define CONFIG_DEBUG_UART_BAUD   115200

#define CONFIG_LED 1

#undef CFG_SYS_INIT_RAM_ADDR
#undef CFG_SYS_INIT_RAM_SIZE

//ram change issue
//--------------------------------------------
#define CFG_NR_DRAM_BANKS 1
#define CGF_MAX_MEM_MMAP 1
//----------------------------------------------

#define CFG_SYS_INIT_RAM_ADDR  0x80000000
#define CFG_SYS_INIT_RAM_SIZE  0x10800000  

#define CFG_SYS_SDRAM_BASE  0x80000000  //small change for now
#define CFG_SYS_SDRAM_SIZE  0x10800000   /* example: 8MB */
#define CFG_SYS_SDRAM_BASE_PS  0x90000000  //small change for now
#define CFG_SYS_SDRAM_SIZE_PS  0x0800000   /* example: 8MB */
//Actually there is only 6 MB left

#define CFG_SYS_INIT_SP_ADDR (CFG_SYS_SDRAM_BASE_PS+CFG_SYS_SDRAM_SIZE_PS- 0x1000)
//In other words where u-boot starts execution -> we dont care about the end address.

#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)

#define DEBUG
#define CONFIG_LOGLEVEL 7

#define CONFIG_DEBUG_UART
#define CONFIG_DEBUG_UART_BASE  0x11300

#define CONFIG_DEBUG_UART_CLOCK 30000000   /* 50 MHz */
#define CONFIG_DEBUG_UART_SHIFT 2
#define CONFIG_DEBUG_UART_ANNOUNCE

#define SPL_SRAM_BASE   0x80000000
#define SPL_SRAM_SIZE   0x20000   // 128 KB




DECLARE_GLOBAL_DATA_PTR;

int board_late_init(void)
{
    // No EEPROM or fdtfile selection necessary for single DTS file setup
    //WE dont have any eeprom initialization

 if (IS_ENABLED(CONFIG_SYSRESET_SBI))
        device_bind_driver(gd->dm_root, "sbi-sysreset", "sbi-sysreset", NULL);
    return 0;
}

#define CFG_SYS_INIT_SP_OFFSET	(CFG_SYS_INIT_RAM_SIZE - GENERATED_GBL_DATA_SIZE)


void enable_watchdog(void)
{
    /* Consult S2401 datasheet for the exact sequence to enable the WDT */
    // Example: writel(ENABLE_VALUE, S2401_WDG_ENABLE_REG); 
    // This is hardware specific.
}

int board_init(void)
{
    return 0;
}

int dram_init(void)
{
    gd->ram_base = CFG_SYS_SDRAM_BASE;
    gd->ram_size = CFG_SYS_SDRAM_SIZE;
    gd->ram_top = 0x90800000; 
    printf("The data contained in dram_init function\n");
    printf("RAM base: %lx\n", gd->ram_base);
    printf("RAM size: %lx\n", gd->ram_size);
    printf("RAM top : %lx\n", gd->ram_top);
    printf("SP      : %lx\n", gd->start_addr_sp);

    return 0;

}

int dram_init_banksize(void)
{
    if (!gd->bd) {
        printf("ERROR: bd_info not allocated\n");
        return -1;
    }
    gd->bd->bi_dram[0].start = gd->ram_base;
    gd->bd->bi_dram[0].size = gd->ram_size;


    return 0;
}

int ft_board_setup(void *blob, struct bd_info *bd)
{
    return fdt_fixup_memory(blob, CFG_SYS_SDRAM_BASE, gd->ram_size);
}

