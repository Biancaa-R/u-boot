// SPDX-License-Identifier: GPL-2.0+
#include <dm.h>
#include <clk.h>
#include <linux/delay.h>
#include <spi.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <dm/device_compat.h>
#include <linux/ioport.h>
#include "secure_iot.h" // Contains SPI_Type with EXACT bit positions

#define CLOCK_FREQUENCY_BASE 30000000U  // ← FIXED: DTS osc=30MHz, NOT 70MHz
#define MAX_SPI_FREQ         35000000U

struct mindgrove_spi_platdata {
    u32 spi_frequency;
    u32 lsb_first;
    u32 communication_mode;
    u32 cs_high;
    u32 cpha;
    u32 cpol;
    u32 clk_rate;
};

struct mindgrove_spi_priv {
    SPI_Type __iomem *regs;
};

/* ============================================================================
   HARDWARE HELPER FUNCTIONS - FULL REGISTER WRITES ONLY
   ============================================================================ */

/**
 * Set Chip Select - CRITICAL: Bitfields crash, use FULL register writes
 * NCS_CTRL: bit0=NCS_SELECT(1=software), bit1=NCS_SW(0=active,1=inactive)
 */
static void mindgrove_spi_set_cs(struct mindgrove_spi_priv *priv, bool active, bool cs_high)
{
    u32 ncs_ctrl = 0x2;  // bit1=1 (NCS_SELECT=software control)
    
    if (active)
        ncs_ctrl |= (cs_high ? 0x3 : 0x2);  // NCS_SW = cs_high ? 1:0
    else
        ncs_ctrl |= (cs_high ? 0x2 : 0x3);  // NCS_SW = cs_high ? 0:1
    
    writeb(ncs_ctrl, &priv->regs->NCS_CTRL);  // ← FULL REGISTER WRITE
}

/**
 * Wait for SPI transaction complete - uses hardware status register
 */
static int mindgrove_spi_wait_ready(SPI_Type *regs)
{
    unsigned long timeout = get_timer(0) + 100; // 100ms timeout

    while (readw(&regs->COMM_STATUS) & 0x1) {  // BUSY=bit0
        if (get_timer(0) > timeout)
            return -ETIMEDOUT;
    }
    return 0;
}

/* ============================================================================
   U-BOOT DRIVER MODEL CALLBACKS
   ============================================================================ */

/**
 * Parse DTS properties → platform data
 * Uses standard SPI properties + Mindgrove custom fallbacks
 */
static int mindgrove_spi_of_to_plat(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    printf("[SPI_DEBUG] of_to_plat %s\n", bus->name);
    
    /* Standard SPI properties FIRST */
    plat->spi_frequency = dev_read_u32_default(bus, "spi-max-frequency", 3500000);
    plat->cpha = dev_read_u32_default(bus, "spi-phase", 0);
    plat->cpol = dev_read_u32_default(bus, "spi-polarity", 0);
    plat->lsb_first = dev_read_u32_default(bus, "spi-lsb-first", 0);
    plat->cs_high = dev_read_u32_default(bus, "cs-high", 0);
    plat->communication_mode = dev_read_u32_default(bus, "mindgrove,communication-mode", 3);
    
    printf("SPI platdata: freq=%uHz mode=%u lsb=%u\n", 
           plat->spi_frequency, plat->communication_mode, plat->lsb_first);
    return 0;
}

/**
 * PROBE - Hardware Initialization (WHERE IT HANGS)
 * CRITICAL: FULL REGISTER WRITES ONLY - NO BITFIELDS!
 */

