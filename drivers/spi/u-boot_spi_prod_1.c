// SPDX-License-Identifier: GPL-2.0+
#include <dm.h>
#include <spi.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <dm/device_compat.h>
#include <linux/ioport.h>    // devm_ioremap()
#include "secure_iot.h" // Assumed to contain the SPI_Type definition

#define CLOCK_FREQUENCY_BASE 70000000U
#define MAX_SPI_FREQ         35000000U

struct mindgrove_spi_platdata {
    u32 spi_frequency;
    u32 lsb_first;
    u32 communication_mode;
    u32 cs_high;
    u32 cpha;
    u32 cpol;
};

struct mindgrove_spi_priv {
    SPI_Type __iomem *regs;
};

/* --- Hardware Helpers --- */

static void mindgrove_spi_set_cs(struct mindgrove_spi_priv *priv, bool active, bool cs_high)
{
    // NCS_SELECT = 1 (Software control)
    priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
    
    // If active and active-low (cs_high=0), NCS_SW should be 0
    // If active and active-high (cs_high=1), NCS_SW should be 1
    if (active)
        priv->regs->NCS_CTRL_b.NCS_SW = cs_high ? 1 : 0;
    else
        priv->regs->NCS_CTRL_b.NCS_SW = cs_high ? 0 : 1;
}

static int mindgrove_spi_wait_ready(SPI_Type *regs)
{
    unsigned long timeout = get_timer(0) + 100; // 100ms timeout

    while (regs->COMM_STATUS_b.BUSY) {
        if (get_timer(0) > timeout)
            return -ETIMEDOUT;
    }
    return 0;
}

/* --- Driver Model Ops --- */

// static int mindgrove_spi_of_to_plat(struct udevice *bus)
// {
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     printf("\n[SPI_DEBUG] Entered of_to_plat for %s\n", bus->name);
//     plat->spi_frequency = dev_read_u32_default(bus, "mindgrove,spi-frequency", 3500000);
//     plat->lsb_first = dev_read_u32_default(bus, "mindgrove,lsb-first", 0);
//     plat->communication_mode = dev_read_u32_default(bus, "mindgrove,communication-mode", 3);
//     plat->cs_high = dev_read_u32_default(bus, "mindgrove,cs-high", 0);
//     plat->cpha = dev_read_u32_default(bus, "mindgrove,cpha", 0);
//     plat->cpol = dev_read_u32_default(bus, "mindgrove,cpol", 0);

//     return 0;
// }

static int mindgrove_spi_of_to_plat(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    printf("[SPI_DEBUG] of_to_plat %s\n", bus->name);
    
    /* Standard SPI properties */
    plat->spi_frequency = dev_read_u32_default(bus, "spi-max-frequency", 3500000);
    plat->cpha = dev_read_u32_default(bus, "spi-phase", 0);
    plat->cpol = dev_read_u32_default(bus, "spi-polarity", 0);
    plat->lsb_first = dev_read_u32_default(bus, "spi-lsb-first", 0);
    plat->cs_high = 0;  // Default active low
    plat->communication_mode = 0;  // Mode 0 default
    
    // /* Fallback to your custom props */
    // if (!plat->spi_frequency)
    //     plat->spi_frequency = dev_read_u32_default(bus, "mindgrove,spi-frequency", 3500000);
        
    printf("SPI freq=%u cpha=%u cpol=%u\n", plat->spi_frequency, plat->cpha, plat->cpol);
    return 0;
}


// static int mindgrove_spi_probe(struct udevice *bus)
// {
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     printf("SPI PROBE: %s seq=%d\n", dev->name, dev->seq);

//     fdt_addr_t addr = dev_read_addr(bus);
//     if (addr == FDT_ADDR_T_NONE) {
//         debug("SPI: No address found in DT\n");
//         return -EINVAL;
//     }

//     priv->regs = (void *)(ulong)dev_remap_addr(bus);
//     if (!priv->regs)
//         return -ENODEV;

//     // Reset Hardware
//     priv->regs->CTRL = 0;
//     priv->regs->CTRL_b.RX_FLUSH = 1;
//     priv->regs->CTRL_b.RX_FLUSH = 0;

//     // Initial Setup from Platdata
//     u32 prescaler = (CLOCK_FREQUENCY_BASE / plat->spi_frequency) - 1;
//     priv->regs->CLK_CTRL_b.CLK_PRESCALAR = (prescaler & 0x3FFF);
//     priv->regs->CLK_CTRL_b.CLK_POLARITY = plat->cpol;
//     priv->regs->CLK_CTRL_b.CLK_PHASE = plat->cpha;

//     // Ensure NCS is de-asserted
//     mindgrove_spi_set_cs(priv, false, plat->cs_high);

//     return 0;
// }

// static int mindgrove_spi_probe(struct udevice *bus)
// {
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
//     printf("=== SPI PROBE START ===\n");
    
