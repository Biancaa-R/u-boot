// SPDX-License-Identifier: GPL-2.0+
/*
 * Mindgrove SPI controller driver for U-Boot (EXACT MADMAN COPY)
 * Copyright (C) 2025 Mindgrove Technologies Private Limited
 */

#include <dm.h>
#include <dm/device_compat.h>
#include <malloc.h>
#include <spi.h>
#include <spi-mem.h>
#include <wait_bit.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/log2.h>
#include <clk.h>

#define MINDGROVE_SPI_MAX_CS 4
#define MINDGROVE_SPI_DEFAULT_DEPTH 32
#define MINDGROVE_SPI_DEFAULT_BITS 8
#define MINDGROVE_SPI_TIMEOUT_US 1000000
#define MINDGROVE_SPI_MAX_FREQ 35000000

#define NCS_ENABLE 1
#define NCS_DISABLE 0


#define MINDGROVE_SPI_REG_CTRL        0x00    /* CTRL        - uint32_t */
#define MINDGROVE_SPI_REG_CLK_CTRL    0x04    /* CLK_CTRL    - uint32_t */
#define MINDGROVE_SPI_REG_TX          0x08    /* TX          - Data     */
#define MINDGROVE_SPI_REG_RX          0x0C    /* RX          - Data     */
#define MINDGROVE_SPI_REG_INTR_EN     0x10    /* INTR_EN     - uint32_t */
#define MINDGROVE_SPI_REG_FIFO_STATUS 0x14    /* FIFO_STATUS - uint32_t */
#define MINDGROVE_SPI_REG_COMM_STATUS 0x18    /* COMM_STATUS - uint16_t */
#define MINDGROVE_SPI_REG_NCS_CTRL    0x1C    /* NCS_CTRL    - uint8_t  */

/* CTRL register bit definitions - EXACT MADMAN */
#define MINDGROVE_SPI_CTRL_SLAVE_MODE(x) ((x) << 0)
#define MINDGROVE_SPI_CTRL_EN(x) ((x) << 1)
#define MINDGROVE_SPI_CTRL_LSBFIRST(x) ((x) << 2)
#define MINDGROVE_SPI_CTRL_RX_FLUSH(x) ((x) << 3)
#define MINDGROVE_SPI_CTRL_COMM_MODE(x) ((x) << 4)
#define MINDGROVE_SPI_CTRL_TOTAL_BIT_TX(x) ((x) << 6)
#define MINDGROVE_SPI_CTRL_TOTAL_BIT_RX(x) ((x) << 14)
#define MINDGROVE_SPI_CTRL_SCLK_OUTEN BIT(22)
#define MINDGROVE_SPI_CTRL_NCS_OUTEN BIT(23)
#define MINDGROVE_SPI_CTRL_MOSI_OUTEN BIT(25)

/* CLK_CTRL register bit definitions */
#define MINDGROVE_SPI_CLK_CTRL_POLARITY BIT(0)
#define MINDGROVE_SPI_CLK_CTRL_PHASE BIT(1)
#define MINDGROVE_SPI_CLK_CTRL_PRESCALAR_SHIFT 2
#define MINDGROVE_SPI_CLK_CTRL_PRESCALAR_MASK GENMASK(15, 2)
#define MINDGROVE_SPI_CLK_CTRL_SETUP_SHIFT 16
#define MINDGROVE_SPI_CLK_CTRL_HOLD_SHIFT 24

/* FIFO_STATUS register bit definitions */
#define MINDGROVE_SPI_FIFO_STATUS_TX_EMPTY BIT(0)
#define MINDGROVE_SPI_FIFO_STATUS_TX_FULL BIT(8)
#define MINDGROVE_SPI_FIFO_STATUS_RX_EMPTY BIT(9)

/* COMM_STATUS register bit definitions */
#define MINDGROVE_SPI_COMM_STATUS_BUSY BIT(0)

