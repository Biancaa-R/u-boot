// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * S-Mode SPI driver for Mindgrove Secure IoT SoC (OpenSBI)
 */
#include <dm.h>
#include <spi.h>
#include <dm/device_compat.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include "secure_iot.h"
#include <mapmem.h>

#define MAX_SPI_FREQ      35000000U
#define CLOCK_FREQUENCY_BASE 70000000U
#define SPI_TIMEOUT_MS    100

/* SPI macros (unchanged - safe for S-mode) */
#define TX_FIFO_EMPTY(regs)     ((readl(&(regs)->FIFO_STATUS) >> 0) & 1U)
#define BUSY(regs)              ((readw(&(regs)->COMM_STATUS) >> 0) & 1U)
#define SPI_FIFO_TX_FULL(regs)  ((readl(&(regs)->FIFO_STATUS) >> 8) & 1U)
#define SPI_FIFO_RX_EMPTY(regs) ((readl(&(regs)->FIFO_STATUS) >> 9) & 1U)

#define SPI_CTRL_EN(x)          ((x) << 1)
#define SPI_CTRL_LSBFIRST(x)    ((x) << 2)
#define SPI_CTRL_COMM_MODE(x)   ((x) << 4)
#define SPI_CTRL_SCLK_OUTEN     BIT(22)
#define SPI_CTRL_NCS_OUTEN      BIT(23)
#define SPI_CTRL_MOSI_OUTEN     BIT(25)
#define SPI_CLK_PRESCALE(x)     (((x) & 0x3FFFU) << 2)
#define SPI_CLK_CPOL(x)         ((x) << 0)
#define SPI_CLK_CPHA(x)         ((x) << 1)

struct mindgrove_spi_platdata {
    u32 max_hz;
    u32 spi_frequency;
    u32 lsb_first;
    u32 communication_mode;
    u32 cs_high;
    u32 cpha;
    u32 cpol;
    u32 fifo_depth;
};

struct mindgrove_spi_priv {
    u32 ctrl_val;
    u32 clk_ctrl_val;
    SPI_Type *regs;  // S-mode pointer (NO __iomem)
};

/* S-Mode safe CS control */
static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    if (!priv->regs) return;
    priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
    priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 1 : 0;
}

static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    if (!priv->regs) return;
    priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
    priv->regs->NCS_CTRL_b.NCS_SW = plat->cs_high ? 0 : 1;
}

/* S-Mode safe byte transfer */
static int mindgrove_spi_xfer_byte(struct udevice *bus, const u8 *tx, u8 *rx)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    SPI_Type *spi = priv->regs;
    
    if (!spi) return -ENODEV;
    
    while (SPI_FIFO_TX_FULL(spi)) barrier();
    spi->TX.data_8 = tx ? *tx : 0xFF;
    
    while (SPI_FIFO_RX_EMPTY(spi)) barrier();
    if (rx) *rx = spi->RX.data_8;
    
    return 0;
}

/* S-Mode SPI transfer */
static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct dm_spi_slave_plat *slave = dev_get_parent_plat(dev);
    const u8 *tx = dout;
    u8 *rx = din;
    uint bytes = bitlen / 8;
    int ret = 0;

    if (!priv->regs) return -ENODEV;

    if (flags & SPI_XFER_BEGIN)
        mindgrove_spi_cs_active(dev, slave->cs[0]);

    if (bitlen % 8) {
        dev_err(dev, "Non-byte transfers unsupported\n");
        ret = -EINVAL;
        goto done;
    }

    // Flush RX FIFO (safe in S-mode)
    priv->regs->CTRL_b.RX_FLUSH = 1;
    priv->regs->CTRL_b.RX_FLUSH = 0;

    for (uint i = 0; i < bytes; i++) {
        ret = mindgrove_spi_xfer_byte(bus, tx ? &tx[i] : NULL, rx ? &rx[i] : NULL);
        if (ret) break;
    }

done:
    if (flags & SPI_XFER_END)
        mindgrove_spi_cs_inactive(dev, slave->cs[0]);
    
    return ret;
}

/* S-Mode platform data parsing */
static int mindgrove_spi_of_to_plat(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    plat->max_hz = dev_read_u32_default(bus, "spi-max-frequency", MAX_SPI_FREQ);
    plat->spi_frequency = dev_read_u32_default(bus, "mindgrove,spi-frequency", 3500000);
    plat->lsb_first = dev_read_u32_default(bus, "mindgrove,lsb-first", 0);
    plat->communication_mode = dev_read_u32_default(bus, "mindgrove,communication-mode", 3);
    plat->cs_high = dev_read_u32_default(bus, "mindgrove,cs-high", 0);
    plat->cpha = dev_read_u32_default(bus, "mindgrove,cpha", 0);
    plat->cpol = dev_read_u32_default(bus, "mindgrove,cpol", 0);
    plat->fifo_depth = dev_read_u32_default(bus, "mindgrove,fifo-depth", 31);
    
    printf("S-Mode SPI platdata: %uHz mode=0x%x\n", 
           plat->spi_frequency, plat->communication_mode);
    return 0;
}

