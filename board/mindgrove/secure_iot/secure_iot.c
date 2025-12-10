//#include <asm/cache.h>  // For generic cache operation macros/functions
//#include <common.h>
//#include <asm/global_data.h>
#include <asm/u-boot.h>
//#include <init.h>
#include <asm/io.h>
#include <fdt_support.h>
#include <linux/sizes.h>
#include "board.h"
#include <wdt.h>
#include <led.h>

#define CONFIG_LED 1

/* Example definitions within the header file: */
#define CFG_SYS_INIT_RAM_ADDR           0x80000000 
#define CFG_SYS_INIT_RAM_SIZE           0x00010000 
#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)


DECLARE_GLOBAL_DATA_PTR;
// void enable_caches(void)
// {
//     /*
//      * This generic implementation enables the instruction and data caches
//      * using standard RISC-V SBI (Supervisor Binary Interface) or privileged instructions.
//      * It assumes the CPU and platform support cache enabling instructions.
//      */

//     /* Enable instruction cache */
//     icache_enable();

//     /* Enable data cache */
//     dcache_enable();

//     /*
//      * Optionally flush or invalidate caches if supported:
//      * icache_invalidate_all();
//      * dcache_flush_all();
//      */

//     /* Memory barrier to ensure all cache ops are completed */
//     asm volatile("fence.i" ::: "memory");
// }


// int board_init(void)
// {
//     enable_caches();
//     // Mindgrove Secure IoT specific hardware init here if any
//     return 0;
// }

int board_late_init(void)
{
    // No EEPROM or fdtfile selection necessary for single DTS file setup
    //WE dont have any eeprom initialization
    return 0;
}

// int ft_board_setup(void *blob, struct bd_info *bd)
// {
//     return fdt_fixup_memory(blob, 0x40000000, gd->ram_size);
// }

void enable_watchdog(void)
{
    /* Consult S2401 datasheet for the exact sequence to enable the WDT */
    // Example: writel(ENABLE_VALUE, S2401_WDG_ENABLE_REG); 
    // This is hardware specific.
}

int board_init(void)
{
    //enable_caches();
    enable_watchdog(); /* Enable the watchdog in board initialization */
    
    // Mindgrove Secure IoT specific hardware init here if any
    return 0;
}

int dram_init(void)
{
    gd->ram_base = CFG_SYS_SDRAM_BASE;
    gd->ram_size = CFG_SYS_SDRAM_SIZE;
    return 0;
}

int dram_init_banksize(void)
{
    gd->bd->bi_dram[0].start = gd->ram_base;
    gd->bd->bi_dram[0].size = gd->ram_size;
    return 0;
}

int ft_board_setup(void *blob, struct bd_info *bd)
{
    return fdt_fixup_memory(blob, CFG_SYS_SDRAM_BASE, gd->ram_size);
}

// #ifdef CONFIG_LED

// void board_led_init(void)
// {
//     struct udevice *led_dev;
//     int ret;

//     ret = uclass_get_device_by_name(UCLASS_LED, "status_led", &led_dev);
//     if (ret) {
//         printf("Failed to find LED device\n");
//         return;
//     }

//     led_set_state(led_dev, LEDST_OFF);
//     led_set_state(led_dev, LEDST_ON);
// }
// #endif