/* NCS_CTRL register bit definitions */
#define MINDGROVE_SPI_NCS_CTRL_SELECT(x) ((x) << 0)
#define MINDGROVE_SPI_NCS_CTRL_SW(x) ((x) << 1)

#define MINDGROVE_SPI_COMM_MODE_FULL_DUPLEX 3

struct mindgrove_spi {
    void __iomem *base;        // EXACT MADMAN - __iomem *
    u32 fifo_depth;
    u32 bits_per_word;
    u32 input_clk_hz;
    u32 spi_freq;
    u32 comm_mode;
    u16 prescaler;
    u8 num_cs;
};

/* EXACT MADMAN FUNCTIONS - NO CHANGES */
static int mindgrove_spi_cs_control(struct mindgrove_spi *spi,
                                   struct dm_spi_slave_plat *slave_plat,
                                   bool enable)
{
    u8 ncs_ctrl = readb(spi->base + MINDGROVE_SPI_REG_NCS_CTRL);
    ncs_ctrl &= ~MINDGROVE_SPI_NCS_CTRL_SW(1);

    if (enable) {
        if (!(slave_plat->mode & SPI_CS_HIGH))
            ncs_ctrl |= MINDGROVE_SPI_NCS_CTRL_SW(1);
    } else {
        if (slave_plat->mode & SPI_CS_HIGH)
            ncs_ctrl |= MINDGROVE_SPI_NCS_CTRL_SW(1);
    }
    writeb(ncs_ctrl, spi->base + MINDGROVE_SPI_REG_NCS_CTRL);
    return 0;
}

static int mindgrove_spi_wait_complete(struct mindgrove_spi *spi)
{
    u32 timeout = MINDGROVE_SPI_TIMEOUT_US;
    while (timeout--) {
        u32 fifo_status = readl(spi->base + MINDGROVE_SPI_REG_FIFO_STATUS);
        u16 comm_status = readw(spi->base + MINDGROVE_SPI_REG_COMM_STATUS);
        if ((fifo_status & MINDGROVE_SPI_FIFO_STATUS_TX_EMPTY) &&
            !(comm_status & MINDGROVE_SPI_COMM_STATUS_BUSY))
            return 0;
        udelay(1);
    }
    return -ETIMEDOUT;
}

static void mindgrove_spi_prep(struct mindgrove_spi *spi)
{
    u32 ctrl = MINDGROVE_SPI_CTRL_COMM_MODE(MINDGROVE_SPI_COMM_MODE_FULL_DUPLEX) |
               MINDGROVE_SPI_CTRL_TOTAL_BIT_TX(8) |
               MINDGROVE_SPI_CTRL_TOTAL_BIT_RX(8) |
               MINDGROVE_SPI_CTRL_SCLK_OUTEN |
               MINDGROVE_SPI_CTRL_NCS_OUTEN |
               MINDGROVE_SPI_CTRL_MOSI_OUTEN |
               MINDGROVE_SPI_CTRL_EN(1);
    writel(ctrl, spi->base + MINDGROVE_SPI_REG_CTRL);
}

static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi *spi = dev_get_priv(bus);
    struct dm_spi_slave_plat *slave_plat = dev_get_parent_plat(dev);
    u32 remaining_len = bitlen / 8;
    int ret;
    const u8 *tx_ptr = dout;
    u8 *rx_ptr = din;
    
    if (bitlen % 8) return -EINVAL;
    
    mindgrove_spi_prep(spi);
    
    if (flags & SPI_XFER_BEGIN) {
        ret = mindgrove_spi_cs_control(spi, slave_plat, true);
        if (ret) return ret;
    }
    
    for (uint i = 0; i < remaining_len; i++) {
        u8 tx_data = tx_ptr ? tx_ptr[i] : 0xFF;
        
        while (readl(spi->base + MINDGROVE_SPI_REG_FIFO_STATUS) & 
               MINDGROVE_SPI_FIFO_STATUS_TX_FULL);
        writeb(tx_data, spi->base + MINDGROVE_SPI_REG_TX);
        
        while (readl(spi->base + MINDGROVE_SPI_REG_FIFO_STATUS) & 
               MINDGROVE_SPI_FIFO_STATUS_RX_EMPTY);
        if (rx_ptr) rx_ptr[i] = readb(spi->base + MINDGROVE_SPI_REG_RX);
    }
    
    ret = mindgrove_spi_wait_complete(spi);
    if (ret) return ret;
    
    if (flags & SPI_XFER_END)
        mindgrove_spi_cs_control(spi, slave_plat, false);
    
    return 0;
}