/* 🚨 S-MODE SAFE PROBE - NO CRASHES */
static int mindgrove_spi_probe(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    printf("🔥 S-Mode SPI PROBE START\n");
    
    /* S-Mode: Direct address pointer (NO map_sysmem!) */
    priv->regs = (SPI_Type *)dev_read_addr_ptr(bus);
    if (!priv->regs) {
        printf("S-Mode SPI: No valid address\n");
        return -EINVAL;
    }
    
    printf("S-Mode SPI phys=%p\n", priv->regs);
    
    /* Cache config (NO hardware writes in probe!) */
    uint32_t prescaler = (CLOCK_FREQUENCY_BASE / plat->spi_frequency) - 1;
    priv->clk_ctrl_val = SPI_CLK_PRESCALE(prescaler) | 
                        SPI_CLK_CPOL(plat->cpol) | SPI_CLK_CPHA(plat->cpha);
    
    priv->ctrl_val = SPI_CTRL_LSBFIRST(plat->lsb_first) |
                     SPI_CTRL_COMM_MODE(plat->communication_mode) |
                     SPI_CTRL_SCLK_OUTEN | SPI_CTRL_NCS_OUTEN | SPI_CTRL_MOSI_OUTEN;
    
    printf("🔥 S-Mode SPI READY @ %p ctrl=0x%x clk=0x%x\n", 
           priv->regs, priv->ctrl_val, priv->clk_ctrl_val);
    
    return 0;
}

/* S-Mode bus operations */
static int mindgrove_spi_claim_bus(struct udevice *dev)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    if (!priv->regs) return -ENODEV;
    
    /* Apply cached config */
    writel(priv->ctrl_val, &priv->regs->CTRL);
    writel(priv->clk_ctrl_val, &priv->regs->CLK_CTRL);
    
    priv->regs->NCS_CTRL_b.NCS_SELECT = 1;
    priv->regs->NCS_CTRL_b.NCS_SW = 1;  // Inactive
    
    printf("S-Mode SPI: Bus claimed!\n");
    return 0;
}

static int mindgrove_spi_release_bus(struct udevice *dev)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    if (!priv->regs) return 0;
    
    writel(0, &priv->regs->CTRL);
    priv->regs->CTRL_b.RX_FLUSH = 1;
    priv->regs->CTRL_b.RX_FLUSH = 0;
    
    return 0;
}

static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    if (!priv->regs) return -ENODEV;
    
    uint32_t freq = speed ? speed : plat->spi_frequency;
    if (freq > plat->max_hz) freq = plat->max_hz;
    
    uint32_t prescaler = (CLOCK_FREQUENCY_BASE / freq) - 1;
    priv->clk_ctrl_val = SPI_CLK_PRESCALE(prescaler);
    
    writel(priv->clk_ctrl_val, &priv->regs->CLK_CTRL);
    debug("S-Mode SPI speed: %uHz prescaler=%u\n", freq, prescaler);
    return 0;
}

static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    if (!priv->regs) return -ENODEV;
    
    uint32_t clk_ctrl = 0;
    if (mode & SPI_CPHA) clk_ctrl |= SPI_CLK_CPHA(1);
    if (mode & SPI_CPOL) clk_ctrl |= SPI_CLK_CPOL(1);
    
    priv->clk_ctrl_val |= clk_ctrl;
    writel(priv->clk_ctrl_val, &priv->regs->CLK_CTRL);
    
    return 0;
}

static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    if (cs > 1) return -EINVAL;
    return 0;
}

static const struct dm_spi_ops mindgrove_spi_ops = {
    .claim_bus = mindgrove_spi_claim_bus,
    .release_bus = mindgrove_spi_release_bus,
    .xfer = mindgrove_spi_xfer,
    .set_speed = mindgrove_spi_set_speed,
    .set_mode = mindgrove_spi_set_mode,
    .cs_info = mindgrove_spi_cs_info,
};

static const struct udevice_id mindgrove_spi_ids[] = {
    { .compatible = "mindgrove,secure-iot-spi" },
    { }
};

U_BOOT_DRIVER(mindgrove_spi) = {
    .name = "mindgrove_spi_smode",
    .id = UCLASS_SPI,
    .of_match = mindgrove_spi_ids,
    .ops = &mindgrove_spi_ops,
    .of_to_plat = mindgrove_spi_of_to_plat,
    .probe = mindgrove_spi_probe,
    .plat_auto = sizeof(struct mindgrove_spi_platdata),
    .priv_auto = sizeof(struct mindgrove_spi_priv),
};
