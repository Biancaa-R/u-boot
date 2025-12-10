// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * UART driver for Mindgrove Secure IoT SoC
 * Based on Baremetal UART Driver by Kapil Shyam M, Santhosh Pavan S, Vignesh Kumar J
 * Refactored for U-Boot framework by Biancaa Ramesh
 *
 * This driver provides initialization, configuration, and transmit/receive
 * functions for Mindgrove’s UART peripheral.
 */
//added the config as input to all the functions except the probe.
#include <common.h>
#include <clk.h>
#include <dm.h>
#include <serial.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include "secure_iot.h"
#include "uart.h"
#include "errors.h"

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
#define UART_PULLUP_EN(x)   ((x & 1) << 13)
#define UART_RX_THRESH(x)   ((x & 7) << 10)
#define UART_TX_THRESH(x)   ((x & 7) << 7)
#define UART_CHAR_SIZE(x)   ((x & 3) << 5)
#define UART_PARITY(x)      ((x & 3) << 3)
#define UART_STOP_BITS(x)   ((x & 3) << 1)



/* Private data for each UART instance */
struct mindgrove_uart_priv {
    UART_Type *regs;
    unsigned long clk_rate;
    unsigned int baudrate;
};

//mindgrove_uart_priv.regs=UART0;
volatile UART_Type *uart_instance;
//only uart0 is sufficient

/* Compute baud divisor */
static inline uint16_t mindgrove_uart_baud_div(unsigned long clk, unsigned int baud)
{   //div is the value in the register.
    float div = clk / (16.0 * baud);
    return (uint16_t)((div - (int)div) > 0.5 ? ((int)div + 1) : (int)div);
}

uint8_t UART_Config( UART_Config_t *uart_config)
{
	uart_instance->CTRL = (UART_PULLUP_EN(uart_config->pullup) | UART_RX_THRESH(uart_config->receive_mode) | UART_TX_THRESH(uart_config->transfer_mode) | \
												  UART_CHARSIZE(uart_config->char_size) | PARITY(uart_config->parity) | STOP_BITS(uart_config->stop_bits));
	uart_instance->DELAY_REG = uart_config->delay;
	return SUCCESS;
}

uint8_t UART_Set_Baudrate(UART_Config_t *uart_config)
{ 
	
	//log_info("\nInitializing baudrate as %d to uart instance %d",uart_config->baudrate, uart_config->uart_num);
	float baud_count = 0.0;
	unsigned short baud_value = 0;
    baud_count = mindgrove_uart_baud_div(CLOCK_FREQUENCY_BASE,uart_config->baudrate);
	if( (baud_count - (int) baud_count) > 0.5 )
		baud_value = (((short) baud_count) + 1) ;
	else
		baud_value =  (short) baud_count;

	uart_instance->BAUD_REG = (short) baud_value;
    //setting the value in the baud_reg
	return SUCCESS;
}

/* Initialize UART controller */
static uint8_t UART_init(struct mindgrove_uart_priv *priv,UART_Config_t const *uart_config)
{
    *uart_instance = priv->regs;
       if((uart_config->uart_num>0) && (uart_config->uart_num <= 4))
	{
   		UART_Set_Baudrate(uart_config);
   		UART_Config(uart_config);
	}
	printf("\nUART%d Initialized..", uart_config->uart_num);
		
    /* Configure baudrate */
    //writel(mindgrove_uart_baud_div(priv->clk_rate, priv->baudrate), &regs->BAUD_REG);
    //UART_Set_Baudrate(uart_config);
    //UART_Config(uart_config);
    return SUCCESS;
}

/* Put character */
static void mindgrove_uart_putc(const char c)
{
	while(((UART_Type*)(0x11300))->STATUS_REG & STS_TX_FULL);

	((UART_Type*)(0x11300))->TX_REG.data_8 = ch;

	return SUCCESS;
}

/* Get character */
static int mindgrove_uart_getc()
{
    while((((UART_Type*)(0x11300))->STATUS_REG & STS_RX_NOT_EMPTY) == 0);
	return (((UART_Type*)(0x11300))->RX_REG.data_8);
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
static int mindgrove_uart_setbrg(struct udevice *dev, int baudrate,UART_Config_t *uart_config)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    priv->baudrate = baudrate;
    UART_Set_Baudrate(uart_config);
    return mindgrove_uart_init(priv);
}


static int mindgrove_uart_probe(struct udevice *dev)
{
    struct mindgrove_uart_priv *priv = dev_get_priv(dev);
    struct clk clk;
    struct UART_Config_t cfg;
    fdt_addr_t addr; //Gotten from the flattened device tree
    int ret;

    /* Get base address from device tree */
    addr = dev_read_addr(dev);
    if (addr == FDT_ADDR_T_NONE)
    //include/libfdt_env.h or sometimes: include/fdt_support.h
        return dev_err_probe(dev, -EINVAL, "Failed to get base address\n");

    priv->regs = (UART_Type *)addr;
    //or this is better?
    priv->regs=UART0;

    /* Optional: get clock */
    ret = clk_get_by_index(dev, 0, &clk);
    if (!ret) {
        clk_enable(&clk);
        priv->clk_rate = clk_get_rate(&clk);
    } else {
        priv->clk_rate = CLOCK_FREQUENCY_BASE/* default if DT has no clock */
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
    UART_init(priv, &cfg);

    dev_info(dev, "Mindgrove UART%d at 0x%lx, baud %u\n",
             cfg.uart_num, (ulong)addr, priv->baudrate);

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