/* Example: Standard 32-bit addresses for initial SRAM */
// #define CFG_SYS_INIT_RAM_ADDR           0x80000000 
// #define CFG_SYS_INIT_RAM_SIZE           0x00010000 /* 64KB */
// #define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)
#define CONFIG_DEBUG_UART_BAUD   115200

#define CONFIG_LED 1

/* Example definitions within the header file: */
#define CFG_SYS_INIT_RAM_ADDR           0x80000000 
#define CFG_SYS_INIT_RAM_SIZE           0x00020000 
#undef CFG_SYS_INIT_RAM_ADDR
#undef CFG_SYS_INIT_RAM_SIZE

// #define CFG_SYS_INIT_RAM_ADDR  0x90280000
// #define CFG_SYS_INIT_RAM_SIZE  0x00010000   /* 64 KB */

#define CFG_SYS_SDRAM_BASE  0x80000000
#define CFG_SYS_SDRAM_SIZE  0x10800000   /* example: 8MB */

//#define CFG_SYS_INIT_SP_ADDR (CFG_SYS_SDRAM_BASE + 0x100000)
// #define CFG_SYS_INIT_SP_ADDR \
//     (CFG_SYS_SDRAM_BASE + CFG_SYS_SDRAM_SIZE - 0x1000)

//In other words where u-boot starts execution -> we dont care about the end address.

#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)
#define CFG_SYS_MALLOC_F_LEN (64 * 1024)

#define DEBUG
#define CONFIG_LOGLEVEL 7

#define CONFIG_DEBUG_UART
#define CONFIG_DEBUG_UART_BASE  0x11300
//#define CONFIG_DEBUG_UART_CLOCK <uart_clk>
#define CONFIG_DEBUG_UART_CLOCK 30000000   /* 50 MHz */
#define CONFIG_DEBUG_UART_SHIFT 0
#define CONFIG_DEBUG_UART_ANNOUNCE



#define CFG_SYS_BOOTPARAMS   (CFG_SYS_SDRAM_BASE + 0x100)