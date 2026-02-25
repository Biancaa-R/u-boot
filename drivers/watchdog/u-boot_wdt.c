// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Mindgrove Secure IoT SoC Watchdog Timer Driver
 *
 * Author: Biancaa Ramesh <biancaaamesh@gmail.com>
 * Based on: Analog Devices WDT (adi_wdt.c)
 */

// #include <common.h>
#include <clk.h>
#include <dm.h>
#include <wdt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/bitops.h>  /* Add for bit manipulation */

#define WD_CYCLES_REG_OFFSET    0x00
#define CONTROL_REG_OFFSET      0x08  
#define RESET_CYCLES_REG_OFFSET 0x10

#define WDT_ENABLE_BIT          0
#define WDT_RESET_INT_BIT       1
#define WDT_SOFT_RESET_BIT      2

#define WDT_CONTROL_DISABLE     0
#define WDT_CONTROL_RESET_MODE  BIT(WDT_RESET_INT_BIT)    /* 0b10 */
#define WDT_CONTROL_SOFT_RESET  (BIT(WDT_RESET_INT_BIT) | BIT(WDT_SOFT_RESET_BIT)) /* 0b110 */


#define WD_CYCLES_REG_ADDR		0x40500
#define CONTROL_REG_ADDR		0x40508
#define RESET_CYCLES_REG_ADDR	0x40510

#define WDT_ENABLE_MASK   0x0001
#define WDT_DISABLE_MASK  0xFFFE

#define WATCHDOG_EN 			1<<0
#define RESET_INTERRUPT_MODE	1<<1
#define SOFT_RESET				1<<2


#define INTERRUPT_MODE			1
#define SOFT_RESET_MODE			7
#define RESET_MODE				3

struct mindgrove_wdt_priv {
	void __iomem *base;
	void __iomem *control;
	void __iomem *wd_cycles;
	void __iomem *reset_cycles;
	struct clk clk;
};

/* Disable the watchdog */
static void mindgrove_wdt_disable(struct mindgrove_wdt_priv *priv)
{
    u16 val = readw(priv->base + CONTROL_REG_OFFSET);
    val &= ~BIT(WDT_ENABLE_BIT);
    writew(val, priv->base + CONTROL_REG_OFFSET);
}

/* Enable the watchdog in reset mode */
static void mindgrove_wdt_enable(struct mindgrove_wdt_priv *priv, u32 mode)
{
    u16 val = readw(priv->base + CONTROL_REG_OFFSET);
    val &= ~BIT(WDT_ENABLE_BIT);  /* Ensure disabled first */
    val |= mode;
    writew(val, priv->base + CONTROL_REG_OFFSET);
    val |= BIT(WDT_ENABLE_BIT);   /* Now enable */
    writew(val, priv->base + CONTROL_REG_OFFSET);
}

static int mindgrove_wdt_start(struct udevice *dev, u64 timeout_ms, ulong flags)
{
    struct mindgrove_wdt_priv *priv = dev_get_priv(dev);
    ulong clock_rate = clk_get_rate(&priv->clk);
    u32 wcycles, rcycles = 0x1000;

    if (!clock_rate)
        clock_rate = 30000000; /* Fallback:UART freq */

    wcycles = (u32)((timeout_ms * clock_rate) / 1000ULL);

    mindgrove_wdt_disable(priv);
    writel(wcycles, priv->base + WD_CYCLES_REG_OFFSET);
    writew(rcycles, priv->base + RESET_CYCLES_REG_OFFSET);
    mindgrove_wdt_enable(priv, WDT_CONTROL_RESET_MODE);

    return 0;
}

/*Initial setting of u64 clock_rate;
if (clk_get_rate(&priv->clk, &clock_rate))

replaced by the function call:
ulong clock_rate = clk_get_rate(&priv->clk);
if (!clock_rate)  // 0 means error/invalid 

Due to the number of passed input arguments to the function.
*/

/* Reset (kick) the watchdog - restart timeout */
static int mindgrove_wdt_reset(struct udevice *dev)
{
    struct mindgrove_wdt_priv *priv = dev_get_priv(dev);
    
    /* Simplest kick: restart with same timeout */
    return mindgrove_wdt_start(dev, 5000, 0); /* 5s default */
}

/* Probe function - proper resource mapping */
// static int mindgrove_wdt_probe(struct udevice *dev)
// {
//     struct mindgrove_wdt_priv *priv = dev_get_priv(dev);
//     struct resource res;
//     int ret;

//     /* Get base address from device tree */
//     ret = dev_read_resource_byname(dev, "reg", &res);
//     if (ret)
//         return ret;

//     priv->base = devm_ioremap(dev, res.start, resource_size(&res));
//     if (!priv->base)
//         return -ENOMEM;

//     /* Get optional clock */
//     ret = clk_get_by_name(dev, "wdt_clk", &priv->clk);
//     if (ret == -ENOENT) {
//         debug("No wdt_clk, using default rate\n");
//         ret = 0;
//     } else if (ret) {
//         printf("WDT: Failed to get clock (%d)\n", ret);
//         return ret;
//     }

//     /* Leave disabled initially */
//     mindgrove_wdt_disable(priv);
//     return 0;
// }

static int mindgrove_wdt_probe(struct udevice *dev)
{
    struct mindgrove_wdt_priv *priv = dev_get_priv(dev);
    // int ret;

    // priv->base = (void __iomem *)WD_CYCLES_REG_ADDR;
    // priv->control = (void __iomem *)CONTROL_REG_ADDR;
    // priv->wd_cycles = (void __iomem *)WD_CYCLES_REG_ADDR;
    // priv->reset_cycles = (void __iomem *)RESET_CYCLES_REG_ADDR;
    
    /* NO ENABLE IN PROBE - prevents RISC-V timer trigger */

    fdt_addr_t addr;
    int ret;
    //addr = dev_read_addr(dev);
    printf(">>> WDT PROBE CALLED <<<\n"); 
    
    addr = devfdt_get_addr(dev);
    printf("WDT addr: %lx\n", addr);       
    if (addr == FDT_ADDR_T_NONE){
        printf("WDT: devfdt_get_addr() FAILED!\n");
        return -EINVAL;
    }
        
    priv->base = (void __iomem *)addr;
    priv->control = (void __iomem *)(addr + 0x8);
    priv->wd_cycles = (void __iomem *)addr;
    priv->reset_cycles = (void __iomem *)(addr + 0x10);

    printf("WDT mapped: base=%p ctrl=%p cycles=%p reset=%p\n", 
        priv->base, priv->control, priv->wd_cycles, priv->reset_cycles);
    
    ret = clk_get_by_name_optional(dev, "wdt_clk", &priv->clk);
    if (ret)
        printf("Warning: no clock found for WDT (%d)\n", ret);

    return 0;
}

static const struct wdt_ops mindgrove_wdt_ops = {
    .start  = mindgrove_wdt_start,
    .reset  = mindgrove_wdt_reset,
};

static const struct udevice_id mindgrove_wdt_ids[] = {
    { .compatible = "mindgrove,wdt" },
    { }
};

U_BOOT_DRIVER(mindgrove_wdt) = {
    .name   = "mindgrove_wdt",
    .id     = UCLASS_WDT,
    .of_match = mindgrove_wdt_ids,
    .probe  = mindgrove_wdt_probe,
    .ops    = &mindgrove_wdt_ops,
    .priv_auto = sizeof(struct mindgrove_wdt_priv),
    .flags  = DM_FLAG_PRE_RELOC,
};
