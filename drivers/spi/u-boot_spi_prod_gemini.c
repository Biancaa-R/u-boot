// //#include <common.h>

// #include <dm.h>

// #include "spi.h"

// #include <linux/errno.h>

// #include "secure_iot.h"

// #include <asm/io.h> // readl/writel

// #include <linux/delay.h>

// #include <spi.h>

// //#include <common.h>

// #include <dm.h>

// #include <mapmem.h>

// #include <spi.h>

// #include <dm/device_compat.h>

// #include <linux/io.h>

// #include <linux/bitops.h>

// #include <linux/errno.h>

// #include <linux/delay.h>

// #include "spi.h"

// #include "secure_iot.h"




// #define MAX_SPI_FREQ 35000000U

// #define CLOCK_FREQUENCY_BASE 30000000U

// #define SPI_TIMEOUT_MS 100

// #define SPI_TX_EMPTY (1<<0)

// #define SPI_BUSY (1<<0)

// #define SPI_CPOL_BIT(x) ((x) << 0 )

// #define SPI_CPHA_BIT(x) ((x) << 1 )

// #define SPI_PRESCALE(x) (x<<2)


// #define TX_FIFO_EMPTY(regs) ((readl(&(regs)->FIFO_STATUS) >> 0) & 1U)

// // #define BUSY(regs) ((readw(&(regs)->COMM_STATUS) >> 0) & 1U)

// // Use 32-bit read even for 16-bit status

// #define BUSY(regs) ((readl(&(regs)->COMM_STATUS) & 0x1U))



// // #define TX_FIFO_EMPTY (SPI_Type*(address)) (SPI_TX_EMPTY && address->FIFO_STATUS)

// // #define BUSY (SPI_Type*(address)) (SPI_BUSY && address->COMM_STATUS)


// #define SPI_FIFO_TX_FULL(regs) ((readl(&(regs)->FIFO_STATUS) >> 8) & 1U)

// #define SPI_FIFO_RX_EMPTY(regs)((readl(&(regs)->FIFO_STATUS) >> 9) & 1U)


// // Register macros for your SPI_Type

// #define SPI_TX_EMPTY(regs) ((readl(&(regs)->FIFO_STATUS) >> 0) & 1U)

// #define SPI_BUSY(regs) ((readl(&(regs)->COMM_STATUS) >> 0) & 1U)

// #define SPI_FIFO_TX_FULL(regs) ((readl(&(regs)->FIFO_STATUS) >> 8) & 1U)

// #define SPI_FIFO_RX_EMPTY(regs)((readl(&(regs)->FIFO_STATUS) >> 9) & 1U)


// #define SPI_CTRL_EN(x) ((x) << 1)

// #define SPI_CTRL_LSBFIRST(x) ((x) << 2)

// #define SPI_CTRL_COMM_MODE(x) ((x) << 4)

// #define SPI_CTRL_TOTAL_BITS_TX(x)((x) << 6)

// #define SPI_CTRL_SCLK_OUTEN BIT(22)

// #define SPI_CTRL_NCS_OUTEN BIT(23)

// #define SPI_CTRL_MOSI_OUTEN BIT(25)


// #define SPI_CLK_PRESCALE(x) (((x) & 0x3FFFU) << 2)

// #define SPI_CLK_CPOL(x) ((x) << 0)

// #define SPI_CLK_CPHA(x) ((x) << 1)


// //uint8_t SPI_XFER_BEGIN 1 ;


// // Platform data matching your DTS

// struct mindgrove_spi_platdata {

// u32 max_hz;

// u32 spi_frequency; // mindgrove,spi-frequency = <3500000>

// u32 lsb_first; // mindgrove,lsb-first = <0>

// u32 communication_mode; // mindgrove,communication-mode = <0x3>

// u32 cs_high; // mindgrove,cs-high = <0>

// u32 cpha; // mindgrove,cpha = <0>

// u32 cpol; // mindgrove,cpol = <0>

// u32 fifo_depth; // mindgrove,fifo-depth = <31>

// //SPI_Type __iomem *regs;

// };


// struct mindgrove_spi_priv {

// u32 ctrl_val;

// u32 clk_ctrl_val;

// SPI_Type __iomem *regs;

// };


// static void mindgrove_spi_cs_active(struct udevice *dev, uint cs);

// static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs);


// //If you dont pass virtual address Ill come and haunt you in your dreams.

// // static int mindgrove_spi_cs_info(struct udevice *bus, uint cs,

// // struct spi_cs_info *info)

// // {

// // struct mindgrove_spi_priv *priv = dev_get_priv(bus);


// // if (cs != 0 && cs !=1) {

// // dev_err(bus, "invalid chipselect %u\n", cs);

// // return -EINVAL;

// // //Very lame I know , but it's needed.

// // }


// // return 0;

// // }


// static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)

// {

// if (cs > 1) { // num-cs = <2>

// dev_err(bus, "invalid chipselect %u\n", cs);

// return -EINVAL;

// }

// return 0;

// }



// static int mindgrove_spi_of_to_plat(struct udevice *bus)

// {

// struct mindgrove_spi_platdata *plat = dev_get_plat(bus);

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// fdt_addr_t addr;


// plat->max_hz = dev_read_u32_default(bus, "spi-max-frequency", MAX_SPI_FREQ);

// // Mindgrove-specific from your DTS

// plat->spi_frequency = dev_read_u32_default(bus, "mindgrove,spi-frequency", 3500000);

// plat->lsb_first = dev_read_u32_default(bus, "mindgrove,lsb-first", 0);

// plat->communication_mode = dev_read_u32_default(bus, "mindgrove,communication-mode", 3);

// plat->cs_high = dev_read_u32_default(bus, "mindgrove,cs-high", 0);

// plat->cpha = dev_read_u32_default(bus, "mindgrove,cpha", 0);

// plat->cpol = dev_read_u32_default(bus, "mindgrove,cpol", 0);

// plat->fifo_depth = dev_read_u32_default(bus, "mindgrove,fifo-depth", 31);


// // addr = dev_read_addr(bus);


// // if (addr == FDT_ADDR_T_NONE)

// // return -EINVAL;


// // //plat->regs = map_sysmem(addr, 0x1000); // Map full register space

// // priv->regs =map_sysmem(addr, 0x100);


// printf("Mindgrove SPI: %uHz lsb=%u mode=0x%x fifo=%u\n",

// plat->spi_frequency, plat->lsb_first, plat->communication_mode, plat->fifo_depth);


// return 0;

// }


// static int mindgrove_spi_release_bus(struct udevice *dev)

// {

// struct mindgrove_spi_priv *priv;

// struct udevice *bus = dev->parent;


// priv = dev_get_priv(bus);

// writel(0, &priv->regs->CTRL);

// priv->regs->CTRL_b.RX_FLUSH = 1;

// priv->regs->CTRL_b.RX_FLUSH = 0;


// return 0;

// }


// static void mindgrove_spi_sw_ncs_value (struct mindgrove_spi_priv *priv, bool active)

// {

// uint8_t ncs_val = active ? 0 : 1; // 0=assert, 1=deassert

// priv->regs->NCS_CTRL_b.NCS_SW = ncs_val;

// }


// static int mindgrove_spi_remove(struct udevice *dev)

// {

// printf("End of madness thank you !\n");

// return 0;

// }


// static int mindgrove_spi_set_mode_1(struct udevice *bus, uint mode)

// {

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// //checking the values by simple xor

