//#include <common.h>
#include <dm.h>
#include "spi.h"
#include <linux/errno.h>
#include "secure_iot.h"
#include <asm/io.h>      // readl/writel
#include <linux/delay.h> // cpu_relax
#include <spi.h>


//SSPIx Clock Control Register
#define SPI_CLK_POLARITY(x)   (x<<0)
#define SPI_CLK_PHASE(x)      (x<<1)
#define SPI_PRESCALE(x)       (x<<2)
#define SPI_SS2TX_DELAY(x)    (x<<10)
#define SPI_TX2SS_DELAY(x)    (x<<18)

//SSPIx Communication Control Register
#define SPI_MODE(x)          (x<<0)  
#define SPI_ENABLE(x)          (x<<1)
#define SPI_LSB_FIRST(x)       (x<<2)
#define SPI_FLUSH              (1<<3)
#define SPI_COMM_MODE(x)       (x<<4)
#define SPI_TOTAL_BITS_TX(x)   (x<<6)
#define SPI_TOTAL_BITS_RX(x)   (x<<14)
#define SPI_OUT_EN_SCLK        (1<<22)
#define SPI_OUT_EN_NCS         (1<<23)
#define SPI_OUT_EN_MISO        (1<<24)
#define SPI_OUT_EN_MOSI        (1<<25)
#define SPI_DMA_TX_SIZE(x)     (x<<26)
#define SPI_DMA_RX_SIZE(x)     (x<<29)

//SSPIx Communication Status Register
#define SPI_BUSY             (1<<0)
#define SPI_TX_EN            (1<<1)
#define SPI_RX_NOT_EN        (1<<2)
#define SPI_TX_FIFO(x)       (x<<3)
#define SPI_RX_FIFO(x)       (x<<6)
#define SPI_OVR              (1<<9)
//for overflow

//SSPIx FIFO Status Register
#define SPI_TX_EMPTY          (1<<0)
#define SPI_TX_DUAL           (1<<1)
#define SPI_TX_QUAD           (1<<2)
#define SPI_TX_OCTAL          (1<<3)
#define SPI_TX_HALF           (1<<4)       
#define SPI_TX_24             (1<<5)
#define SPI_TX_28             (1<<6)
#define SPI_TX_30             (1<<7)
#define SPI_TX_FULL           (1<<8)

// #define SPI_RX_EMPTY          (1<<9)
// #define SPI_RX_DUAL           (1<<10)
// #define SPI_RX_QUAD           (1<<11)
// #define SPI_RX_OCTAL          (1<<12)
// #define SPI_RX_HALF           (1<<13)
// #define SPI_RX_24             (1<<14)
// #define SPI_RX_28             (1<<15)
// #define SPI_RX_30             (1<<16)
// #define SPI_RX_FULL           (1<<17)

//SSPIx Interrupt Enable Register
#define SPI_TX_EMPTY_INTR_EN    (1<<0)
#define SPI_TX_DUAL_INTR_EN     (1<<1)
#define SPI_TX_QUAD_INTR_EN     (1<<2)
#define SPI_TX_OCTAL_INTR_EN    (1<<3)
#define SPI_TX_HALF_INTR_EN     (1<<4)
#define SPI_TX_24_INTR_EN       (1<<5)
#define SPI_TX_28_INTR_EN       (1<<6)
#define SPI_TX_30_INTR_EN       (1<<7)
#define SPI_TX_FULL_INTR_EN     (1<<8)

// #define SPI_RX_EMPTY_INTR_EN    (1<<9)
// #define SPI_RX_DUAL_INTR_EN     (1<<10)
// #define SPI_RX_QUAD_INTR_EN     (1<<11)
// #define SPI_RX_OCTAL_INTR_EN    (1<<12)
// #define SPI_RX_HALF_INTR_EN     (1<<13)
// #define SPI_RX_24_INTR_EN       (1<<14)
// #define SPI_RX_28_INTR_EN       (1<<15)
// #define SPI_RX_30_INTR_EN       (1<<16)
// #define SPI_RX_FULL_INTR_EN     (1<<17)
// #define SPI_RX_OVERRUN_INTR_EN  (1<<18)

// SSPIx NCS Control Register
#define SPI_NCS_SELECT(x)	(x<<0)
#define SPI_NCS_SW(x)		(x<<1) /* Default value of rg_ncs_sw is one */
SPI_Type *sspi_instance[SSPI_MAX_COUNT];

/* Device private data */
struct mindgrove_spi_priv {
    void __iomem *base;
    SPI_Type *regs[SSPI_MAX_COUNT];
    uint freq_hz;
    uint mode;
};

