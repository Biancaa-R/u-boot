// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Mindgrove Secure IoT SoC Watchdog Timer Driver
 *
 * Author: Biancaa Ramesh <biancaaramesh@gmail.com>
 * Based on: Analog Devices WDT (adi_wdt.c)
 */

#include <dm.h>
#include <wdt.h>
#include <clk.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <linux/ioport.h>

#define WD_CYCLES_REG_ADDR		0x40400
#define CONTROL_REG_ADDR		0x40408
#define RESET_CYCLES_REG_ADDR	0x40410

#define WDT_ENABLE_MASK   0x0001
#define WDT_DISABLE_MASK  0xFFFE

#define WATCHDOG_EN 			1<<0
#define RESET_INTERRUPT_MODE	1<<1
#define SOFT_RESET				1<<2


#define INTERRUPT_MODE			1
#define SOFT_RESET_MODE			7
#define RESET_MODE				3

volatile uint16_t *control_reg = (uint16_t*) (CONTROL_REG_ADDR);
volatile uint32_t *wd_cycles = (uint32_t*) (WD_CYCLES_REG_ADDR);
// Number of cycles before triggering the watchdog interrupt/event
volatile uint16_t *reset_cycles = (uint16_t*) (RESET_CYCLES_REG_ADDR);

struct mindgrove_wdt_priv {
	void __iomem *base;
	void __iomem *control;
	void __iomem *wd_cycles;
	void __iomem *reset_cycles;
	struct clk clk;
};
// __iomem defiubed in the compiler types
/* Disable the watchdog */
static void mindgrove_wdt_disable(struct mindgrove_wdt_priv *priv)
{
	u16 val = readw(priv->control);
	val &= WDT_DISABLE_MASK;
	writew(val, priv->control);
	//disabling of the mask and writing back to the same address
}

/* Enable the watchdog */
static void mindgrove_wdt_enable(struct mindgrove_wdt_priv *priv)
{
	u16 val = readw(priv->control);
	val |= WDT_ENABLE_MASK;
	writew(val, priv->control);
	//Enabling of the mask and writing back to the same address
}

/* Start the watchdog timer */
static int mindgrove_wdt_start(struct udevice *dev, u64 timeout_ms, ulong flags)
{
	struct mindgrove_wdt_priv *priv = dev_get_priv(dev);

	u32 wcycles = (u32)(timeout_ms * (clk_get_rate(&priv->clk) / 1000));
	//in the includes of uboot
	u16 rcycles = 0x1000; /* Default reset threshold */

	/* Configure registers */
	//writew(WDT_ENABLE_MASK, priv->control);
	mindgrove_wdt_enable(priv);
	writew(rcycles, priv->reset_cycles);
	writel(wcycles, priv->wd_cycles);

	return 0;
}

/* Reset (kick) the watchdog */
static int mindgrove_wdt_reset(struct udevice *dev)
{
	struct mindgrove_wdt_priv *priv = dev_get_priv(dev);

	mindgrove_wdt_disable(priv);

	/* Re-enable with last known config */
	//writew(WDT_ENABLE_MASK, priv->control);
	mindgrove_wdt_enable(priv);

	return 0;
}

/* Setup device memory regions */
static int mindgrove_wdt_probe(struct udevice *dev)
{
	struct mindgrove_wdt_priv *priv = dev_get_priv(dev);
	struct resource res;
	int ret;

	ret = dev_read_resource_byname(dev, "wdt", &res);
	if (ret)
		return ret;

	//priv->base = devm_ioremap(dev, res.start, resource_size(&res));
	//from the device tree directly getting the address 
	// priv->control = priv->base;
    // //based on the dts file
	// priv->wd_cycles = priv->base + 0x4;
	// priv->reset_cycles = priv->base + 0x8;
	priv->base =WD_CYCLES_REG_ADDR;
	priv->control =CONTROL_REG_ADDR;
	priv->wd_cycles=WD_CYCLES_REG_ADDR;
	priv->reset_cycles=RESET_CYCLES_REG_ADDR;
	mindgrove_wdt_enable(priv);
	ret = clk_get_by_name_optional(dev, "wdt_clk", &priv->clk);
	if (ret)
		printf("Warning: no clock found for WDT (%d)\n", ret);

	return 0;
}

/* Watchdog ops */
static const struct wdt_ops mindgrove_wdt_ops = {
	.start	= mindgrove_wdt_start,
	.reset	= mindgrove_wdt_reset,
};

/* Match table */
static const struct udevice_id mindgrove_wdt_ids[] = {
	{ .compatible = "mindgrove,wdt" },
	{}
};

/* Driver registration */
U_BOOT_DRIVER(mindgrove_wdt) = {
	.name		= "mindgrove_wdt",
	.id		= UCLASS_WDT,
	.of_match	= mindgrove_wdt_ids,
	.probe		= mindgrove_wdt_probe,
	.ops		= &mindgrove_wdt_ops,
	.priv_auto	= sizeof(struct mindgrove_wdt_priv),
	.flags		= DM_FLAG_PRE_RELOC,
};