// if ((mode&0x01 ^ mode&0x02) ==1){

// //issue uhh

// return -EINVAL;

// }

// priv->regs->CLK_CTRL & SPI_CPHA_BIT(0);

// priv->regs->CLK_CTRL & SPI_CPOL_BIT(0);

// if (mode & SPI_CPHA)

// priv->regs->CLK_CTRL| SPI_CPHA_BIT(1);

// if (mode & SPI_CPOL)

// priv->regs->CLK_CTRL| SPI_CPOL_BIT(1);

// //debug("%s: control=%d, cs_pol=%d\n", __func__, reg, mode & SPI_CS_HIGH ? 1 : 0);


// return 0;

// }


// uint8_t Wait_Till_TX_Complete(struct udevice *dev) {

// struct udevice *bus = dev->parent;

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);


// while (1) {

// // If TX FIFO is empty and SPI not busy, exit loop

// if (TX_FIFO_EMPTY(priv->regs) &&\

// !BUSY(priv->regs)) {

// break;

// //need to configure the macros accordingly

// }

// }

// /*status -> 00 - not busy, fifo not empty; 01 - not busy, fifo empty;

// 10 - busy, fifo not empty; 11 - busy, fifo empty */

// uint8_t status = (TX_FIFO_EMPTY(priv->regs)) |\

// (BUSY(priv->regs) << 1);

// return status;

// }


// // Byte-at-a-time transfer (your 32-entry FIFO)

// static int mindgrove_spi_xfer_byte_1(struct udevice *bus,

// const u8 *tx, u8 *rx)

// {

// struct mindgrove_spi_priv *priv= dev_get_priv(bus);;

// SPI_Type *spi = priv->regs;

// // Wait TX space (respect fifo-depth=31)

// while (SPI_FIFO_TX_FULL(spi)) asm volatile("nop");

// // TX data (0xFF for reads)

// spi->TX.data_8 = tx ? *tx : 0xFF;

// // Wait RX data

// while (SPI_FIFO_RX_EMPTY(spi)) asm volatile("nop");

// // RX data

// if (rx) *rx = spi->RX.data_8;

// return 0;

// }


// // Use 32-bit read even for 16-bit status

// //wrong implementation

// // #define BUSY(regs) ((readl(&(regs)->COMM_STATUS) & 0x1U))


// // static int mindgrove_spi_xfer_byte(struct udevice *bus, const u8 *tx, u8 *rx)

// // {

// // struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// // SPI_Type *spi = priv->regs;

// // // 1. Wait for TX FIFO space using 32-bit read

// // while ((readl(&spi->FIFO_STATUS) >> 8) & 1U)

// // asm volatile("nop");

// // // 2. Write 32-bit word

// // writel(tx ? (u32)*tx : 0xFF, &spi->TX.data_32);

// // // 3. Wait for RX Data

// // while ((readl(&spi->FIFO_STATUS) >> 9) & 1U)

// // asm volatile("nop");

// // // 4. Read 32-bit word

// // if (rx)

// // *rx = (u8)(readl(&spi->RX.data_32) & 0xFF);

// // return 0;

// // }


// static int mindgrove_spi_xfer_byte(struct udevice *bus, const u8 *tx, u8 *rx)

// {

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// struct mindgrove_spi_platdata *plat = dev_get_plat(bus);

// SPI_Type *spi = priv->regs;

// ulong start_time;

// // This clears the "Busy" state (Bit 0) if it was hung

// writel(readl(&spi->CTRL) | BIT(3), &spi->CTRL); // RX_FLUSH

// writel(readl(&spi->CTRL) & ~BIT(3), &spi->CTRL);


// // Re-arm for 8 bits every time we call xfer_byte

// //uint32_t ctrl = SPI_CTRL_COMM_MODE(plat->communication_mode);

// u32 ctrl = readl(&spi->CTRL);

// // 2. Surgical update of bit counts (8 bits TX, 8 bits RX)

// ctrl &= ~((0xFF << 6) | (0xFF << 14));

// ctrl |= (8 << 6) | (8 << 14);

// ctrl |= BIT(1);

// // Ensure we are in Mode 0 for SD init (override the DT if necessary)

// ctrl &= ~(0x3 << 4);

// ctrl |= (3 << 4); // full duplex

// //ctrl |= BIT(1);


// writel(ctrl, &spi->CTRL);

// // 1. Wait for TX FIFO space with 100ms timeout

// start_time = get_timer(0);

// while (readl(&spi->FIFO_STATUS) & BIT(8)) { // TX_FIFO_FULL

// if (get_timer(start_time) > 300){

// printf("SPI Timeout: No TX data buffer space\n");

// printf("DEBUG: CTRL=0x%08x, STATUS=0x%08x, CLK=0x%08x\n",

// readl(&spi->CTRL), readl(&spi->FIFO_STATUS), readl(&spi->CLK_CTRL));

// // EMERGENCY RESET: Toggle Enable to kill the Busy state

// writel(readl(&spi->CTRL) & ~BIT(1), &spi->CTRL);

// writel(readl(&spi->CTRL) | BIT(1), &spi->CTRL);

// return -ETIMEDOUT;

// }

// }


// // 2. Write 8-bit data using the specific 8-bit register alias

// //writeb(tx ? *tx : 0xFF, &spi->TX.data_8);

// writeb(tx ? *tx : 0xFF, &spi->TX.data_8);


// // 3. Wait for RX Data with 100ms timeout

// start_time = get_timer(0);

// while (readl(&spi->FIFO_STATUS) & BIT(9)) { // RX_FIFO_EMPTY

// if (get_timer(start_time) > 300) {

// printf("SPI Timeout: No RX data received\n");

// printf("DEBUG: CTRL=0x%08x, STATUS=0x%08x, CLK=0x%08x\n",

// readl(&spi->CTRL), readl(&spi->FIFO_STATUS), readl(&spi->CLK_CTRL));

// return -ETIMEDOUT;

// }

// }


// // 4. Read 8-bit data

// // u8 val = readb(&spi->RX.data_8);

// // if (rx) *rx = val;

// if (rx)

// *rx = (u8)(readb(&spi->RX.data_8));


// return 0;

// }


// static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)

// {

// struct mindgrove_spi_platdata *plat = dev_get_plat(bus);

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// int ret;

// // u32 clock, spi_base_clk;

// // struct clk spi_clk;


// // ret = clk_get_by_name(bus, "spi", &spi_clk);

// // if (ret < 0) {

// // dev_err(bus, "Can't get SPI clk: %d\n", ret);

// // return ret;

// // }

// // spi_base_clk = clk_get_rate(&spi_clk);


// uint32_t prescaler;


// // Use DT default or override

// uint32_t freq = speed ? speed : plat->spi_frequency;

// freq = speed ? speed : 400000;

// if (freq > plat->max_hz) freq = plat->max_hz;

// prescaler = (CLOCK_FREQUENCY_BASE / freq) - 1;

// priv->clk_ctrl_val = SPI_CLK_PRESCALE(prescaler);


// priv->regs->CLK_CTRL &= ~SPI_PRESCALE(0x3FFF);

// //clearing and setting the prescalar bits in the register

// priv->regs->CLK_CTRL |= SPI_PRESCALE(prescaler);

// debug("SPI speed: %uHz → prescaler=%u\n", freq, prescaler);

// printf("SPI: Setting speed to %u, Prescaler %u\n", speed, prescaler);

// return 0;


// }


// // static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen, const void *dout, void *din, unsigned long flags){