//     /* 1. Get base address from DTS */
//     fdt_addr_t addr = dev_read_addr(bus);
//     if (addr == FDT_ADDR_T_NONE) {
//         printf("SPI: No reg property\n");
//         return -EINVAL;
//     }
//     printf("SPI base addr: 0x%llx\n", addr);  // Should print 0x20000
    
//     /* 2. Map registers PROPERLY */
//     priv->regs = devm_ioremap(bus, addr, 0x100);
//     if (!priv->regs) {
//         printf("SPI: ioremap(0x%llx) FAILED\n", addr);
//         return -ENOMEM;
//     }
//     printf("SPI regs mapped: %p\n", priv->regs);
    
//     /* 3. Reset controller */
//     writel(0x0, &priv->regs->CTRL);
//     writel(0x1, &priv->regs->CTRL_b.RX_FLUSH);
//     writel(0x0, &priv->regs->CTRL_b.RX_FLUSH);
    
//     /* 4. Basic clock setup */
//     u32 prescaler = (CLOCK_FREQUENCY_BASE / plat->spi_frequency) - 1;
//     writel(prescaler & 0x3FFF, &priv->regs->CLK_CTRL_b.CLK_PRESCALAR);
    
//     printf("=== SPI PROBE SUCCESS ===\n");
//     return 0;
// }

#include <asm/io.h>  // Already have this ✓

// static int mindgrove_spi_probe(struct udevice *bus)
// {
//     struct mindgrove_spi_priv *priv = dev_get_priv(bus);
//     struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
//     printf("=== SPI PROBE START ===\n");
//     printf("spi probe %s\n",bus->name);
//     // priv->regs = dev_remap_addr_index(bus, 0);
//     // if (!priv->regs) return -ENOMEM;
//     // printf("SPI regs: %p\n", priv->regs);
//     fdt_addr_t addr = dev_read_addr(bus);
//     if(addr == FDT_ADDR_T_NONE){
//         printf("SPI: No reg property\n");
//         return -EINVAL;
//     }
//     printf("SPI base : 0x%lx\n",addr);
//     priv->regs=devm_ioremap(bus,addr,0x100);
//     if(!priv->regs){
//         printf("SPI :ioremap failed\n");
//         return -ENOMEM;
//     }
//     printf("SPI regs mapped: %p\n", priv->regs);
    
//     //     priv->regs = dev_remap_addr_index(bus, 0);
//     // if (!priv->regs) {
//     //     printf("SPI: dev_remap_addr_index(0) FAILED\n");
//     //     return -ENOMEM;
//     // }
//     // printf("SPI regs mapped: %p\n", priv->regs);
//     /* FULL REGISTER WRITES ONLY */

//     //enable spi clock:
//     struct clk clk;
//     if(!clk_get_by_index(bus,0,&clk)){
//         clk_enable(&clk);
//         printf("SPI clock enabled\n");
//     }
//     writel(0x0, &priv->regs->CTRL);              // Reset
//     udelay(10);
//     writel(0x1, &priv->regs->CTRL_b.RX_FLUSH);
//     writel(0x0, &priv->regs->CTRL_b.RX_FLUSH);
//     writel(0x80000001, &priv->regs->CTRL);       // EN=1
    
//     /* Clock - 30MHz DTS, not 70MHz */
//     u32 prescaler = (30000000U / plat->spi_frequency) - 1;
//     writel(prescaler & 0x3FFF, &priv->regs->CLK_CTRL);
    
//     printf("SPI ENABLED: prescaler=0x%x\n", prescaler);
//     return 0;
// }

static int mindgrove_spi_probe_old(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    printf("=== SPI PROBE START ===\n");
    
    /* 1. Map registers - U-Boot standard */
    priv->regs = dev_remap_addr_index(bus, 0);
    if (!priv->regs) {
        printf("SPI: remap FAILED\n");
        return -ENOMEM;
    }
    printf("SPI regs: %p\n", priv->regs);
    
    /* 2. Reset - FULL REGISTER WRITES ONLY */
    writel(0x0, &priv->regs->CTRL);
    writel(0x2, &priv->regs->CTRL);  // RX_FLUSH bit = 1
    writel(0x0, &priv->regs->CTRL);  // RX_FLUSH bit = 0
    
    /* 3. Clock setup - 30MHz DTS clock */
    u32 prescaler = (30000000U / plat->spi_frequency) - 1;
    writel(prescaler & 0x3FFF, &priv->regs->CLK_CTRL);
    
    /* 4. Enable controller */
    u32 ctrl = 0x80000001 | (plat->communication_mode << 4);  // EN=1
    writel(ctrl, &priv->regs->CTRL);
    
    printf("SPI PROBE SUCCESS: %uHz prescaler=%u\n", plat->spi_frequency, prescaler);
    return 0;
}

