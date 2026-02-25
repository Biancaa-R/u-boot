// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * UART driver for Mindgrove Secure IoT SoC - DEBUG UART PATTERN
 */
//#include <common.h>
#include <clk.h>
#include <dm.h>
#include <serial.h>
#include <errno.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include "secure_iot.h"
#include "uart.h"
#include "errors.h"

DECLARE_GLOBAL_DATA_PTR;

#ifdef CONFIG_TARGET_MINDGROVE_S24XX
#define MINDGROVE_DEFAULT_CLOCK 700000000
#else
#define MINDGROVE_DEFAULT_CLOCK 30000000UL
#endif

/* UART status bit definitions */
#define STS_TX_EMPTY        BIT(0)
#define STS_TX_FULL         BIT(1)
#define STS_RX_NOT_EMPTY    BIT(2)

/* UART control register bit macros */
#define UART_PULLUP_EN(x)   ((x & 1) << 13)
#define UART_RX_THRESH(x)   ((x & 7) << 10)
#define UART_TX_THRESH(x)   ((x & 7) << 7)
#define UART_CHARSIZE(x)    ((x & 3) << 5)
#define PARITY(x)           ((x & 3) << 3)
#define STOP_BITS(x)        ((x & 3) << 1)

struct mindgrove_uart_plat {
    unsigned long clock;
    UART_Type *regs;  // ← EXACTLY like debug_uart.plat->regs
};

static int _mindgrove_uart_setbrg(struct mindgrove_uart_plat *plat, int baudrate)
{
    u16 baud = DIV_ROUND_CLOSEST(plat->clock, 16 * baudrate);
    plat->regs->BAUD_REG = baud;
    return 0;
}

static int _mindgrove_uart_putc(struct mindgrove_uart_plat *plat, char ch)
{
    while (readw(&plat->regs->STATUS_REG) & STS_TX_FULL);
    plat->regs->TX_REG.data_8 = ch;
    return 0;
}

static int _mindgrove_uart_getc(struct mindgrove_uart_plat *plat)
{
    while (!(readw(&plat->regs->STATUS_REG) & STS_RX_NOT_EMPTY));
    return plat->regs->RX_REG.data_8;
}

static int _mindgrove_uart_pending(struct mindgrove_uart_plat *plat, bool input)
{
    if (input)
        return (readw(&plat->regs->STATUS_REG) & STS_RX_NOT_EMPTY) ? 1 : 0;
    else
        return !(readw(&plat->regs->STATUS_REG) & STS_TX_FULL);
}

/* 🚨 EMPTY PROBE - EXACTLY like debug_uart */
static int mindgrove_uart_probe(struct udevice *dev)
{
    printf("Life is hard, Mindgrove is bad, I am sad\n");
    return 0;
}

/* ← EXACTLY like debug_uart_of_to_plat */
static int mindgrove_uart_of_to_plat(struct udevice *dev)
{
    struct mindgrove_uart_plat *plat = dev_get_plat(dev);
    
    plat->regs = (UART_Type *)devfdt_get_addr(dev);  // ← EXACT uart pattern
    if (!plat->regs) {
        printf("UART: No regs\n");
        return -EINVAL;
    }
    
    plat->clock = MINDGROVE_DEFAULT_CLOCK;
    printf("UART plat: clock=%lu @ %p\n", plat->clock, plat->regs);
    
    return 0;
}

/* UART ops - EXACTLY like debug_uart ops */
static int mindgrove_uart_setbrg(struct udevice *dev, int baudrate)
{
    struct mindgrove_uart_plat *plat = dev_get_plat(dev);
    return _mindgrove_uart_setbrg(plat, baudrate);
}

static int mindgrove_uart_getc(struct udevice *dev)
{
    struct mindgrove_uart_plat *plat = dev_get_plat(dev);
    return _mindgrove_uart_getc(plat);
}

static int mindgrove_uart_putc(struct udevice *dev, const char ch)
{
    struct mindgrove_uart_plat *plat = dev_get_plat(dev);
    return _mindgrove_uart_putc(plat, ch);
}

static int mindgrove_uart_pending(struct udevice *dev, bool input)
{
    struct mindgrove_uart_plat *plat = dev_get_plat(dev);
    return _mindgrove_uart_pending(plat, input);
}

static const struct dm_serial_ops mindgrove_uart_ops = {
    .putc = mindgrove_uart_putc,
    .getc = mindgrove_uart_getc,
    .pending = mindgrove_uart_pending,
    .setbrg = mindgrove_uart_setbrg,
};

static const struct udevice_id mindgrove_uart_ids[] = {
    { .compatible = "mindgrove,uart" },
    { }
};

U_BOOT_DRIVER(mindgrove_uart) = {
    .name = "mindgrove_uart",
    .id = UCLASS_SERIAL,
    .of_match = mindgrove_uart_ids,
    .of_to_plat = mindgrove_uart_of_to_plat,  // ← ADDED!
    .plat_auto = sizeof(struct mindgrove_uart_plat),  // ← CHANGED!
    .probe = mindgrove_uart_probe,  // ← EMPTY NOW!
    .ops = &mindgrove_uart_ops,
};
