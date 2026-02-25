// SPDX-License-Identifier: GPL-2.0+
/*
 * Mindgrove SPI controller driver for U-Boot - MMC Working Version
 * Copyright (C) 2026 Mindgrove Technologies
 */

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

#define MINDGROVE_SPI_TIMEOUT_US 1000000
#define MINDGROVE_SPI_MAX_FREQ   35000000
#define CLOCK_FREQUENCY_BASE     30000000U

/* Register offsets - MATCH YOUR HARDWARE */
#define SPI_REG_CTRL        0x00
#define SPI_REG_CLK_CTRL    0x04
#define SPI_REG_FIFO_STATUS 0x14
#define SPI_REG_COMM_STATUS 0x18
#define SPI_REG_NCS_CTRL    0x1C

/* CTRL bits - FROM YOUR WORKING LOGS */
#define SPI_CTRL_EN              BIT(1)
#define SPI_CTRL_RX_FLUSH        BIT(3)
#define SPI_CTRL_COMM_MODE(x)    ((x) << 4)
#define SPI_CTRL_TOTAL_BITS_TX(x) ((x) << 6)
#define SPI_CTRL_TOTAL_BITS_RX(x) ((x) << 14)
#define SPI_CTRL_SCLK_OUTEN      BIT(22)
#define SPI_CTRL_NCS_OUTEN       BIT(23)
#define SPI_CTRL_MOSI_OUTEN      BIT(25)

/* FIFO_STATUS bits */
#define FIFO_STATUS_TX_FULL      BIT(8)
#define FIFO_STATUS_RX_EMPTY     BIT(9)

/* CLK_CTRL bits */
#define CLK_CTRL_PRESCALE_MASK   GENMASK(15, 2)
#define CLK_CTRL_PRESCALE(x)     ((x) << 2)

struct mindgrove_spi_priv {
    void __iomem *regs;
    u32 fifo_depth;
    u32 input_clk_hz;
    u32 ctrl_val;
};

/* ★ CLEAN CS CONTROL - WORKING VERSION ★ */
static void mindgrove_spi_cs_active(struct udevice *dev, uint cs)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
    writel(0x1, priv->regs + SPI_REG_NCS_CTRL);  // NCS_SELECT=1, NCS_SW=0
    printf("Enabled the chip select to 0\n");
}

static void mindgrove_spi_cs_inactive(struct udevice *dev, uint cs)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
    writel(0x3, priv->regs + SPI_REG_NCS_CTRL);  // NCS_SELECT=1, NCS_SW=1
}

/* ★ SIMPLE WAIT COMPLETE - NO TIMEOUTS ★ */
static int mindgrove_spi_wait_tx_space(struct mindgrove_spi_priv *priv)
{
    while (readl(priv->regs + SPI_REG_FIFO_STATUS) & FIFO_STATUS_TX_FULL)
        udelay(1);
    return 0;
}

static int mindgrove_spi_wait_rx_data(struct mindgrove_spi_priv *priv)
{
    while (readl(priv->regs + SPI_REG_FIFO_STATUS) & FIFO_STATUS_RX_EMPTY)
        udelay(1);
    return 0;
}

/* ★ CORE XFER - IDENTICAL TO WORKING VERSION ★ */
static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    const u8 *tx = dout;
    u8 *rx = din;
    uint bytes = bitlen / 8;
    int i;

    if (bitlen % 8) {
        dev_err(dev, "Non-byte transfers unsupported\n");
        return -EINVAL;
    }

    /* CS control */
    if (flags & SPI_XFER_BEGIN)
        mindgrove_spi_cs_active(dev, 0);
    if (flags & SPI_XFER_END)
        mindgrove_spi_cs_inactive(dev, 0);

    /* ★ NO CTRL TOUCHING IN XFER - LET PREP HANDLE IT ★ */
    for (i = 0; i < bytes; i++) {
        /* Wait TX space */
        mindgrove_spi_wait_tx_space(priv);
        
        /* Send byte */
        u8 tx_byte = tx ? tx[i] : 0xFF;
        writeb(tx_byte, priv->regs + 0x08);  // TX_DATA
        
        /* Wait RX */
        mindgrove_spi_wait_rx_data(priv);
        
        /* Read RX */
        if (rx)
            rx[i] = readb(priv->regs + 0x0C);  // RX_DATA
    }

    return 0;
}

