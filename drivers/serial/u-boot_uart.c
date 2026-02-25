// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * UART driver for Mindgrove Secure IoT SoC
 * Refactored for U-Boot framework by Biancaa Ramesh <biancaa2210329@ssn.edu.in>
 *
 * This driver provides initialization, configuration, and transmit/receive
 * functions for Mindgrove’s UART peripheral.
 */
//added the config as input to all the functions except the probe.
//#include <common.h>
#include <clk.h>
#include <dm.h>
#include <serial.h>
#include <errno.h>
#include <stdio.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include "secure_iot.h"
#include "uart.h"
#include "errors.h"
#include <dm/device.h>
#include <linux/errno.h>
#include <mapmem.h>


#define UART_MAX_INSTANCES 5

/* UART status bit definitions */
#define STS_TX_EMPTY        BIT(0)
#define STS_TX_FULL         BIT(1)
#define STS_RX_NOT_EMPTY    BIT(2)
#define STS_RX_FULL         BIT(3)
#define STS_PARITY_ERR      BIT(4)
#define STS_OVERRUN_ERR     BIT(5)
#define STS_FRAME_ERR       BIT(6)
#define STS_BREAK_ERR       BIT(7)
#define STS_RX_ALMOST_FULL  BIT(8)
#define STS_OUTP_READY      BIT(9)
#define STS_CAN_TAKE_INPUT  BIT(10)

/* UART Control register bit macros */
#define UART_CHAR_SIZE(x)   ((x & 3) << 5)
#define UART_PARITY(x)      ((x & 3) << 3)
#define UART_STOP_BITS(x)   ((x & 3) << 1)

/* UART control register */
#define UART_PULLUP_EN(x) 	( (x & 1) << 13)
#define UART_RX_THRESH(x)	( (x & 7) << 10)	/*! 00 - None; 01 - 8bits; 10 - 16bits; 11 - 32bits; 100 - 64bits */
#define UART_TX_THRESH(x)	( (x & 7) << 7 )	/*! 00 - None; 01 - 8bits; 10 - 16bits; 11 - 32bits; 100 - 64bits */

#define UART_CHARSIZE(x)	( (x & 3) << 5) 	/*! Maximum length 32 bits */
#define PARITY(x) 		( (x & 3) << 3 ) 	/*! 00 --- No parity; 01 -Odd Parity; 10 - Even Parity;  11 - Unused */
#define STOP_BITS(x) 		( (x & 3) << 1) 	/*! 00 - 1 stop bits, 01 - 1.5 stop bits; 10 - 2 stop bits; 11 unused */

#define CLOCK_FREQUENCY_BASE 30000000UL

/* Private data for each UART instance */
struct mindgrove_uart_priv {
    UART_Type *regs;
    unsigned long clk_rate;
    unsigned int baudrate;
};

//mindgrove_uart_priv.regs=UART0;
//volatile UART_Type *uart_instance;
//only uart0 is sufficient

/* Compute baud divisor */
static inline uint16_t mindgrove_uart_baud_div(unsigned long clk, unsigned int baud)
{   //div is the value in the register.
    //float div = clk / (16.0 * baud);
    //return (uint16_t)((div - (int)div) > 0.5 ? ((int)div + 1) : (int)div);
    //a very risky calculation implementation.
    return DIV_ROUND_CLOSEST(clk, 16 * baud);
}

uint8_t UART_Config( struct udevice *dev,UART_Config_t *uart_config)
{
	//uart_instance
    struct mindgrove_uart_priv *priv= dev_get_priv(dev);
    UART_Type* regs= priv->regs;
    regs->CTRL = (UART_PULLUP_EN(uart_config->pullup) | UART_RX_THRESH(uart_config->receive_mode) | UART_TX_THRESH(uart_config->transfer_mode) | \
												  UART_CHARSIZE(uart_config->char_size) | PARITY(uart_config->parity) | STOP_BITS(uart_config->stop_bits));
	regs->DELAY_REG = uart_config->delay;
	return SUCCESS;
}

uint8_t UART_Set_Baudrate(struct udevice *dev,UART_Config_t *uart_config)
{ 
	
	//log_info("\nInitializing baudrate as %d to uart instance %d",uart_config->baudrate, uart_config->uart_num);
	float baud_count = 0.0;
	unsigned short baud_value = 0;
    baud_count = mindgrove_uart_baud_div(CLOCK_FREQUENCY_BASE,uart_config->baudrate);
	if( (baud_count - (int) baud_count) > 0.5 )
		baud_value = (((short) baud_count) + 1) ;
	else
		baud_value =  (short) baud_count;

    struct mindgrove_uart_priv *priv= dev_get_priv(dev);
    UART_Type* regs= priv->regs;
	regs->BAUD_REG = (short) baud_value;
    //setting the value in the baud_reg
	return SUCCESS;
}

/* Initialize UART controller */
static uint8_t UART_init(struct udevice *dev,UART_Config_t *uart_config)
{
    //*uart_instance = priv->regs;
    struct mindgrove_uart_priv *priv= dev_get_priv(dev);
    UART_Type* regs= priv->regs;
       if((uart_config->uart_num>0) && (uart_config->uart_num <= 4))
	{
   		UART_Set_Baudrate(dev,uart_config);
   		UART_Config(dev,uart_config);
	}
	printf("\nUART%d Initialized..", uart_config->uart_num);
		
    /* Configure baudrate */
    //writel(mindgrove_uart_baud_div(priv->clk_rate, priv->baudrate), &regs->BAUD_REG);
    //UART_Set_Baudrate(uart_config);
    //UART_Config(uart_config);
    return SUCCESS;
}

