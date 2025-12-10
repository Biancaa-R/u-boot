/* Example: Standard 32-bit addresses for initial SRAM */
#define CFG_SYS_INIT_RAM_ADDR           0x80000000 
#define CFG_SYS_INIT_RAM_SIZE           0x00010000 /* 64KB */
#define INIT_RAM_END (CFG_SYS_INIT_RAM_ADDR + CFG_SYS_INIT_RAM_SIZE - 240)