// // struct udevice *bus =dev->parent;

// // struct mindgrove_spi_priv *priv= dev_get_priv(bus);

// // struct mindgrove_spi_platdata *plat =dev_get_parent_plat(dev);

// // const u8*tx=dout;

// // u8 *rx = din;

// // uint bytes = bitlen / 8;

// // int ret = 0;


// // debug("%s: bus_num:%i cs:%i bitlen:%i bytes:%i flags:%lx\n", __func__,

// // priv->bus_num, slave_plat->cs[0], bitlen, bytes, flags);

// // }


// static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,

// const void *dout, void *din, unsigned long flags)

// {

// struct udevice *bus = dev->parent;

// struct mindgrove_spi_platdata *plat = dev_get_plat(bus);

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// struct dm_spi_slave_plat *slave = dev_get_parent_plat(dev);

// const u8 *tx = dout;

// u8 *rx = din;

// uint bytes = bitlen / 8;

// int ret;


// //if (flags & SPI_XFER_BEGIN){

// if(flags){

// mindgrove_spi_cs_active(dev, slave->cs[0]);

// //SPI_XFER_BEGIN=0;

// }


// if (bitlen % 8) {

// dev_err(dev, "Non-byte transfers unsupported\n");

// ret = -EINVAL;

// goto done;

// }


// // Flush RX FIFO

// priv->regs->CTRL_b.RX_FLUSH = 1;

// priv->regs->CTRL_b.RX_FLUSH = 0;


// //enable bit set

// SPI_Type* spi = priv->regs;

// u32 ctrl = readl(&spi->CTRL);

// //ctrl |= (BIT(1)); //no enable bit set <3


// // Full duplex per mindgrove,communication-mode=3

// for (uint i = 0; i < bytes; i++) {

// ret = mindgrove_spi_xfer_byte(bus, tx ? &tx[i] : NULL, rx ? &rx[i] : NULL);

// if (ret) break;

// }


// done:

// if (flags & SPI_XFER_END)

// mindgrove_spi_cs_inactive(dev, slave->cs[0]);

// return ret;

// }


// // A simple busy-loop that doesn't use the U-Boot timer driver

// static void simple_delay(volatile int count)

// {

// while (count--) {

// asm volatile(""); // Prevent compiler from optimizing out the loop

// }

// }


// static int mindgrove_spi_probe(struct udevice *bus)

// {

// struct mindgrove_spi_platdata *plat = dev_get_plat(bus);

// struct mindgrove_spi_priv *priv = dev_get_priv(bus);

// //asm volatile ("ebreak");

// mindgrove_spi_of_to_plat(bus);

// // fdt_addr_t addr;

// // addr = dev_read_addr(bus);


// // if (addr == FDT_ADDR_T_NONE)

// // return -EINVAL;


// //plat->regs = map_sysmem(addr, 0x1000); // Map full register space

// //priv->regs =map_sysmem(addr, 0x100);


// //priv->regs = (void *)(ulong)dev_remap_addr(bus);

// printf("Entering into the probe function\n");

// //priv->regs = (void __iomem *)0x20000;

// priv->regs = map_sysmem(0x20200, 0x100);

// printf("SPI Probe: Virtual Base = %p\n", priv->regs);

// if (!priv->regs)

// return -ENODEV;

// printf("Bypassed OF translation. SPI Base: %p\n", priv->regs);

// // SPI_Type *spi = priv->regs;

// // // Reset SPI

// // writel(0, &spi->CTRL);

// // writel(0, &spi->CLK_CTRL);


// // spi->CTRL_b.RX_FLUSH = 1;

// // spi->CTRL_b.RX_FLUSH = 0;

// // uint32_t speed = plat->spi_frequency; // 3.5MHz from DTS

// // uint32_t prescaler = (CLOCK_FREQUENCY_BASE / speed) - 1;

// // spi->CLK_CTRL_b.CLK_PRESCALAR = prescaler;

// // printf("Probe: set_speed(%uHz) prescaler=%u\n", speed, prescaler);

// // // 3. CALL set_mode() with DTS defaults

// // uint32_t ctrl = 0;

// // ctrl |= (0 << 0); // SLAVE_MODE=0 (master)

// // ctrl |= SPI_CTRL_EN(1); // EN=1

// // ctrl |= SPI_CTRL_LSBFIRST(plat->lsb_first); // LSBFIRST=0

// // ctrl |= SPI_CTRL_COMM_MODE(plat->communication_mode); // MODE=3

// // ctrl |= SPI_CTRL_SCLK_OUTEN; // SCLK output

// // ctrl |= SPI_CTRL_NCS_OUTEN; // NCS output

// // ctrl |= SPI_CTRL_MOSI_OUTEN; // MOSI output

// // spi->CTRL = ctrl;

// // spi->CLK_CTRL_b.CLK_POLARITY = plat->cpol; // CPOL=0

// // spi->CLK_CTRL_b.CLK_PHASE = plat->cpha; // CPHA=0

// // priv->ctrl_val = ctrl;

// // priv->clk_ctrl_val = spi->CLK_CTRL;

// // printf("Probe: set_mode() ctrl=0x%x cpol=%u cpha=%u\n", ctrl, plat->cpol, plat->cpha);

// // // 4. NCS Software control (cs-high=0 → active low)

// // spi->NCS_CTRL_b.NCS_SELECT = 1; // Software NCS

// // spi->NCS_CTRL_b.NCS_SW = 1; // Inactive (high)

// // Construct CTRL register value

// u32 ctrl = 0;

// ctrl &= ~(1 << 0); // Master

// ctrl &= ~(1 << 1); // CLEAR of Enable

// ctrl &= ~(1<<2); //lsb first

// ctrl |= (3 << 4); // Full Duplex (11)

// ctrl |= (8 << 6); // TOTAL_BIT_TX = 8

// ctrl |= (8 << 14);// TOTAL_BIT_RX = 8

// ctrl |= (1 << 22) | (1 << 23) | (1 << 25); // Pins OutEn

// ctrl &= ~BIT(24);

// // Reset and Flush using writel


// printf("SPI: Attempting Reset (writel to 0x20000)...\n");

// //mdelay(10); // Give UART time to flush

// simple_delay(1000);

// writel(0, &priv->regs->CTRL);


// /* void __iomem *pinmux = map_sysmem(PINMUX0_BASE, 0x100);*/

// int spi_num=2;

// if(spi_num==2){

// //void __iomem *pinmux = (void __iomem *)PINMUX0_BASE;

// void __iomem *pinmux=map_sysmem(0x40400, 0x100);

// printf("Enabling pin mux support\n");

// // writel(0, pinmux + (14 * 4)); // MUX14

// // writel(0, pinmux + (15 * 4)); // MUX15

// // writel(0, pinmux + (16 * 4)); // MUX16

// // writel(0, pinmux + (17 * 4));