static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi *spi = dev_get_priv(bus);
    u32 prescaler = (spi->input_clk_hz / speed) - 1;
    
    if ((spi->input_clk_hz / (prescaler + 1)) > MINDGROVE_SPI_MAX_FREQ)
        return -EINVAL;
    
    u32 clk_ctrl = readl(spi->base + MINDGROVE_SPI_REG_CLK_CTRL);
    clk_ctrl &= ~MINDGROVE_SPI_CLK_CTRL_PRESCALAR_MASK;
    clk_ctrl |= (prescaler << MINDGROVE_SPI_CLK_CTRL_PRESCALAR_SHIFT);
    writel(clk_ctrl, spi->base + MINDGROVE_SPI_REG_CLK_CTRL);
    spi->spi_freq = speed;
    return 0;
}

static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
{
    struct mindgrove_spi *spi = dev_get_priv(bus);
    u32 clk_ctrl = readl(spi->base + MINDGROVE_SPI_REG_CLK_CTRL);
    
    clk_ctrl &= ~(MINDGROVE_SPI_CLK_CTRL_POLARITY | MINDGROVE_SPI_CLK_CTRL_PHASE);
    if (mode & SPI_CPHA) clk_ctrl |= MINDGROVE_SPI_CLK_CTRL_PHASE;
    if (mode & SPI_CPOL) clk_ctrl |= MINDGROVE_SPI_CLK_CTRL_POLARITY;
    writel(clk_ctrl, spi->base + MINDGROVE_SPI_REG_CLK_CTRL);
    
    if (mode & SPI_LSB_FIRST) {
        u32 ctrl = readl(spi->base + MINDGROVE_SPI_REG_CTRL) | 
                   MINDGROVE_SPI_CTRL_LSBFIRST(1);
        writel(ctrl, spi->base + MINDGROVE_SPI_REG_CTRL);
    }
    
    u8 ncs_ctrl = readb(spi->base + MINDGROVE_SPI_REG_NCS_CTRL) | 
                  MINDGROVE_SPI_NCS_CTRL_SELECT(1);
    if (mode & SPI_CS_HIGH) ncs_ctrl |= MINDGROVE_SPI_NCS_CTRL_SW(1);
    writeb(ncs_ctrl, spi->base + MINDGROVE_SPI_REG_NCS_CTRL);
    return 0;
}

// static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
// {
//     struct mindgrove_spi *spi = dev_get_priv(bus);
//     if (cs >= spi->num_cs) return -EINVAL;
//     return 0;
// }
static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    printf("CS_INFO: cs=%u\n", cs);
    
    /* ONLY CS0 VALID - NO struct members needed! */
    if (cs != 0) {
        printf("Invalid CS %u\n", cs);
        return -EINVAL;
    }
    
    printf("✅ CS0 VALID\n");
    return 0;  // SUCCESS - struct untouched
}