/* Put character */
// static void mindgrove_uart_putc(const char ch)
// {
// 	while(((UART_Type*)(0x11300))->STATUS_REG & STS_TX_FULL);

// 	((UART_Type*)(0x11300))->TX_REG.data_8 = ch;

// 	//return SUCCESS;
// }

static int mindgrove_uart_putc(struct udevice *dev, const char ch){
    struct mindgrove_uart_priv *priv= dev_get_priv(dev);
    UART_Type* regs= priv->regs;
    while(readw(&regs->STATUS_REG)&STS_TX_FULL);
    regs->TX_REG.data_8=ch;
    return 0;
}
/* Get character */
// static int mindgrove_uart_getc()
// {
//     while((((UART_Type*)(0x11300))->STATUS_REG & STS_RX_NOT_EMPTY) == 0);
// 	return (((UART_Type*)(0x11300))->RX_REG.data_8);
// }

static int mindgrove_uart_getc(struct udevice *dev)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    UART_Type *regs = priv->regs;

    while (!(readw(&regs->STATUS_REG) & STS_RX_NOT_EMPTY))
        ;

    return regs->RX_REG.data_8;
}

/* Test whether RX data is available */
static int mindgrove_uart_pending(struct udevice *dev, bool input)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    UART_Type *regs = priv->regs;

    if (input)
        return (readw(&regs->STATUS_REG) & STS_RX_NOT_EMPTY) ? 1 : 0;
        //include/io.h
        //defined here -> architecture specific
    else
        return !(readw(&regs->STATUS_REG) & STS_TX_FULL);
}


/* Set baud rate */
// static int mindgrove_uart_setbrg(struct udevice *dev, int baudrate,UART_Config_t *uart_config)
// {
//     struct mindgrove_uart_priv *priv = dev_get_priv(dev);
//     priv->baudrate = baudrate;
//     UART_Set_Baudrate(uart_config);
//     return mindgrove_uart_init(priv);
// }

static int mindgrove_uart_setbrg(struct udevice *dev, int baudrate)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    priv->baudrate = baudrate;

    // writel(mindgrove_uart_baud_div(priv->clk_rate, baudrate),
    //        &priv->regs->BAUD_REG);
    priv->regs->BAUD_REG =DIV_ROUND_CLOSEST(priv->clk_rate, 16 * priv->baudrate);


    return 0;
}

static int mindgrove_uart_probe(struct udevice *dev)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    struct clk clk;
    UART_Config_t cfg;
    //fdt_addr_t addr; //Gotten from the flattened device tree
    int ret;

    /* Get base address from device tree */
    //addr = dev_read_addr(dev);
    // phys_addr_t addr = dev_read_addr(dev);
    // if (addr == FDT_ADDR_T_NONE){
    // //include/libfdt_env.h or sometimes: include/fdt_support.h
    //     //return dev_err_probe(dev, -EINVAL, "Failed to get base address\n");
    //     //This definition is only for the linux kernel not for the u-boot source.
    //     //dev_err(dev, "Failed to get base address\n");
    //     //fuck this shit
    //     return -EINVAL;
    // }

    // spi->base = (void *)(ulong)dev_remap_addr(bus);
	// if (!spi->base)
	// 	return -ENODEV;

    priv->regs = (volatile void *)devfdt_get_addr(dev);
    if (!priv->regs)
		return -ENODEV;
    //priv->regs = map_sysmem(addr, sizeof(UART_Type));
    printf("UART base virt=%p\n", priv->regs);

    //priv->regs = (UART_Type *)addr;
    //or this is better?
    //priv->regs=UART0;

    /* Optional: get clock */
    ret = clk_get_by_index(dev, 0, &clk);
    if (!ret) {
        clk_enable(&clk);
        priv->clk_rate = clk_get_rate(&clk);
    } else {
        priv->clk_rate = CLOCK_FREQUENCY_BASE;/* default if DT has no clock */
    }

    /* Parse optional baudrate from DT (default: 115200) */
    priv->baudrate = dev_read_u32_default(dev, "current-speed", 115200);

    /* Fill your own UART_Config_t struct */
    memset(&cfg, 0, sizeof(cfg));
    cfg.uart_num = dev_seq(dev);       /* or from alias index */
    cfg.baudrate = priv->baudrate;
    cfg.pullup = 1;
    cfg.receive_mode = 0;
    cfg.transfer_mode = 0;
    cfg.char_size = 3;  /* 8 bits */
    cfg.parity = 0;
    cfg.stop_bits = 1;
    cfg.delay = 0;//Timeout value

    /* Initialize hardware */
    UART_init(dev, &cfg);

    //dev_info(dev, "Mindgrove UART%d at 0x%lx, baud %u\n",
             //cfg.uart_num, (ulong)addr, priv->baudrate);

    printf("Initialization of uart is done with probe\n");
    printf("Life is hard , Mindgrove is bad ,I am sad\n");
    return 0;
}


/* Serial operations table */
static const struct dm_serial_ops mindgrove_uart_ops = {
    .putc = mindgrove_uart_putc,
    .getc = mindgrove_uart_getc,
    .pending = mindgrove_uart_pending,
    .setbrg = mindgrove_uart_setbrg,
};

/* Device Tree match */
static const struct udevice_id mindgrove_uart_ids[] = {
    { .compatible = "mindgrove,uart" },
    { }
};

/* Driver definition */
U_BOOT_DRIVER(mindgrove_uart) = {
    .name = "mindgrove_uart",
    .id = UCLASS_SERIAL,
    .of_match = mindgrove_uart_ids,
    .probe = mindgrove_uart_probe,
    .ops = &mindgrove_uart_ops,
    .priv_auto = sizeof(struct mindgrove_uart_priv),
    //assigning space of the priv struct
};