// // SPI2 
//         // SPI2 selection requires 0 (1 is GPIO)
//         writel(0, pinmux + offsetof(PINMUX_Type, MUX14)); // MOSI
//         writel(0, pinmux + offsetof(PINMUX_Type, MUX15)); // MISO
//         writel(0, pinmux + offsetof(PINMUX_Type, MUX16)); // SCLK
//         //writel(0, pinmux + offsetof(PINMUX_Type, MUX17)); // NCS
//         printf("SPI: Configured Pin Mux for SPI2...\n");
//     }
//     printf("SPI: Attempting Flush...\n");
//     //mdelay(10);
//     simple_delay(1000);
//     writel(BIT(3), &priv->regs->CTRL); // RX_FLUSH
//     writel(0, &priv->regs->CTRL);
//     //writel(BIT(3), &priv->regs->CTRL); // RX_FLUSH bit
//     //why are we fluching 2 times?
//     writel(ctrl, &priv->regs->CTRL);   // Final Config
//     debug("Probe: Mindgrove SPI probed at %p\n", priv->regs);
//     return 0;
// }
// // static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
// // {
// //      struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
// //      struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
// //      priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 1 : 0;  // Active state
// // }
// static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
// {
//     struct udevice *bus = dev->parent;
//     //struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     //priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 1 : 0;
//     u32 ncs_reg=0;
//     ncs_reg |= (1<<0); //ncs select=1
//     ncs_reg &= ~(1<<1); //ncs_sw=0 active low
//     //writel(BIT(0), &priv->regs->NCS_CTRL);
//     //this can also be done
//     writel(ncs_reg, &priv->regs->NCS_CTRL);
//     printf("Enabled the chip select to 0");
// }
// static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs)
// {
//     struct udevice *bus = dev->parent;
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     //struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     //priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 0 : 1;  // Inactive state
//     u32 ncs_reg=0;
//     ncs_reg |= (1<<0); //NCS Select =1
//     ncs_reg |= (1<<1);  //NCS_SW =1 de asserted
//     writel(ncs_reg, &priv->regs->NCS_CTRL);
// }
// static int mindgrove_spi_claim_bus_1(struct udevice *dev)
// {
//     struct mindgrove_spi_platdata *plat = dev_get_plat(dev->parent);
//     struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
//     // Apply cached config
//     writel(priv->ctrl_val | (1<<1), &priv->regs->CTRL);  // EN=1
//     //first the enabling of the hardware
//     writel(priv->ctrl_val, &priv->regs->CTRL);
//     writel(priv->clk_ctrl_val, &priv->regs->CLK_CTRL);
//     // Software NCS control (mindgrove,cs-high=0 → active low)
//     writeb(plat->cs_high ? 0x3 : 0x2, &priv->regs->NCS_CTRL);
//     // CS inactive initially
//     priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
//     priv->regs->NCS_CTRL_b.NCS_SW = 1;  // High (inactive)
//     printf("SPI: Claimed bus - SD card active!\n");
//     return 0;
// }

// static int mindgrove_spi_claim_bus(struct udevice *dev)
// {
//     struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
//     printf("SPI: Claiming bus strictly with 32-bit writes...\n");
//     // 1. Enable SPI + Mode 1 + Master + Pins
//     //u32 ctrl = (1 << 1) | (3 << 4) | (1 << 22) | (1 << 23) | (1 << 25);
//     //u32 ctrl = (1 << 1) | (0 << 4) | (1 << 22) | (1 << 23) | (1 << 25);
//     // u32 clk_val = readl(&priv->regs->CLK_CTRL);
//     // clk_val &= ~(0x3); 
//     // Clears Bit 0 and 1
//     // writel(clk_val, &priv->regs->CLK_CTRL);
//     u32 ctrl = readl(&priv->regs->CTRL);
//     //ctrl |= (8 << 6) | (8 << 14); 
//     // 8-bit mode
//     printf("The issue value passed on till now : %x\n",ctrl);
//     ctrl = BIT(1) | (8 << 6) | (8 << 14) | BIT(22) | BIT(23) | BIT(25);
//     //ctrl |= BIT(1)|BIT(22) | BIT(23) | BIT(25);
//     //u32 ctrl = BIT(1) | BIT(22) | BIT(23) | BIT(24) | BIT(25);
//     ctrl &= ~BIT(24);
//     ctrl |= (0x3 << 4);
//     //enable Full duplex
//     writel((BIT(3)|ctrl), &priv->regs->CTRL);
//     // Flush RX
//     // Immediatey replace by prev value <3
//     simple_delay(100);
//     writel(ctrl, &priv->regs->CTRL);
//     // 3. Verify ENABLED
//     if (!(readl(&priv->regs->CTRL) & BIT(1))) {
//         printf("FATAL: SPI failed to enable! CTRL=0x%x\n", readl(&priv->regs->CTRL));
//         return -EIO;
//     }
//     // 2. NCS Control: Software Select + Inactive High
//     writel(0x3, &priv->regs->NCS_CTRL);
//     // 3. Send 10 bytes of 0xFF (80 clock cycles) to "wake up" the card
//     // Note: Do NOT call cs_active here.
//     // u8 dummy = 0xFF;
//     // for (int i = 0; i < 10; i++) {
//     //      mindgrove_spi_xfer_byte(dev->parent, &dummy, NULL);
//     // }
//     //3. Send 10 dummy bytes (80 clocks)
//     u8 dummy = 0xFF;
//     for (int i = 0; i < 10; i++) {
//         writeb(dummy, &priv->regs->TX.data_8);
//         ulong start = get_timer(0);
//         // Wait while RX FIFO is EMPTY (BIT 9 == 1)
//         while (readl(&priv->regs->FIFO_STATUS) & BIT(9)) {
//             if (get_timer(start) > 10)
//             { // 10ms is plenty for 1 byte
//                 printf("SPI Hang at dummy byte %d. Check SCLK pin.\n", i);
//                 return -ETIMEDOUT;
//             }
//         }
//         // Clear the byte from RX FIFO so BIT(9) becomes 1 again
//         readb(&priv->regs->RX.data_8);
//     }
//     printf("SPI: Card synchronized with 80 dummy clocks.\n");

//     return 0;
// }
    
    
// static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
// {
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     // Start with DT defaults
//     uint32_t ctrl = SPI_CTRL_COMM_MODE(plat->communication_mode);
//     uint32_t clk_ctrl = SPI_CLK_CPOL(plat->cpol) | SPI_CLK_CPHA(plat->cpha);
//     ctrl |= SPI_CTRL_LSBFIRST(plat->lsb_first);
//     ctrl |= SPI_CTRL_SCLK_OUTEN | SPI_CTRL_NCS_OUTEN | SPI_CTRL_MOSI_OUTEN;
//     //ctrl |= SPI_CTRL_EN(1);
//     // Runtime overrides
//     if (mode & SPI_LSB_FIRST) ctrl |= SPI_CTRL_LSBFIRST(1);
//     if (mode & SPI_CPHA) clk_ctrl |= SPI_CLK_CPHA(1);
//     if (mode & SPI_CPOL) clk_ctrl |= SPI_CLK_CPOL(1);
//     priv->ctrl_val = ctrl;
//     priv->clk_ctrl_val |= clk_ctrl;
//     printf("SPI mode: ctrl=0x%x clk_ctrl=0x%x\n", ctrl, clk_ctrl);
//     return 0;
// }

// // static const struct spi_controller_mem_ops mindgrove_spi_mem_ops = {
// //  .exec_op = mindgrove_spi_exec_op,
// // };
// static const struct dm_spi_ops mindgrove_spi_ops = {
//     .claim_bus   = mindgrove_spi_claim_bus,
//     .release_bus = mindgrove_spi_release_bus,
//     .xfer        = mindgrove_spi_xfer,
//     .set_speed   = mindgrove_spi_set_speed,
//     .set_mode    = mindgrove_spi_set_mode,
//     .cs_info     = mindgrove_spi_cs_info,
// };