/* EXACT MADMAN HW INIT */
static void mindgrove_spi_init_hw(struct mindgrove_spi *spi)
{
    spi->num_cs = MINDGROVE_SPI_MAX_CS;  // ← CRITICAL: SETS num_cs=4 BEFORE cs_info()
    
    /* Disable + flush */
    writel(0, spi->base + MINDGROVE_SPI_REG_CTRL);
    writel(MINDGROVE_SPI_CTRL_RX_FLUSH(1), spi->base + MINDGROVE_SPI_REG_CTRL);
    writel(0, spi->base + MINDGROVE_SPI_REG_CTRL);
    
    /* Default setup/hold */
    writel((1 << MINDGROVE_SPI_CLK_CTRL_SETUP_SHIFT) | 
           (1 << MINDGROVE_SPI_CLK_CTRL_HOLD_SHIFT),
           spi->base + MINDGROVE_SPI_REG_CLK_CTRL);
    
    /* NCS software control */
    writeb(MINDGROVE_SPI_NCS_CTRL_SELECT(1), spi->base + MINDGROVE_SPI_REG_NCS_CTRL);
}

/* EXACT MADMAN PROBE - dev_remap_addr() */
static int mindgrove_spi_probe_1(struct udevice *bus)
{
    asm volatile ("mv s0, sp");
    struct mindgrove_spi *spi = dev_get_priv(bus);

    /* MADMAN MAPPING - dev_remap_addr() */
    spi->base = (void __iomem *)(ulong)dev_remap_addr(bus);
    if (!spi->base) return -ENODEV;

    /* MADMAN DEFAULTS */
    spi->fifo_depth = dev_read_u32_default(bus, "mindgrove,fifo-depth", 32);
    spi->bits_per_word = dev_read_u32_default(bus, "mindgrove,max-bits-per-word", 8);
    spi->input_clk_hz = 50000000;  /* MADMAN DEFAULT 50MHz */
    spi->spi_freq = dev_read_u32_default(bus, "spi-max-frequency", 35000000);

    printf("MADMAN: base=%p clk=%uHz\n", spi->base, spi->input_clk_hz);
    printf("Testing SPI Write to %p...\n", spi->base);
    writel(0, spi->base + MINDGROVE_SPI_REG_CTRL); 
    printf("SPI Write Success!\n");
    /* CRITICAL: init_hw() sets num_cs=4 BEFORE cs_info() */
    mindgrove_spi_init_hw(spi);
    
    return 0;
}

static int mindgrove_spi_probe(struct udevice *bus)
{
    struct mindgrove_spi *spi = dev_get_priv(bus);

    /* 1. Map Address - Use the same method as UART */
    spi->base = (void __iomem *)devfdt_get_addr(bus);
    if (!spi->base) return -ENODEV;

    /* 2. Clock Setup - Try to get the clock like UART does */
    struct clk clk;
    if (!clk_get_by_index(bus, 0, &clk)) {
        clk_enable(&clk);
        spi->input_clk_hz = clk_get_rate(&clk);
    } else {
        spi->input_clk_hz = 50000000; 
    }

    /* 3. DO NOT do a test writel here. Go straight to Init HW */
    printf("SPI Init: base=%p clk=%uHz\n", spi->base, spi->input_clk_hz);
    
    /* Ensure init_hw uses ONLY writel */
    mindgrove_spi_init_hw(spi);
    
    return 0;
}

/* EXACT MADMAN OPS */
static const struct dm_spi_ops mindgrove_spi_ops = {
    .xfer        = mindgrove_spi_xfer,
    .set_speed   = mindgrove_spi_set_speed,
    .set_mode    = mindgrove_spi_set_mode,
    .cs_info     = mindgrove_spi_cs_info,
};

/* EXACT MADMAN IDS */
static const struct udevice_id mindgrove_spi_ids[] = {
    { .compatible = "mindgrove,spi" },
    { }
};

/* EXACT MADMAN DRIVER - NO of_to_plat! */
U_BOOT_DRIVER(mindgrove_spi) = {
    .name = "mindgrove_spi",
    .id = UCLASS_SPI,
    .of_match = mindgrove_spi_ids,
    .ops = &mindgrove_spi_ops,
    .priv_auto = sizeof(struct mindgrove_spi),
    .probe = mindgrove_spi_probe,  // ← NO of_to_plat = CRITICAL!
};
