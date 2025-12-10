/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Mindgrove Secure IoT Board Header
 */

#ifndef __MINDGROVE_SECURE_IOT_BOARD_H
#define __MINDGROVE_SECURE_IOT_BOARD_H

#include <linux/sizes.h>  

#define CFG_SYS_SDRAM_BASE   0x80000000
#define CFG_SYS_INIT_RAM_ADDR 0x80000000
#define CFG_SYS_INIT_RAM_SIZE 0x00010000
#define SPL_TEXT_BASE 0x80000000
#define SPL_MAX_SIZE 0x00040000
//Life is hard ,I am only getting errors I am sad.
#define CFG_SYS_SDRAM_SIZE   SZ_8M  // Adjust as per platform RAM size
#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)


#define CFG_SYS_BOOTPARAMS   (CFG_SYS_SDRAM_BASE + 0x100)

#endif 