// static const struct udevice_id mindgrove_spi_ids[] = {
//     { .compatible = "mindgrove,secure-iot-spi" },
//     { .compatible = "mindgrove,spi" },
//     { }
// };
// U_BOOT_DRIVER(mindgrove_spi) = {
//     .name           = "mindgrove_spi",
//     .id             = UCLASS_SPI,
//     .of_match       = mindgrove_spi_ids,
//     .ops            = &mindgrove_spi_ops,
//     .of_to_plat     = mindgrove_spi_of_to_plat,
//     .probe          = mindgrove_spi_probe,
//     .plat_auto      = sizeof(struct mindgrove_spi_platdata),
//     .priv_auto      = sizeof(struct mindgrove_spi_priv),
//     //.per_child_auto = sizeof(struct dm_spi_slave_platdata),
// };

//but there were pulses inn sclk right 
//#include <common.h>
#include <dm.h>
#include "spi.h"
#include <linux/errno.h>
#include "secure_iot.h"
#include <asm/io.h>      // readl/writel
#include <linux/delay.h> 
#include <spi.h>
//#include <common.h>
#include <dm.h>
#include <mapmem.h>
#include <spi.h>
#include <dm/device_compat.h>
#include <linux/io.h>
#include <linux/bitops.h>
#include <linux/errno.h>
#include <linux/delay.h>
#include "spi.h"
#include "secure_iot.h"



#define MAX_SPI_FREQ      35000000U
#define CLOCK_FREQUENCY_BASE 30000000U
#define SPI_TIMEOUT_MS    100
                                                      
#define SPI_TX_EMPTY          (1<<0)
#define SPI_BUSY             (1<<0)
#define SPI_CPOL_BIT(x)      ((x) << 0 )
#define SPI_CPHA_BIT(x)      ((x) << 1 )
#define SPI_PRESCALE(x)       (x<<2)

#define TX_FIFO_EMPTY(regs)     ((readl(&(regs)->FIFO_STATUS) >> 0) & 1U)
// #define BUSY(regs)         ((readw(&(regs)->COMM_STATUS) >> 0) & 1U)
// Use 32-bit read even for 16-bit status
#define BUSY(regs) ((readl(&(regs)->COMM_STATUS) & 0x1U))


// #define TX_FIFO_EMPTY (SPI_Type*(address)) (SPI_TX_EMPTY && address->FIFO_STATUS)
// #define BUSY (SPI_Type*(address)) (SPI_BUSY && address->COMM_STATUS)

#define SPI_FIFO_TX_FULL(regs) ((readl(&(regs)->FIFO_STATUS) >> 8) & 1U)
#define SPI_FIFO_RX_EMPTY(regs)((readl(&(regs)->FIFO_STATUS) >> 9) & 1U)

// Register macros for your SPI_Type
#define SPI_TX_EMPTY(regs)     ((readl(&(regs)->FIFO_STATUS) >> 0) & 1U)
#define SPI_BUSY(regs)         ((readl(&(regs)->COMM_STATUS) >> 0) & 1U)
#define SPI_FIFO_TX_FULL(regs) ((readl(&(regs)->FIFO_STATUS) >> 8) & 1U)
#define SPI_FIFO_RX_EMPTY(regs)((readl(&(regs)->FIFO_STATUS) >> 9) & 1U)

#define SPI_CTRL_EN(x)          ((x) << 1)
#define SPI_CTRL_LSBFIRST(x)    ((x) << 2)
#define SPI_CTRL_COMM_MODE(x)   ((x) << 4)
#define SPI_CTRL_TOTAL_BITS_TX(x)((x) << 6)
#define SPI_CTRL_SCLK_OUTEN     BIT(22)
#define SPI_CTRL_NCS_OUTEN      BIT(23)
#define SPI_CTRL_MOSI_OUTEN     BIT(25)

#define SPI_CLK_PRESCALE(x)     (((x) & 0x3FFFU) << 2)
#define SPI_CLK_CPOL(x)         ((x) << 0)
#define SPI_CLK_CPHA(x)         ((x) << 1)

//uint8_t SPI_XFER_BEGIN 1 ;

// Platform data matching your DTS
struct mindgrove_spi_platdata {
    u32 max_hz;
    u32 spi_frequency;        // mindgrove,spi-frequency = <3500000>
    u32 lsb_first;            // mindgrove,lsb-first = <0>
    u32 communication_mode;   // mindgrove,communication-mode = <0x3>
    u32 cs_high;              // mindgrove,cs-high = <0>
    u32 cpha;                 // mindgrove,cpha = <0>
    u32 cpol;                 // mindgrove,cpol = <0>
    u32 fifo_depth;           // mindgrove,fifo-depth = <31>
    //SPI_Type __iomem *regs;
};

struct mindgrove_spi_priv {
    u32 ctrl_val;
    u32 clk_ctrl_val;
    SPI_Type __iomem *regs;
};

static void mindgrove_spi_cs_active(struct udevice *dev, uint cs);
static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs);

//If you dont pass virtual address Ill come and haunt you in your dreams.
// static int mindgrove_spi_cs_info(struct udevice *bus, uint cs,
//             struct spi_cs_info *info)
// {
//  struct mindgrove_spi_priv *priv = dev_get_priv(bus);

//  if (cs != 0 && cs !=1) {
//      dev_err(bus, "invalid chipselect %u\n", cs);
//      return -EINVAL;
//         //Very lame I know , but it's needed.
//  }

//  return 0;
// }

static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    if (cs > 1) {  // num-cs = <2>
        dev_err(bus, "invalid chipselect %u\n", cs);
        return -EINVAL;
    }
    return 0;
}


static int mindgrove_spi_of_to_plat(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    fdt_addr_t addr;

    plat->max_hz = dev_read_u32_default(bus, "spi-max-frequency", MAX_SPI_FREQ);
    
    // Mindgrove-specific from your DTS
    plat->spi_frequency = dev_read_u32_default(bus, "mindgrove,spi-frequency", 3500000);
    plat->lsb_first = dev_read_u32_default(bus, "mindgrove,lsb-first", 0);
    plat->communication_mode = dev_read_u32_default(bus, "mindgrove,communication-mode", 3);
    plat->cs_high = dev_read_u32_default(bus, "mindgrove,cs-high", 0);
    plat->cpha = dev_read_u32_default(bus, "mindgrove,cpha", 0);
    plat->cpol = dev_read_u32_default(bus, "mindgrove,cpol", 0);
    plat->fifo_depth = dev_read_u32_default(bus, "mindgrove,fifo-depth", 31);

    // addr = dev_read_addr(bus);

    // if (addr == FDT_ADDR_T_NONE)
    //     return -EINVAL;

    // //plat->regs = map_sysmem(addr, 0x1000);  // Map full register space
    // priv->regs =map_sysmem(addr, 0x100);

        printf("Mindgrove SPI: %uHz lsb=%u mode=0x%x fifo=%u\n",
           plat->spi_frequency, plat->lsb_first, plat->communication_mode, plat->fifo_depth);

    return 0;
}

static int mindgrove_spi_release_bus(struct udevice *dev)
{
    struct mindgrove_spi_priv *priv;
    struct udevice *bus = dev->parent;

    priv = dev_get_priv(bus);
    writel(0, &priv->regs->CTRL);
    priv->regs->CTRL_b.RX_FLUSH = 1;
    priv->regs->CTRL_b.RX_FLUSH = 0;

    return 0;
}