//default functions in spi:
int SPI_Init(SPI_Config_t *config)
{ 
  if (config->spi_number < SSPI_MAX_COUNT & config->spi_number >= 0){
    switch (config->spi_number)
    {
    case 0:
      sspi_instance[config->spi_number] = SPI0;
      //#define SPI0  ((SPI_Type*)  SPI0_BASE)
      //each spi type differs by 100U ,They are of SPI type (The register map)
      //assigning the pointer to the used spi 
      break;
    case 1:
      sspi_instance[config->spi_number] = SPI1;
      break;
    case 2:
      sspi_instance[config->spi_number] = SPI2;
      break;
    case 3:
      sspi_instance[config->spi_number] = SPI3;
      break;
    default:
      break;
    }
    return SUCCESS;
  }
  else{
    return ENODEV;
  }
}


int SPI_Configure_Clock_In_Hz(SPI_Config_t *config){
  uint8_t prescaler = (CLOCK_FREQUENCY / config->bit_rate) - 1;
  if(config->bit_rate >= CLOCK_FREQUENCY){
    log_info("\n Invalid bit rate value. Bit rate should be less than CLOCK_FREQUENCY");
    //cant go to that speed.
    return EINVAL;
  }
  uint32_t temp = sspi_instance[config->spi_number] -> CLK_CTRL & (~SPI_PRESCALE(0xFF) );
  sspi_instance[config->spi_number] -> CLK_CTRL = temp | SPI_PRESCALE(prescaler);
  //configuring clock speed in pre scalar value
  return SUCCESS;
}


int SPI_CTRL_Config(SPI_Config_t *config){
  int out_en=0;
  if (config->master_mode==MASTER){
    out_en = SPI_OUT_EN_SCLK | SPI_OUT_EN_NCS | SPI_OUT_EN_MOSI ;
    //master give wsthe output
    }
  else{
    out_en = SPI_OUT_EN_MISO;
    //slave gives the output
  }
  return 0;
}


int SPI_Enable(SPI_Config_t *config){
  uint32_t temp = sspi_instance[config->spi_number]->CTRL;
  SPI_Busy(config);
  //If busy wait if not busy set up the value of the enable bit
  sspi_instance[config->spi_number]->CTRL = temp | SPI_ENABLE(ENABLE);

  return SUCCESS;
}


int SPI_Disable(SPI_Config_t *config){
  uint32_t temp = sspi_instance[config->spi_number]->CTRL;
  uint32_t disable = ~SPI_ENABLE(ENABLE);
  //sspi_busy(config->spi_number);
  sspi_instance[config->spi_number]->CTRL = temp & disable; //| SPI_ENABLE(DISABLE);

  return SUCCESS;
}

void sspi_rx_fifo_flush (SPI_Config_t *config) {
    sspi_instance[config->spi_number]->CTRL |= SPI_FLUSH;
    //set that bit
    sspi_instance[config->spi_number]->CTRL &= ~(SPI_FLUSH);
    //clear that bit
}


void sspi_ncs_select(SPI_Config_t *config, int val) {
    sspi_instance[config->spi_number] -> NCS_CTRL = SPI_NCS_SW(1) | SPI_NCS_SELECT((val & 0x1));
}


/* This function sets the ncs_out, according to the SPI_NCS_SW field value on ncs control register
 * val 1 -> high
 * val 0 -> low
 */
void sspi_ncs_sw_control(SPI_Config_t *config, int val) {
    uint8_t temp = sspi_instance[config->spi_number] -> NCS_CTRL;
    uint8_t mask = SPI_NCS_SELECT(1);
    sspi_instance[config->spi_number] -> NCS_CTRL = (temp & mask) | SPI_NCS_SW((val & 0x1));
}


int SPI_Configure(SPI_Config_t *config,int which_ncs)
//0 hw
//1 sw
{
  SPI_Init(config);
  SCLK_Config(config);
  sspi_ncs_select(config, which_ncs);
  SPI_CTRL_Config(config);
  return SUCCESS;
}

//specific to spi:

static int mindgrove_spi_of_to_plat(struct udevice *dev)
//what does this do: 
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);
    /*This function is called by U-Boot’s driver model (DM) during device initialization.
    It extracts hardware configuration from the device tree (OF = Open Firmware / FDT) and stores it into the driver’s private structure (mindgrove_spi_priv) 
    for later use by probe and transfer functions.*/
    priv->base = dev_read_addr_ptr(dev);
    /*priv->base = dev_read_addr_ptr(dev);
    This reads the base address of the SPI controller from the device tree node.*/
    if (!priv->base)
        return -ENODEV;

    priv->freq_hz = 1000000; /* default 1MHz */
    priv->mode = SPI_MODE_0;  /* default mode */

    return 0;
}


static int mindgrove_spi_probe(struct udevice *dev,SPI_Config_t *config)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);
    SPI_Configure(config,0);
    //spi init is also done in this step.
    //writel(SPI_ENABLE(1), priv->base + SPI_REG_COMM_CTRL);
    SPI_Enable(config);

    return 0;
}