static int mindgrove_spi_probe_2(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct clk clk;
    int ret;
    
    printf("=== MINDGROVE SPI PROBE START ===\n");
    
    priv->regs = dev_remap_addr_index(bus, 0);

        /* TEST 1: Read raw pointer (NO structure) */
    // volatile uint32_t *base = (uint32_t*)0x20000;
    // volatile uint32_t *test_reg = (volatile uint32_t *)(base + 0x0);
    // printf("Test reg ptr: %p\n", test_reg);
    
    // /* TEST 2: Read first 4 bytes */
    // printf("Raw read[0]: 0x%08x\n", readl(test_reg));
    
    // /* TEST 3: Write/read pattern */
    // printf("Write test...\n");
    // writel(0xDEADBEEF, test_reg);
    // printf("Readback: 0x%08x\n", readl(test_reg));


    printf("SPI regs mapped: %p\n", priv->regs);
    
    /* CLOCK FIRST - ALREADY WORKS */
    ret = clk_get_by_index(bus, 0, &clk);
    if (!ret) {
        clk_enable(&clk);
        plat->clk_rate = clk_get_rate(&clk);
        printf("Clock enabled: %lu Hz\n", plat->clk_rate);
    } else {
        plat->clk_rate = CLOCK_FREQUENCY_BASE;
    }
    
    /* ========================================================
       CRITICAL: READ BEFORE WRITE - Check hardware state
       ======================================================== */
    uint32_t ctrl_val = *(volatile uint32_t *)&priv->regs->CTRL;
    printf("CTRL raw read: 0x%08x\n", ctrl_val);
    printf(" CTRL before any writes: 0x%08x\n", readl(&priv->regs->CTRL));
    printf(" CLK_CTRL before: 0x%08x\n", readl(&priv->regs->CLK_CTRL));
    
    /* TRY 1: NO RESET - Just configure */
    printf("1. Skip reset, set clock divider...\n");
    u32 prescaler = (plat->clk_rate / plat->spi_frequency) - 1;
    u32 clk_ctrl = (prescaler & 0x3FFF) << 16;
    writel(clk_ctrl, &priv->regs->CLK_CTRL);
    printf("   CLK_CTRL set: 0x%08x\n", readl(&priv->regs->CLK_CTRL));
    
    /* TRY 2: Enable WITHOUT clearing CTRL */
    printf("2. Enable controller...\n");
    u32 ctrl = readl(&priv->regs->CTRL);  // Preserve existing bits!
    ctrl |= 0x2;  // JUST set EN=bit1
    writel(ctrl, &priv->regs->CTRL);
    printf(" CTRL enabled: 0x%08x\n", readl(&priv->regs->CTRL));
    
    printf(" === SPI READY === \n");
    return 0;
}

static int mindgrove_spi_probe_1(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct clk clk;
    int ret;
    
    printf("=== MINDGROVE SPI PROBE START ===\n");
    
    /* 1. Map registers */
    priv->regs = dev_remap_addr_index(bus, 0);
    if (!priv->regs) {
        printf("❌ SPI: remap FAILED\n");
        return -ENOMEM;
    }
    printf("✅ SPI regs mapped: %p\n", priv->regs);
    
    /* ====================================================
       CRITICAL: CLOCK FIRST - BEFORE ANY REGISTER WRITE!
       ==================================================== */
    ret = clk_get_by_index(bus, 0, &clk);
    if (!ret) {
        printf("🔄 Enabling SPI clock...\n");
        ret = clk_enable(&clk);
        if (ret) {
            printf("⚠️  clk_enable FAILED\n");
            return ret;
        }
        plat->clk_rate = clk_get_rate(&clk);
        printf("✅ Clock enabled: %lu Hz\n", plat->clk_rate);
    } else {
        printf("⚠️  No clock phandle - SPI clock assumed ON\n");
        plat->clk_rate = CLOCK_FREQUENCY_BASE;
    }
    
    /* READ BEFORE WRITE - Verify hardware responds */
    printf("🔍 CTRL before reset: 0x%08x\n", readl(&priv->regs->CTRL));
    
    /* 2. NOW safe to reset - clock is running */
    printf("2. Reset CTRL...\n");
    writel(0x00000000, &priv->regs->CTRL);
    udelay(10);  // Critical settle time
    
    /* 3. Verify reset worked */
    printf("✅ CTRL after reset: 0x%08x\n", readl(&priv->regs->CTRL));
    
    /* Rest of init... */
    printf("✅ SPI INIT SUCCESS\n");
    return 0;
}

/* SEPARATE HW INIT */
static void mindgrove_spi_init_hw(struct udevice *bus)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    printf("=== SPI HW INIT ===\n");
    
    /* 1. Reset sequence */
    writel(0x0, &priv->regs->CTRL);           // Full reset
    writel(0x8, &priv->regs->CTRL);           // RX_FLUSH bit 3
    udelay(1);
    writel(0x0, &priv->regs->CTRL);           // Clear flush
    
    /* 2. SINGLE prescaler calculation */
    u32 prescaler = (plat->clk_rate / plat->spi_frequency) - 1;
    printf("Prescaler: %u (clk=%uHz / freq=%uHz)\n", 
           prescaler, plat->clk_rate, plat->spi_frequency);
    
    /* 3. ONE CLK_CTRL write - CONSISTENT SHIFT */
    u32 clk_ctrl = (prescaler & 0x3FFF) << 16;  // Bits 16-29 (your hardware)
    writel(clk_ctrl, &priv->regs->CLK_CTRL);
    printf("CLK_CTRL: 0x%08x\n", readl(&priv->regs->CLK_CTRL));
    
    /* 4. Enable controller */
    u32 ctrl = readl(&priv->regs->CTRL);
    ctrl |= 0x2;  // EN=bit1
    writel(ctrl, &priv->regs->CTRL);
    printf("CTRL enabled: 0x%08x\n", readl(&priv->regs->CTRL));
    
    /* 5. SETUP CHIP SELECT - NCS SOFTWARE CONTROL */
    writeb(0x2, &priv->regs->NCS_CTRL);  // NCS_SELECT=1 (software), NCS_SW=1 (inactive)
    printf("NCS_CTRL init: 0x%02x\n", readb(&priv->regs->NCS_CTRL));

    printf("✅ HW init done\n");
}


