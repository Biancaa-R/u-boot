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
#include <dm.h>
#include <dm/device-internal.h>
#include <debug_uart.h>
#include <dm/lists.h>

#include <timer.h>
#define CONFIG_DEBUG_UART_BAUD   115200

#define CONFIG_LED 1

/* Example definitions within the header file: */
// #define CFG_SYS_INIT_RAM_ADDR           0x80000000 
//#define CFG_SYS_INIT_RAM_SIZE           0x00010000 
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

//#define CFG_SYS_INIT_SP_ADDR (CFG_SYS_SDRAM_BASE + 0x100000)
#define CFG_SYS_INIT_SP_ADDR (CFG_SYS_SDRAM_BASE_PS+CFG_SYS_SDRAM_SIZE_PS- 0x1000)
//In other words where u-boot starts execution -> we dont care about the end address.

#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)
//#define CFG_SYS_MALLOC_F_LEN (64 * 1024)

#define DEBUG
#define CONFIG_LOGLEVEL 7

#define CONFIG_DEBUG_UART
#define CONFIG_DEBUG_UART_BASE  0x11300
//#define CONFIG_DEBUG_UART_CLOCK <uart_clk>
#define CONFIG_DEBUG_UART_CLOCK 30000000   /* 50 MHz */
#define CONFIG_DEBUG_UART_SHIFT 2
#define CONFIG_DEBUG_UART_ANNOUNCE

#define SPL_SRAM_BASE   0x80000000
#define SPL_SRAM_SIZE   0x20000   // 128 KB




DECLARE_GLOBAL_DATA_PTR;
//for the setting of the gd -> global data pointer 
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
    //board_led_init();
    //Maybe just maybe when all the implementation have been completed.

 if (IS_ENABLED(CONFIG_SYSRESET_SBI))
        device_bind_driver(gd->dm_root, "sbi-sysreset", "sbi-sysreset", NULL);
    return 0;
}

#define CFG_SYS_INIT_SP_OFFSET	(CFG_SYS_INIT_RAM_SIZE - GENERATED_GBL_DATA_SIZE)

void board_init_f_init_reserve_1(long unsigned base){
    //gd = (struct global_data *)(CFG_SYS_SDRAM_BASE + CFG_SYS_INIT_SP_OFFSET);
    //!static gd_t early_gd;
    //!gd = (struct global_data *)(base + CFG_SYS_INIT_SP_OFFSET);
    //!set_gd(&early_gd);

    gd->start_addr_sp = (ulong)(gd + 1); // SP at top of gd allocation
    gd->ram_base = CFG_SYS_SDRAM_BASE;
    gd->ram_top  = gd->ram_base + CFG_SYS_SDRAM_SIZE;
    gd->start_addr_sp = CFG_SYS_INIT_SP_ADDR;

}

void board_init_f_init_reserve_postdram_1(void)
{
    gd->ram_base = CFG_SYS_SDRAM_BASE;
    gd->ram_top  = CFG_SYS_SDRAM_BASE + CFG_SYS_SDRAM_SIZE;
    gd->start_addr_sp = CFG_SYS_INIT_SP_ADDR;
}


void board_init_f_init_reserve_early_1(void)
{
    static gd_t early_gd;
    gd = (gd_t *)SPL_SRAM_BASE;
    set_gd(&early_gd);

    gd->start_addr_sp = SPL_SRAM_BASE + SPL_SRAM_SIZE;
    gd->ram_base = SPL_SRAM_BASE;
    gd->ram_top  = SPL_SRAM_BASE + SPL_SRAM_SIZE;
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
    //---------------------------------------------------dont do this here : timer not yet ready.
    //enable_watchdog(); /* Enable the watchdog in board initialization */
    //board_init_f_init_reserve();
    //!--board_init_f_init_reserve_1(CFG_SYS_INIT_RAM_ADDR);
    //!--board_init_f_init_reserve_early();
    //!--debug_uart_init();
    // debug_uart_puts("Hello before DRAM\n");
    //!--printascii("Hello before DRAM\n");
    //!--printhex8(gd->ram_base);
    //!--printch('\n');
    //love of my life , firmware why hurt me so much ?
    //!--dram_init();

    // debug_uart_puts("Hello before DRAM\n");
    // debug_uart_puthex(gd->ram_base);
    // debug_uart_putc('\n');
    //!--board_init_f_init_reserve_postdram();
    //!--printascii("Hello after DRAM\n");
    //!--printhex8(gd->ram_base);
    //!--printch('\n');

    
    // Mindgrove Secure IoT specific hardware init here if any
    // struct udevice *dev;
    // int ret;

    /*
    // This forces U-Boot to find and start the timer
    ret = uclass_get_device(UCLASS_TIMER, 0, &dev);
    if (ret) {
        printf("ERROR: Timer probe failed! (err %d)\n", ret);
    } else {
        printf("SUCCESS: Timer '%s' is active.\n", dev->name);
    }
    */
    return 0;
}

int dram_init(void)
{
    gd->ram_base = CFG_SYS_SDRAM_BASE;
    gd->ram_size = CFG_SYS_SDRAM_SIZE;
    gd->ram_top = 0x90800000; 
    //gd->flags |= GD_FLG_SKIP_RELOC;
    //gd->relocaddr = 0x90200000; 
    //gd->reloc_off = 0;
    //gd->bd->bi_boot_params = CFG_SYS_SDRAM_BASE + 0x100;
    printf("The data contained in dram_init function\n");
    printf("RAM base: %lx\n", gd->ram_base);
    printf("RAM size: %lx\n", gd->ram_size);
    printf("RAM top : %lx\n", gd->ram_top);
    printf("SP      : %lx\n", gd->start_addr_sp);
    //relocate_code(gd->start_addr_sp, gd, gd->relocaddr); 
    //implicit function call is triggered.
    //printf("GP before relocation = %lx\n", gp); //this never gets printed 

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

    //Incase of full ram usage
    // gd->bd->bi_dram[1].start =0x80000000;
    // gd->bd->bi_dram[1].size = 0x10000000;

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
