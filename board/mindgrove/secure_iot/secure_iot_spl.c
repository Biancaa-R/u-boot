/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Mindgrove Secure IoT Board Header
 * Author : Biancaa Ramesh <biancaa2210329@ssn.edu.in>
 */

#include <asm/u-boot.h>
#include <init.h>
#include <asm/io.h>
#include <fdt_support.h>
#include "board.h"

/* Minimal SPL boot device definitions */
#define BOOT_DEVICE_NONE  0
#define BOOT_DEVICE_RAM   1
#define BOOT_DEVICE_MMC   2
#define BOOT_DEVICE_FLASH 3
#define BOOT_DEVICE_UART  4

int spl_boot_device(void)
{
    /* Return your boot device for SPL */
    return BOOT_DEVICE_RAM; // or BOOT_DEVICE_MMC later
}

/* Optional: stub for timer fallback if SPL doesn't use timers */
// ulong timer_timebase_fallback(void)
// {
//     return 1000000; // dummy 1 MHz timebase
// }