/**
 * SEPARATE HARDWARE INIT - All register writes here (like UART style)
 */
#define MINDGROVE_SPI_CLK_CTRL_PRESCALAR_SHIFT 2
#define MINDGROVE_SPI_CLK_CTRL_PRESCALAR_MASK GENMASK(15, 2)

static int mindgrove_spi_probe(struct udevice *bus)
{
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct clk clk;
    int ret;
    
    printf("=== SPI PROBE ===\n");
    
    /* UART METHOD - PROVEN WORKING */
    priv->regs = (SPI_Type *)devfdt_get_addr(bus);
    if (!priv->regs) return -ENODEV;
    printf("✅ SPI regs: %p\n", priv->regs);
    
    /* Clock */
    ret = clk_get_by_index(bus, 0, &clk);
    plat->clk_rate = ret ? 30000000U : clk_get_rate(&clk);
    if (!ret) clk_enable(&clk);
    mindgrove_spi_init_hw(bus);
    printf("✅ Probe done: %u Hz\n", plat->clk_rate);
    return 0;
}



/**
 * SPI DATA TRANSFER - Byte banging with 32-entry FIFO
 * CRITICAL: NO BITFIELDS - FULL REGISTER STATUS CHECKS
 */
static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                             const void *dout, void *din, unsigned long flags)
{
    struct udevice *bus = dev->parent;
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    const u8 *tx = dout;
    u8 *rx = din;
    uint bytes = bitlen / 8;
    
    printf("SPI xfer: %u bytes\n", bytes);
    
    if (bitlen % 8) return -EINVAL;
    
    // CS control
    if (flags & SPI_XFER_BEGIN)
        mindgrove_spi_set_cs(priv, true, plat->cs_high);
    
    // Per-byte full-duplex transfer (mindgrove,communication-mode=3)
    for (uint i = 0; i < bytes; i++) {
        // Wait TX space (32-entry FIFO)
        while ((readl(&priv->regs->FIFO_STATUS) >> 8) & 1) ;  // TX_FULL=bit8
        
        // Send byte
        priv->regs->TX.data_8 = tx ? tx[i] : 0xFF;
        
        // Wait RX data
        while ((readl(&priv->regs->FIFO_STATUS) >> 9) & 1) ;  // RX_EMPTY=bit9
        
        // Receive byte
        if (rx) rx[i] = priv->regs->RX.data_8;
    }
    
    // Wait completion
    mindgrove_spi_wait_ready(priv->regs);
    
    if (flags & SPI_XFER_END)
        mindgrove_spi_set_cs(priv, false, plat->cs_high);
        
    return 0;
}

/* Standard U-Boot SPI ops */
static int mindgrove_spi_set_speed(struct udevice *bus, uint speed)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    struct mindgrove_spi_platdata *plat = dev_get_plat(bus);
    
    if (speed > MAX_SPI_FREQ) speed = plat->spi_frequency;
    u32 prescaler = (CLOCK_FREQUENCY_BASE / speed) - 1;
    u32 clk_ctrl = (readl(&priv->regs->CLK_CTRL) & ~0x3FFF0000UL) | (prescaler << 16);
    writel(clk_ctrl, &priv->regs->CLK_CTRL);
    
    debug("SPI speed: %uHz prescaler=%u\n", speed, prescaler);
    return 0;
}

static int mindgrove_spi_set_mode(struct udevice *bus, uint mode)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(bus);
    u32 ctrl = readl(&priv->regs->CTRL);
    u32 clk_ctrl = readl(&priv->regs->CLK_CTRL);
    
    // Update mode bits safely
    ctrl &= ~(1<<2); ctrl |= ((mode & SPI_LSB_FIRST) ? (1<<2) : 0);
    clk_ctrl &= ~0x3UL; clk_ctrl |= ((mode & SPI_CPOL) ? 1 : 0);
    clk_ctrl |= ((mode & SPI_CPHA) ? 2 : 0);
    
    writel(ctrl, &priv->regs->CTRL);
    writel(clk_ctrl, &priv->regs->CLK_CTRL);
    return 0;
}

static int mindgrove_spi_cs_info(struct udevice *bus, uint cs, struct spi_cs_info *info)
{
    return (cs > 0) ? -EINVAL : 0;  // Single CS=0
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
