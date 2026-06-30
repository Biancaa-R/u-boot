#define CONFIG_DEBUG_UART_BAUD   115200

#define CONFIG_LED 1

/* Example definitions within the header file: */
#define CFG_SYS_INIT_RAM_ADDR           0x80000000 
#define CFG_SYS_INIT_RAM_SIZE           0x00020000 
#undef CFG_SYS_INIT_RAM_ADDR
#undef CFG_SYS_INIT_RAM_SIZE


#define CFG_SYS_SDRAM_BASE  0x80000000
#define CFG_SYS_SDRAM_SIZE  0x10800000   /* example: 8MB */

//In other words where u-boot starts execution -> we dont care about the end address.

#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)
#define CFG_SYS_MALLOC_F_LEN (64 * 1024)

#define DEBUG
#define CONFIG_LOGLEVEL 7

#define CONFIG_DEBUG_UART
#define CONFIG_DEBUG_UART_BASE  0x11300
#define CONFIG_DEBUG_UART_CLOCK 30000000  
#define CONFIG_DEBUG_UART_SHIFT 0
#define CONFIG_DEBUG_UART_ANNOUNCE



#define CFG_SYS_BOOTPARAMS   (CFG_SYS_SDRAM_BASE + 0x100)