static int mindgrove_spi_probe(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    printf("=== SPI PROBE START ===\n");
    
    /* 1. Map registers */
    priv->regs = dev_remap_addr_index(bus, 0);
    if (!priv->regs) {
        printf("SPI: remap FAILED\n");
        return -ENOMEM;
    }
    printf("SPI regs: %p\n", priv->regs);
    
    /* 2. Reset */
    writel(0x0, &priv->regs->CTRL);
    
    /* 3. RX_FLUSH = bit 3 (your 0x2 was bit 1 - WRONG!) */
    writel(0x8, &priv->regs->CTRL);   // RX_FLUSH=1 (bit 3)
    writel(0x0, &priv->regs->CTRL);   // RX_FLUSH=0
    
    /* 4. Clock setup - CLK_PRESCALAR bits 16-29 */
    u32 prescaler = (30000000U / plat->spi_frequency) - 1;
    u32 clk_ctrl = (prescaler & 0x3FFF) << 16;  // Bits 16-29
    writel(clk_ctrl, &priv->regs->CLK_CTRL);
    
    /* 5. Enable controller - EXACT BITS */
    u32 ctrl = 0;
    ctrl |= (0 << 0);                            // SLAVE_MODE=0 (master)
    ctrl |= (1 << 1);                            // EN=1 (bit 1)
    ctrl |= (plat->lsb_first << 2);              // LSBFIRST (bit 2)
    ctrl |= (plat->communication_mode << 4);     // COMM_MODE bits 4-5
    ctrl |= (1 << 22);                           // SCLK_OUTEN (bit 22)
    ctrl |= (1 << 23);                           // NCS_OUTEN (bit 23)  
    ctrl |= (1 << 25);                           // MOSI_OUTEN (bit 25)
    
    writel(ctrl, &priv->regs->CTRL);
    
    /* 6. CLK polarity/phase - bits 0-1 */
    u32 clk_ctrl_final = (readl(&priv->regs->CLK_CTRL) & ~0x3) | 
                        (plat->cpol << 0) | (plat->cpha << 1);
    writel(clk_ctrl_final, &priv->regs->CLK_CTRL);
    
    /* 7. NCS software control */
    writeb(0x3, &priv->regs->NCS_CTRL);  // NCS_SELECT=1, NCS_SW=1 (inactive)
    
    printf("SPI PROBE SUCCESS: %uHz ctrl=0x%x clk=0x%x\n", 
           plat->spi_frequency, ctrl, clk_ctrl_final);
    return 0;
}


static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct dm_spi_slave_plat *slave = dev_get_parent_plat(dev);
    
    const u8 *tx_ptr = dout;
    u8 *rx_ptr = din;
    uint bytes = bitlen / 8;

    if (bitlen % 8) return -EINVAL;

    if (flags & SPI_XFER_BEGIN)
        mindgrove_spi_set_cs(priv, true, plat->cs_high);

    // Set Master Mode and Enable
    priv->regs->CTRL_b.SLAVE_MODE = 0;
    priv->regs->CTRL_b.COMM_MODE = plat->communication_mode;
    priv->regs->CTRL_b.SCLK_OUTEN = 1;
    priv->regs->CTRL_b.MOSI_OUTEN = 1;
    priv->regs->CTRL_b.EN = 1;

    for (uint i = 0; i < bytes; i++) {
        // Wait for TX Room
        while (priv->regs->FIFO_STATUS_b.TX_FIFO_FULL) ;
        
        // Write byte (using union Data TX)
        priv->regs->TX.data_8 = tx_ptr ? tx_ptr[i] : 0xFF;

        // Wait for RX Data
        while (priv->regs->FIFO_STATUS_b.RX_FIFO_EMPTY) ;

        // Read byte
        if (rx_ptr) rx_ptr[i] = priv->regs->RX.data_8;
        else (void)priv->regs->RX.data_8; // Dummy read to clear FIFO
    }

    mindgrove_spi_wait_ready(priv->regs);

    if (flags & SPI_XFER_END)
        mindgrove_spi_set_cs(priv, false, plat->cs_high);

    return 0;
}

static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    if (speed > MAX_SPI_FREQ) speed = MAX_SPI_FREQ;

    u32 prescaler = (CLOCK_FREQUENCY_BASE / speed) - 1;
    priv->regs->CLK_CTRL_b.CLK_PRESCALAR = (prescaler & 0x3FFF);
    
    return 0;
}

static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    priv->regs->CLK_CTRL_b.CLK_POLARITY = (mode & SPI_CPOL) ? 1 : 0;
    priv->regs->CLK_CTRL_b.CLK_PHASE = (mode & SPI_CPHA) ? 1 : 0;
    priv->regs->CTRL_b.LSBFIRST = (mode & SPI_LSB_FIRST) ? 1 : 0;

    return 0;
}

static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    return (cs > 0) ? -EINVAL : 0;
}

static const struct dm_spi_ops mindgrove_spi_ops = {
    .xfer        = mindgrove_spi_xfer,
    .set_speed   = mindgrove_spi_set_speed,
    .set_mode    = mindgrove_spi_set_mode,
    .cs_info     = mindgrove_spi_cs_info,
};

static const struct udevice_id mindgrove_spi_ids[] = {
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
};