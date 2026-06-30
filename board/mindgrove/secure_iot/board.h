/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Mindgrove Secure IoT Board Header
 * Author : Biancaa Ramesh <biancaa2210329@ssn.edu.in>
 */

#ifndef __MINDGROVE_SECURE_IOT_BOARD_H
#define __MINDGROVE_SECURE_IOT_BOARD_H

#include <linux/sizes.h>  

#define CONFIG_DEBUG_UART_BAUD   115200

#define CONFIG_LED 1

#undef CFG_SYS_INIT_RAM_ADDR
#undef CFG_SYS_INIT_RAM_SIZE

#define CFG_SYS_INIT_RAM_ADDR           0x80000000 
#define CFG_SYS_INIT_RAM_SIZE           0x10800000 

#define CFG_SYS_SDRAM_BASE  0x80000000
#define CFG_SYS_SDRAM_SIZE  0x10800000   /* example: 8MB */

//In other words where u-boot starts execution -> we dont care about the end address.

#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)

#define DEBUG
#define CONFIG_LOGLEVEL 7

#define CONFIG_DEBUG_UART
#define CONFIG_DEBUG_UART_BASE  0x11300
#define CONFIG_DEBUG_UART_CLOCK 30000000   /* 50 MHz */
#define CONFIG_DEBUG_UART_SHIFT 2
#define CONFIG_DEBUG_UART_ANNOUNCE

//adding the different definitions of the various functions that are used.
int board_late_init(void);
void board_init_f_init_reserve_1(long unsigned base);
void enable_watchdog(void);
int board_init(void);
int dram_init(void);
int dram_init_banksize(void);
int ft_board_setup(void *blob, struct bd_info *bd);


#define CFG_SYS_BOOTPARAMS   (CFG_SYS_SDRAM_BASE + 0x100)

#endif 