static void mindgrove_spi_sw_ncs_value (struct mindgrove_spi_priv *priv, bool active)
{
    uint8_t ncs_val = active ? 0 : 1;  // 0=assert, 1=deassert
    priv->regs->NCS_CTRL_b.NCS_SW = ncs_val;
}

static int mindgrove_spi_remove(struct udevice *dev)
{
    printf("End of madness thank you !\n");
    return 0;
}

static int mindgrove_spi_set_mode_1(struct udevice *bus, uint mode)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    //checking the values by simple xor
    if ((mode&0x01 ^ mode&0x02) ==1){
        //issue uhh
        return -EINVAL;
    }
    priv->regs->CLK_CTRL & SPI_CPHA_BIT(0);
    priv->regs->CLK_CTRL & SPI_CPOL_BIT(0);
    if (mode & SPI_CPHA)
        priv->regs->CLK_CTRL| SPI_CPHA_BIT(1);
    if (mode & SPI_CPOL)
        priv->regs->CLK_CTRL| SPI_CPOL_BIT(1);
    //debug("%s: control=%d, cs_pol=%d\n", __func__, reg, mode & SPI_CS_HIGH ? 1 : 0);

    return 0;
}

uint8_t Wait_Till_TX_Complete(struct udevice *dev) {
        struct udevice *bus = dev->parent;
        struct mindgrove_spi_priv *priv = dev_get_priv(bus);

        while (1) {
            // If TX FIFO is empty and SPI not busy, exit loop
            if (TX_FIFO_EMPTY(priv->regs) &&\
              !BUSY(priv->regs)) {
                break;
                //need to configure the macros accordingly
              }
        }
    
    /*status -> 00 - not busy, fifo not empty;  01 - not busy, fifo empty;
                10 - busy, fifo not empty;     11 - busy, fifo empty */
    uint8_t status = (TX_FIFO_EMPTY(priv->regs)) |\
             (BUSY(priv->regs) << 1);
    return status;
}

// Byte-at-a-time transfer (your 32-entry FIFO)
static int mindgrove_spi_xfer_byte_1(struct udevice *bus, 
                                  const u8 *tx, u8 *rx)
{
    struct mindgrove_spi_priv *priv= dev_get_priv(bus);;
    SPI_Type *spi = priv->regs;
    
    // Wait TX space (respect fifo-depth=31)
    while (SPI_FIFO_TX_FULL(spi)) asm volatile("nop");
    
    // TX data (0xFF for reads)
    spi->TX.data_8 = tx ? *tx : 0xFF;
    
    // Wait RX data
    while (SPI_FIFO_RX_EMPTY(spi)) asm volatile("nop");
    
    // RX data
    if (rx) *rx = spi->RX.data_8;
    
    return 0;
}

// Use 32-bit read even for 16-bit status
//wrong implementation
// #define BUSY(regs) ((readl(&(regs)->COMM_STATUS) & 0x1U)) 

// static int mindgrove_spi_xfer_byte(struct udevice *bus, const u8 *tx, u8 *rx)
// {
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     SPI_Type *spi = priv->regs;
    
//     // 1. Wait for TX FIFO space using 32-bit read
//     while ((readl(&spi->FIFO_STATUS) >> 8) & 1U) 
//         asm volatile("nop");
    
//     // 2. Write 32-bit word
//     writel(tx ? (u32)*tx : 0xFF, &spi->TX.data_32);
    
//     // 3. Wait for RX Data
//     while ((readl(&spi->FIFO_STATUS) >> 9) & 1U)
//         asm volatile("nop");
    
//     // 4. Read 32-bit word
//     if (rx) 
//         *rx = (u8)(readl(&spi->RX.data_32) & 0xFF);
    
//     return 0;
// }

static int mindgrove_spi_xfer_byte(struct udevice *bus, const u8 *tx, u8 *rx)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    SPI_Type *spi = priv->regs;
    ulong start_time;
    
    // This clears the "Busy" state (Bit 0) if it was hung
    writel(readl(&spi->CTRL) | BIT(3), &spi->CTRL); // RX_FLUSH
    writel(readl(&spi->CTRL) & ~BIT(3), &spi->CTRL);

    // Re-arm for 8 bits every time we call xfer_byte
    //uint32_t ctrl = SPI_CTRL_COMM_MODE(plat->communication_mode);
    u32 ctrl = readl(&spi->CTRL);
    // 2. Surgical update of bit counts (8 bits TX, 8 bits RX)
    ctrl &= ~((0xFF << 6) | (0xFF << 14)); 
    ctrl |= (8 << 6) | (8 << 14);
    ctrl |= BIT(1);
    
    // Ensure we are in Mode 0 for SD init (override the DT if necessary)
    ctrl &= ~(0x3 << 4); 
    ctrl |= (3 << 4);   // full duplex
    //ctrl |= BIT(1);

    writel(ctrl, &spi->CTRL);
    // 1. Wait for TX FIFO space with 100ms timeout
    
    start_time = get_timer(0);
    while (readl(&spi->FIFO_STATUS) & BIT(8)) { // TX_FIFO_FULL
        if (get_timer(start_time) > 300){
            printf("SPI Timeout: No TX data buffer space\n");
            printf("DEBUG: CTRL=0x%08x, STATUS=0x%08x, CLK=0x%08x\n", 
            readl(&spi->CTRL), readl(&spi->FIFO_STATUS), readl(&spi->CLK_CTRL));
            // EMERGENCY RESET: Toggle Enable to kill the Busy state
            writel(readl(&spi->CTRL) & ~BIT(1), &spi->CTRL);
            writel(readl(&spi->CTRL) | BIT(1), &spi->CTRL);
            return -ETIMEDOUT;
        }
    }

    // 2. Write 8-bit data using the specific 8-bit register alias
    //writeb(tx ? *tx : 0xFF, &spi->TX.data_8);
    writeb(tx ? *tx : 0xFF, &spi->TX.data_8);

    // 3. Wait for RX Data with 100ms timeout
    start_time = get_timer(0);
    while (readl(&spi->FIFO_STATUS) & BIT(9)) { // RX_FIFO_EMPTY
        if (get_timer(start_time) > 300) {
            printf("SPI Timeout: No RX data received\n");
            printf("DEBUG: CTRL=0x%08x, STATUS=0x%08x, CLK=0x%08x\n", 
            readl(&spi->CTRL), readl(&spi->FIFO_STATUS), readl(&spi->CLK_CTRL));
            return -ETIMEDOUT;
        }
    }

    // 4. Read 8-bit data
    // u8 val = readb(&spi->RX.data_8);
    // if (rx) *rx = val;
    if (rx) 
        *rx = (u8)(readb(&spi->RX.data_8));

    return 0;
}

static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    int ret;
    // u32 clock, spi_base_clk;
    // struct clk spi_clk;

    // ret = clk_get_by_name(bus, "spi", &spi_clk);
    // if (ret < 0) {
    //  dev_err(bus, "Can't get SPI clk: %d\n", ret);
    //  return ret;
    // }
    // spi_base_clk = clk_get_rate(&spi_clk);

  uint32_t prescaler;

  // Use DT default or override
  uint32_t freq = speed ? speed : plat->spi_frequency;
  freq = speed ? speed : 400000;
    if (freq > plat->max_hz) freq = plat->max_hz;
    
    prescaler = (CLOCK_FREQUENCY_BASE / freq) - 1;
    priv->clk_ctrl_val = SPI_CLK_PRESCALE(prescaler);

    priv->regs->CLK_CTRL  &= ~SPI_PRESCALE(0x3FFF);
    //clearing and setting the prescalar bits in the register
    priv->regs->CLK_CTRL |= SPI_PRESCALE(prescaler);
    
    debug("SPI speed: %uHz → prescaler=%u\n", freq, prescaler);
    printf("SPI: Setting speed to %u, Prescaler %u\n", speed, prescaler);
    return 0;

}