static int mindgrove_spi_claim_bus(struct udevice *dev,SPI_Config_t *config)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);

    /* Enable SPI controller */
    SPI_Enable(config);
    // Pull CS low (select device)
    sspi_ncs_sw_control(config, 0);

    /* Optionally flush FIFOs */
    //writel(SPI_FLUSH, priv->base + SPI_REG_COMM_CTRL);
    sspi_rx_fifo_flush (config);

    return 0;
}

static int mindgrove_spi_release_bus(struct udevice *dev,SPI_Config_t *config)
{
    // Pull CS high (deselect device)
    sspi_ncs_sw_control(config, 1);
    //SPI_Disable(config);
    //we just want to no longer use the chip not reset spi fully
    //we may select the chip some other time.

    return 0;
}

static int mindgrove_spi_xfer(struct udevice *dev, unsigned int bitlen,
                              const void *dout, void *din, unsigned long flags)
{
    //SPI bus controller device (struct udevice *)
    //Pointer to data to transmit (TX buffer)
    //Pointer to buffer to store received data (RX buffer)
    //flags - Start/stop flags (like SPI_XFER_BEGIN, SPI_XFER_END)
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);
    unsigned int len = bitlen / 8; //compute the number of bytes.
    const uint8_t *tx = dout;
    uint8_t *rx = din;
    //const uint8_t *tx = dout;
    //uint8_t *rx = din;
    unsigned int i;

    for (i = 0; i < len; i++) {
        /* Wait until TX FIFO is not full */
        //so that new data can be added :/
        while (readl(priv->base + SPI_REG_FIFO_STATUS) & SPI_TX_FULL)
            cpu_relax();

        /* Write one byte */
        writel(tx ? tx[i] : 0xFF, priv->base + SPI_REG_TXDATA);

        /* Wait for TX done / RX ready */
        while (!(readl(priv->base + SPI_REG_STATUS) & SPI_TX_DONE))
            cpu_relax();

        /* Read received data */
        if (rx)
            rx[i] = readl(priv->base + SPI_REG_RXDATA) & 0xFF;
    }

    return 0;
}


static int mindgrove_spi_set_speed(struct udevice *dev, uint speed,SPI_Config_t config)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);

    priv->freq_hz = speed;
    config->bit_rate=speed; //this corresponds to the speed
    //writel(calculate_clk_div(speed), priv->base + SPI_REG_CLK_DIV);
    SPI_Configure_Clock_In_Hz(config);
    return 0;
}

static int mindgrove_spi_set_mode(struct udevice *dev, uint mode)
{
    struct mindgrove_spi_priv *priv = dev_get_priv(dev);
    priv->mode = mode;
    //master 0 slave 1 
    //writel(mode, priv->base + SPI_REG_COMM_CTRL);
    //configured in master mode value;
    config->master_mode=mode;
    SPI_CTRL_Config(config);
    return 0;
}


static int mindgrove_spi_cs_info(struct udevice *bus)
{
    //Im not sure if its ok for hw control :/
    //uint32_t ncs_state = spi_read_ncs_state(config->spi_number);
    uint ncs_state =sspi_instance[config->spi_number] -> NCS_CTRL;
    /* Provide chip select GPIO or other CS control details */
    bool is_sw_control = (ncs_state & SPI_NCS_SW(1)) != 0;
    bool is_hw_control = !is_sw_control;
    bool cs_selected = (ncs_state & SPI_NCS_SELECT(1)) != 0;

    printf("SPI%d CS control: %s, selected: %d\n",
       config->spi_number,
       is_sw_control ? "Software" : "Hardware",
       cs_selected);

    return 0;
}


static const struct dm_spi_ops mindgrove_spi_ops = {
    .claim_bus   = mindgrove_spi_claim_bus,
    .release_bus = mindgrove_spi_release_bus,
    .xfer        = mindgrove_spi_xfer,
    .set_speed   = mindgrove_spi_set_speed,
    .set_mode    = mindgrove_spi_set_mode,
    .cs_info     = mindgrove_spi_cs_info,
};


static const struct udevice_id mindgrove_spi_ids[] = {
    { .compatible = "mindgrove,secure-iot-spi" },
    { }
};

U_BOOT_DRIVER(mindgrove_spi) = {
    .name           = "mindgrove_spi",
    .id             = UCLASS_SPI,
    .of_match       = mindgrove_spi_ids,
    .ops            = &mindgrove_spi_ops,
    .of_to_plat     = mindgrove_spi_of_to_plat,
    .probe          = mindgrove_spi_probe,
    .priv_auto      = sizeof(struct mindgrove_spi_priv),
};