/* ★ PERFECT SPEED SETTING - MATCHES YOUR LOGS ★ */
static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    uint32_t prescaler = (CLOCK_FREQUENCY_BASE / speed) - 1;
    
    /* Update prescaler */
    u32 clk_ctrl = readl(priv->regs + SPI_REG_CLK_CTRL);
    clk_ctrl &= ~CLK_CTRL_PRESCALE_MASK;
    clk_ctrl |= CLK_CTRL_PRESCALE(prescaler);
    writel(clk_ctrl, priv->regs + SPI_REG_CLK_CTRL);
    
    printf("SPI: Setting speed to %u, Prescaler %u\n", speed, prescaler);
    return 0;
}

/* ★ CLEAN CLAIM_BUS - NO FATAL ERRORS ★ */
static int mindgrove_spi_claim_bus(struct udevice *dev)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev->parent);
    printf("SPI: Claiming bus strictly with 32-bit writes...\n");
    
    /* Verify SPI already configured from probe */
    u32 ctrl = readl(priv->regs + SPI_REG_CTRL);
    printf("CTRL=0x%08x\n", ctrl);
    
    /* CS inactive */
    writel(0x3, priv->regs + SPI_REG_NCS_CTRL);
    return 0;
}

static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    if (cs > 1)
        return -EINVAL;
    return 0;
}

/* ★ PROVEN PROBE - YOUR WORKING CONFIGURATION ★ */
static int mindgrove_spi_probe(struct udevice *bus)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    
    /* Map registers */
    priv->regs = map_sysmem(0x20200, 0x100);
    if (!priv->regs)
        return -ENODEV;
    
    printf("SPI Probe: Base=%p\n", priv->regs);
    
    /* ★ YOUR EXACT WORKING SEQUENCE ★ */
    writel(0, priv->regs + SPI_REG_CTRL);           // Reset
    udelay(100);
    
    /* Pinmux for SPI2 */
    void __iomem *pinmux = map_sysmem(0x40400, 0x100);
    writel(0, pinmux + offsetof(PINMUX_Type, MUX14)); // MOSI
    writel(0, pinmux + offsetof(PINMUX_Type, MUX15)); // MISO
    writel(0, pinmux + offsetof(PINMUX_Type, MUX16)); // SCLK
    printf("SPI: Pinmux configured\n");
    
    /* Flush */
    writel(SPI_CTRL_RX_FLUSH, priv->regs + SPI_REG_CTRL);
    udelay(100);
    
    /* ★ YOUR WORKING CTRL=0x2c20230 ★ */
    u32 ctrl = 0;
    ctrl |= (3 << 4);        // Full duplex
    ctrl |= (8 << 6);        // 8 TX bits
    ctrl |= (8 << 14);       // 8 RX bits
    ctrl |= SPI_CTRL_SCLK_OUTEN;
    ctrl |= SPI_CTRL_NCS_OUTEN;
    ctrl |= SPI_CTRL_MOSI_OUTEN;
    ctrl &= ~BIT(24);        // MISO input
    
    writel(ctrl, priv->regs + SPI_REG_CTRL);
    printf("Probe: CTRL final=0x%08x ✓\n", readl(priv->regs + SPI_REG_CTRL));
    
    /* Default CS inactive */
    writel(0x3, priv->regs + SPI_REG_NCS_CTRL);
    
    priv->fifo_depth = 32;
    priv->input_clk_hz = CLOCK_FREQUENCY_BASE;
    
    return 0;
}

static const struct dm_spi_ops mindgrove_spi_ops = {
    .claim_bus   = mindgrove_spi_claim_bus,
    .xfer        = mindgrove_spi_xfer,
    .set_speed   = mindgrove_spi_set_speed,
    .cs_info     = mindgrove_spi_cs_info,
};

static const struct udevice_id mindgrove_spi_ids[] = {
    { .compatible = "mindgrove,secure-iot-spi" },
    { .compatible = "mindgrove,spi" },
    { }
};

U_BOOT_DRIVER(mindgrove_spi) = {
    .name = "mindgrove_spi",
    .id = UCLASS_SPI,
    .of_match = mindgrove_spi_ids,
    .ops = &mindgrove_spi_ops,
    .probe = mindgrove_spi_probe,
    .priv_auto = sizeof(struct mindgrove_spi_priv),
};