// static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen, const void *dout, void *din, unsigned long flags){
//   struct udevice *bus =dev->parent;
//   struct mindgrove_spi_priv *priv= dev_get_priv(bus);
//   struct mindgrove_spi_platdata *plat =dev_get_parent_plat(dev);
//   const u8*tx=dout;
//   u8 *rx = din;
//  uint bytes = bitlen / 8;
//  int ret = 0;

//  debug("%s: bus_num:%i cs:%i bitlen:%i bytes:%i flags:%lx\n", __func__,
//        priv->bus_num, slave_plat->cs[0], bitlen, bytes, flags);
// }

static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct dm_spi_slave_plat *slave = dev_get_parent_plat(dev);
    const u8 *tx = dout;
    u8 *rx = din;
    uint bytes = bitlen / 8;
    int ret;

    //if (flags & SPI_XFER_BEGIN){
    if(flags){
        mindgrove_spi_cs_active(dev, slave->cs[0]);
        //SPI_XFER_BEGIN=0;
    }

    if (bitlen % 8) {
        dev_err(dev, "Non-byte transfers unsupported\n");
        ret = -EINVAL;
        goto done;
    }

    // Flush RX FIFO
    priv->regs->CTRL_b.RX_FLUSH = 1;
    priv->regs->CTRL_b.RX_FLUSH = 0;

    //enable bit set 
    SPI_Type* spi = priv->regs;
    u32 ctrl = readl(&spi->CTRL);
    //ctrl |= (BIT(1)); //no enable bit set <3

    // Full duplex per mindgrove,communication-mode=3
    for (uint i = 0; i < bytes; i++) {
        ret = mindgrove_spi_xfer_byte(bus, tx ? &tx[i] : NULL, rx ? &rx[i] : NULL);
        if (ret) break;
    }

done:
    if (flags & SPI_XFER_END)
        mindgrove_spi_cs_inactive(dev, slave->cs[0]);
        
    return ret;
}

// A simple busy-loop that doesn't use the U-Boot timer driver
static void simple_delay(volatile int count)
{
    while (count--) {
        asm volatile(""); // Prevent compiler from optimizing out the loop
    }
}

static int mindgrove_spi_probe(struct udevice *bus)
{ 
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    //asm volatile ("ebreak");
    mindgrove_spi_of_to_plat(bus);
    // fdt_addr_t addr;
    // addr = dev_read_addr(bus);

    // if (addr == FDT_ADDR_T_NONE)
    //     return -EINVAL;

    //plat->regs = map_sysmem(addr, 0x1000);  // Map full register space
    //priv->regs =map_sysmem(addr, 0x100);

    //priv->regs = (void *)(ulong)dev_remap_addr(bus);
    printf("Entering into the probe function\n");
    //priv->regs = (void __iomem *)0x20000; 
    priv->regs = map_sysmem(0x20200, 0x100); 
    printf("SPI Probe: Virtual Base = %p\n", priv->regs);
    if (!priv->regs)
        return -ENODEV;
    printf("Bypassed OF translation. SPI Base: %p\n", priv->regs);
    // SPI_Type *spi = priv->regs;
    
    // // Reset SPI
    // writel(0, &spi->CTRL);
    // writel(0, &spi->CLK_CTRL);

    // spi->CTRL_b.RX_FLUSH = 1;
    // spi->CTRL_b.RX_FLUSH = 0;
    // uint32_t speed = plat->spi_frequency;  // 3.5MHz from DTS
    // uint32_t prescaler = (CLOCK_FREQUENCY_BASE / speed) - 1;
    // spi->CLK_CTRL_b.CLK_PRESCALAR = prescaler;
    // printf("Probe: set_speed(%uHz) prescaler=%u\n", speed, prescaler);
    
    // // 3. CALL set_mode() with DTS defaults
    // uint32_t ctrl = 0;
    // ctrl |= (0 << 0);                            // SLAVE_MODE=0 (master)
    // ctrl |= SPI_CTRL_EN(1);                      // EN=1
    // ctrl |= SPI_CTRL_LSBFIRST(plat->lsb_first);  // LSBFIRST=0
    // ctrl |= SPI_CTRL_COMM_MODE(plat->communication_mode);  // MODE=3
    // ctrl |= SPI_CTRL_SCLK_OUTEN;                 // SCLK output
    // ctrl |= SPI_CTRL_NCS_OUTEN;                  // NCS output  
    // ctrl |= SPI_CTRL_MOSI_OUTEN;                 // MOSI output
    
    // spi->CTRL = ctrl;
    // spi->CLK_CTRL_b.CLK_POLARITY = plat->cpol;   // CPOL=0
    // spi->CLK_CTRL_b.CLK_PHASE = plat->cpha;      // CPHA=0
    
    // priv->ctrl_val = ctrl;
    // priv->clk_ctrl_val = spi->CLK_CTRL;
    // printf("Probe: set_mode() ctrl=0x%x cpol=%u cpha=%u\n", ctrl, plat->cpol, plat->cpha);
    
    // // 4. NCS Software control (cs-high=0 → active low)
    // spi->NCS_CTRL_b.NCS_SELECT = 1;  // Software NCS
    // spi->NCS_CTRL_b.NCS_SW = 1;      // Inactive (high)
    
    // Construct CTRL register value
    u32 ctrl = 0;
    ctrl &= ~(1 << 0); // Master
    ctrl &= ~(1 << 1); // CLEAR of Enable
    ctrl &= ~(1<<2); //lsb first
    ctrl |= (3 << 4); // Full Duplex (11)
    ctrl |= (8 << 6); // TOTAL_BIT_TX = 8
    ctrl |= (8 << 14);// TOTAL_BIT_RX = 8
    ctrl |= (1 << 22) | (1 << 23) | (1 << 25); // Pins OutEn
    ctrl &= ~BIT(24);
    
    // Reset and Flush using writel

    printf("SPI: Attempting Reset (writel to 0x20000)...\n");
    //mdelay(10); // Give UART time to flush
    simple_delay(1000);
    writel(0, &priv->regs->CTRL);

    /* void __iomem *pinmux = map_sysmem(PINMUX0_BASE, 0x100);*/
    int spi_num=2;
    if(spi_num==2){
        //void __iomem *pinmux = (void __iomem *)PINMUX0_BASE;
        void __iomem *pinmux=map_sysmem(0x40400, 0x100); 
        printf("Enabling pin mux support\n");
        // writel(0, pinmux + (14 * 4)); // MUX14
        // writel(0, pinmux + (15 * 4)); // MUX15
        // writel(0, pinmux + (16 * 4)); // MUX16
        // writel(0, pinmux + (17 * 4)); 
        // SPI2 selection requires 0 (1 is GPIO)
    writel(0, pinmux + offsetof(PINMUX_Type, MUX14)); // MOSI
    writel(0, pinmux + offsetof(PINMUX_Type, MUX15)); // MISO
    writel(0, pinmux + offsetof(PINMUX_Type, MUX16)); // SCLK
    //writel(0, pinmux + offsetof(PINMUX_Type, MUX17)); // NCS
        printf("SPI: Configured Pin Mux for SPI2...\n");
    }
    
    printf("SPI: Attempting Flush...\n");
    //mdelay(10);
    simple_delay(1000);
    writel(BIT(3), &priv->regs->CTRL); // RX_FLUSH 
    
    writel(0, &priv->regs->CTRL);
    //writel(BIT(3), &priv->regs->CTRL); // RX_FLUSH bit
    //why are we fluching 2 times?
    writel(ctrl, &priv->regs->CTRL);   // Final Config
    
    
    debug("Probe: Mindgrove SPI probed at %p\n", priv->regs);
    return 0;
}

// static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
// {
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
//     priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 1 : 0;  // Active state
// }

static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
{
    struct udevice *bus = dev->parent;
    //struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    //priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 1 : 0;
    u32 ncs_reg=0;
    ncs_reg |= (1<<0); //ncs select=1
    ncs_reg &= ~(1<<1); //ncs_sw=0 active low
    //writel(BIT(0), &priv->regs->NCS_CTRL);
    //this can also be done
    writel(ncs_reg, &priv->regs->NCS_CTRL);
    printf("Enabled the chip select to 0");


}

static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    //struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    //priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 0 : 1;  // Inactive state
    u32 ncs_reg=0;
    ncs_reg |= (1<<0); //NCS Select =1 
    ncs_reg |= (1<<1);  //NCS_SW =1 de asserted
    writel(ncs_reg, &priv->regs->NCS_CTRL);

}

static int mindgrove_spi_claim_bus_1(struct udevice *dev)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(dev->parent);
    struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
    
    // Apply cached config
    writel(priv->ctrl_val | (1<<1), &priv->regs->CTRL);  // EN=1
    //first the enabling of the hardware

    writel(priv->ctrl_val, &priv->regs->CTRL);
    writel(priv->clk_ctrl_val, &priv->regs->CLK_CTRL);
    
    // Software NCS control (mindgrove,cs-high=0 → active low)
    writeb(plat->cs_high ? 0x3 : 0x2, &priv->regs->NCS_CTRL);
        // CS inactive initially
    priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
    priv->regs->NCS_CTRL_b.NCS_SW = 1;  // High (inactive)


    printf("SPI: Claimed bus - SD card active!\n");
    
    return 0;
}


static int mindgrove_spi_claim_bus(struct udevice *dev)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
    
    printf("SPI: Claiming bus strictly with 32-bit writes...\n");

    // 1. Enable SPI + Mode 1 + Master + Pins
    //u32 ctrl = (1 << 1) | (3 << 4) | (1 << 22) | (1 << 23) | (1 << 25);
    //u32 ctrl = (1 << 1) | (0 << 4) | (1 << 22) | (1 << 23) | (1 << 25);

    u32 ctrl = readl(&priv->regs->CTRL);
    //ctrl |= (8 << 6) | (8 << 14); // 8-bit mode
    printf("The issue value passed on till now : %x\n",ctrl);
    ctrl |= BIT(1)|BIT(22) | BIT(23) | BIT(25); 
    //u32 ctrl = BIT(1) | BIT(22) | BIT(23) | BIT(24) | BIT(25);
    ctrl &= ~BIT(24);
    ctrl |= (0x3 << 4); //enable Full duplex
    writel((BIT(3)|ctrl), &priv->regs->CTRL); // Flush RX
    // Immediatey replace by prev value <3
    simple_delay(100);
    writel(ctrl, &priv->regs->CTRL);

    // 3. Verify ENABLED
    if (!(readl(&priv->regs->CTRL) & BIT(1))) {
        printf("FATAL: SPI failed to enable! CTRL=0x%x\n", readl(&priv->regs->CTRL));
        return -EIO;
    }
    
    
    // 2. NCS Control: Software Select + Inactive High
    writel(0x3, &priv->regs->NCS_CTRL);

    // 3. Send 10 bytes of 0xFF (80 clock cycles) to "wake up" the card
    // Note: Do NOT call cs_active here.
    // u8 dummy = 0xFF;
    // for (int i = 0; i < 10; i++) {
    //     mindgrove_spi_xfer_byte(dev->parent, &dummy, NULL);
    // }

    //3. Send 10 dummy bytes (80 clocks)
    u8 dummy = 0xFF;
    for (int i = 0; i < 10; i++) {
        writeb(dummy, &priv->regs->TX.data_8);
        
        ulong start = get_timer(0);
        // Wait while RX FIFO is EMPTY (BIT 9 == 1)
        while (readl(&priv->regs->FIFO_STATUS) & BIT(9)) {
            if (get_timer(start) > 10) { // 10ms is plenty for 1 byte
                printf("SPI Hang at dummy byte %d. Check SCLK pin.\n", i);
                return -ETIMEDOUT;
            }
        }
        // Clear the byte from RX FIFO so BIT(9) becomes 1 again
        readb(&priv->regs->RX.data_8);
    }
    
    printf("SPI: Card synchronized with 80 dummy clocks.\n");

    return 0;
}
static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    // Start with DT defaults
    uint32_t ctrl = SPI_CTRL_COMM_MODE(plat->communication_mode);
    uint32_t clk_ctrl = SPI_CLK_CPOL(plat->cpol) | SPI_CLK_CPHA(plat->cpha);
    ctrl |= SPI_CTRL_LSBFIRST(plat->lsb_first);
    ctrl |= SPI_CTRL_SCLK_OUTEN | SPI_CTRL_NCS_OUTEN | SPI_CTRL_MOSI_OUTEN;
    //ctrl |= SPI_CTRL_EN(1);
    
    // Runtime overrides
    if (mode & SPI_LSB_FIRST) ctrl |= SPI_CTRL_LSBFIRST(1);
    if (mode & SPI_CPHA) clk_ctrl |= SPI_CLK_CPHA(1);
    if (mode & SPI_CPOL) clk_ctrl |= SPI_CLK_CPOL(1);
    
    priv->ctrl_val = ctrl;
    priv->clk_ctrl_val |= clk_ctrl;
    
    printf("SPI mode: ctrl=0x%x clk_ctrl=0x%x\n", ctrl, clk_ctrl);
    return 0;
}


// static const struct spi_controller_mem_ops mindgrove_spi_mem_ops = {


//  .exec_op = mindgrove_spi_exec_op,


// };

static const struct dm_spi_ops mindgrove_spi_ops = {
    .claim_bus   = mindgrove_spi_claim_bus,
    .release_bus = mindgrove_spi_release_bus,
    .xfer        = mindgrove_spi_xfer,
    .set_speed   = mindgrove_spi_set_speed,
    .set_mode    = mindgrove_spi_set_mode,
    .cs_info     = mindgrove_spi_cs_info,
};


static const struct udevice_id mindgrove_spi_ids[] = {
    { .compatible = "mindgrove,secure-iot-spi" },
    { .compatible = "mindgrove,spi" },
    { }
};

U_BOOT_DRIVER(mindgrove_spi) = {
    .name           = "mindgrove_spi",
    .id             = UCLASS_SPI,
    .of_match       = mindgrove_spi_ids,
    .ops            = &mindgrove_spi_ops,
    .of_to_plat     = mindgrove_spi_of_to_plat,
    .probe          = mindgrove_spi_probe,
    .plat_auto      = sizeof(struct mindgrove_spi_platdata),
    .priv_auto      = sizeof(struct mindgrove_spi_priv),
    //.per_child_auto = sizeof(struct dm_spi_slave_platdata),
};