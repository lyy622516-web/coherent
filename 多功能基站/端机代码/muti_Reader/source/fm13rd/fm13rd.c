/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/
#include <mac.h>

/********* FIR滤波器*****************/
signed short rxFirCoeff[64] = {
    -72,   -149,   -121,    -70,   -182,   -332,   -263,   -178,   -424,
        -668,   -458,   -311,   -806,  -1162,   -656,   -422,  -1349,  -1825,
        -761,   -408,  -2088,  -2696,   -591,    -54,  -3184,  -4015,    377,
        1409,  -5780,  -7999,   7540,  27707,  27707,   7540,  -7999,  -5780,
        1409,    377,  -4015,  -3184,    -54,   -591,  -2696,  -2088,   -408,
        -761,  -1825,  -1349,   -422,   -656,  -1162,   -806,   -311,   -458,
        -668,   -424,   -178,   -263,   -332,   -182,    -70,   -121,   -149,
        -72
    };//带通

/* globals for this module only */
static struct macops* FM13RDif_macops;
static int FM13RDif_bus_en(void);
static int FM13RDif_bus_dis(void);
static int FM13RDif_power_off(void);
static int FM13RDif_power_on(void);
static int FM13RDif_power_on_dig(void);
static int FM13RDif_power_on_ana(void);
static int FM13RDif_power_off_dig(void);
static int FM13RDif_power_off_ana(void);
static int FM13RDif_assert_reset(void);
static int FM13RDif_deassert_reset(void);
static int FM13RDif_enable_clocks(void);
static int FM13RDif_disable_clocks(void);

static int FM13RDif_bus_en(void)
{
    if(FM13RDif_macops->FM13RDif.bus == 0)
    {
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_8, LL_GPIO_ALT_5);   // qspia.sck
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_9, LL_GPIO_ALT_5);   // qspia.d0
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_10, LL_GPIO_ALT_5);  // qspia.d1
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_11, LL_GPIO_ALT_5);  // qspia.d2
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_12, LL_GPIO_ALT_5);  // qspia.d3
        LL_GPIO_SetPinMux(GPIOA, GPIO_PIN_13, LL_GPIO_ALT_5);  // qspia.ncs

        QSPI->CLKCFG = 0x00;//0x04:8分频  0x06:16分频 0x00:2分频 45M 0x08:32分频
        QSPI->IOMODE = 0x0045;
        QSPI->DLEN = 2;
        QSPI->RXFIFOCFG = 0x0021;
        QSPI->TXFIFOCFG = 0x0001;
        QSPI->SAMPCFG = 0x000B;
        QSPI->CFG = 0x03;
        //FM13RDif_macops->FM13RDif.wr_reg(FM13RD_REG_QSPI_CFG, 0x0733);
        //QSPI->IOMODE = 0x03CF;
    }
    else
    {
        LL_GPIO_InitTypeDef GPIO_InitStruct;

        GPIO_InitStruct.PuPd	= LL_GPIO_PULL_NO;
        GPIO_InitStruct.Alt		= LL_GPIO_ALT_7;

        // A/D0 - A/D3
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
        LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        // A/D4 - A/D11
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
        LL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        // A/D12 - A/D15
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
        LL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        // FSMC A16-A17
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        LL_GPIO_Init(GPIOC,&GPIO_InitStruct);

        // CONTROL, noe nwe, clk, nl, ne
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6;
        LL_GPIO_Init(GPIOD,&GPIO_InitStruct);

        MODIFY_REG(FSMC->CTRL,0x1F0, 0x01 << FSMC_CRTL_WIDTH_Pos   |
                   0x00 << FSMC_CRTL_WAITEN_Pos  |
                   0x00 << FSMC_CRTL_WAITPOL_Pos |
                   0x00 << FSMC_CRTL_CKKEN_Pos);
        MODIFY_REG(FSMC->EXTM,0x0F,  0x00 << FSMC_EXTM_EN_Pos      |
                   0x00 << FSMC_EXTM_RDFIFOEN_Pos|
                   0x00 << FSMC_EXTM_WRFIFOEN_Pos|
                   0x00 << FSMC_EXTM_GPIOEN_Pos);
        MODIFY_REG(FSMC->CTRL, FSMC_CRTL_MODE, 0x2);

        MODIFY_REG(FSMC->ARDT, 0xFFFFFF, 0x200F11);
        MODIFY_REG(FSMC->AWRT, 0xFFFFFF, 0x200F11);
        MODIFY_REG(FSMC->SYNCT, FSMC_SYNCT_CLKDIV, 0);
        LL_FSMC_Enable(FSMC);
    }

    return 0;
}

static int FM13RDif_bus_dis(void)
{
    QSPI->CFG = 0x00;
    QSPI->IOMODE = 0x0045;

    return 0;
}

/* 长时间开场时，即使上层忽略返回值也能在下一次调度时停止。 */
static int inventory_qspi_fault(void)
{
    if (!(protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY))
        return 0;
    if (!protsched_state.inventory_fault)
        protsched_state.inventory_fault = RFTC_ERR_XVCR_HEALTH_CHECK_FAIL;
    return -1;
}

int FM13RDif_wr_reg(unsigned short addr, unsigned short data)
{
    int outtime = 10000;

    if(FM13RDif_macops->FM13RDif.bus == 0)
    {
        QSPI->SOFTCLR = 1 << QSPI_SOFTCLR_TXFIFO_Pos;
        QSPI->SOFTCLR = 0;
        QSPI->DLEN = 2;
        QSPI->FADDR = addr & 0xff;
        QSPI->CMD = (1<<QSPI_CMD_RDNWRCMDREG_Pos) | (addr>>8);
        QSPI->TXFIFOD = data>>8;
        QSPI->TXFIFOD = data&0xff;
        QSPI->CFG |= 1<<QSPI_CFG_TXSTARTREG_Pos;
        outtime = 10000;
        while (((QSPI->STATUS & 0x1) == 0) && (outtime--))
        {
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
        if (outtime < 0 && inventory_qspi_fault())
            return -1;
    }
    else
    {
        REG32(0x18040000) = addr;
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        REG32(0x18060000) = data;
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
    }
    return 0;
}

int FM13RDif_rd_reg(unsigned short addr, unsigned short *data)
{
    int outtime = 10000;

    if(FM13RDif_macops->FM13RDif.bus == 0)
    {
        QSPI->SOFTCLR = 1 << QSPI_SOFTCLR_RXFIFO_Pos;
        QSPI->SOFTCLR = 0;
        QSPI->DLEN = 2;
        QSPI->FADDR = addr & 0xff;
        QSPI->CMD = (0<<QSPI_CMD_RDNWRCMDREG_Pos) | 0x80 | (addr>>8);
        QSPI->CFG |= 1<<QSPI_CFG_TXSTARTREG_Pos;
        outtime = 10000;
        while (((QSPI->STATUS & 0x1) == 0) && (outtime--))
        {
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
        if (outtime < 0 && inventory_qspi_fault())
        {
            *data = 0;  // 部分接收流程只检查返回的数据
            return -1;
        }
        *data = (QSPI->RXFIFOD) << 8;
        *data |= QSPI->RXFIFOD;
    }
    else
    {
        REG32(0x18040000) = addr;
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        *data = REG32(0x18060000);
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
    }

    return 0;
}

int FM13RDif_wr_regs(unsigned short addr, unsigned short *data, int len)
{
    int outtime = 10000;
    addr |= 0x1000;

    if(FM13RDif_macops->FM13RDif.bus == 0)
    {
        int i;
        uint8_t wholeBytesToSend;
        uint8_t fifoUsedCount, fifoAvailCount;

        len <<= 1;
        len %= 256;
        wholeBytesToSend = len;

        QSPI->SOFTCLR = 1 << QSPI_SOFTCLR_TXFIFO_Pos;
        QSPI->SOFTCLR = 0;
        QSPI->FADDR = addr & 0xff;
        QSPI->CMD = (1<<QSPI_CMD_RDNWRCMDREG_Pos) | (addr>>8);
        QSPI->DLEN = len;

        if(len > 32)
        {
            for(i = 0; i < 32; i+=2) {
                QSPI->TXFIFOD = *data>>8;
                QSPI->TXFIFOD = *data&0xff;
                data++;
            }
            fifoAvailCount = 0;
            wholeBytesToSend -= 32;
        }
        else
        {
            for(i = 0; i < len; i+=2) {
                QSPI->TXFIFOD = *data>>8;
                QSPI->TXFIFOD = *data&0xff;
                data++;
            }
            fifoAvailCount = 32 - len;
            wholeBytesToSend -= len;
        }
        QSPI->CFG |= 1<<QSPI_CFG_TXSTARTREG_Pos;

        //fifoAvailCount = 0;
        while(wholeBytesToSend > 0)
        {
            if(fifoAvailCount < 4) {
                outtime = 100000;
                do {
                    fifoUsedCount = (QSPI->TXFIFOS >> 4) & 0x3F;
                } while((fifoUsedCount >= 24) && (outtime--));
                if (outtime < 0 && inventory_qspi_fault())
                    return -1;
                fifoAvailCount = 32 - fifoUsedCount;
            }

            QSPI->TXFIFOD = *data>>8;
            QSPI->TXFIFOD = *data&0xff;
            data++;
            wholeBytesToSend-=2;
            fifoAvailCount-=2;
        }

        outtime = 10000;
        while (((QSPI->STATUS & 0x1) == 0) && (outtime--))
        {
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
        if (outtime < 0 && inventory_qspi_fault())
            return -1;
    }
    else
    {
        REG32(0x18040000) = addr;
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        while (len--)
        {
            REG32(0x18060000) = *data++;
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
    }
    return 0;
}

int FM13RDif_rd_regs(unsigned short addr, unsigned short *data, int len)
{
    int outtime = 0;

    addr |= 0x1000;

    if(FM13RDif_macops->FM13RDif.bus == 0)
    {
        uint8_t fifoAvailCount = 0;
        uint8_t receivedBytes = 0;

        len <<= 1;
        len %= 256;

        QSPI->SOFTCLR = 1 << QSPI_SOFTCLR_RXFIFO_Pos;
        QSPI->SOFTCLR = 0;
        QSPI->DLEN = len;
        QSPI->FADDR = addr & 0xff;
        QSPI->CMD = (0<<QSPI_CMD_RDNWRCMDREG_Pos) | 0x80 | (addr>>8);
        QSPI->CFG |= 1<<QSPI_CFG_TXSTARTREG_Pos;
        outtime = 10000;
        while ((receivedBytes != len) && (outtime--))
        {
            fifoAvailCount = (QSPI->RXFIFOS >> 3) & 0x3F;
            if(fifoAvailCount) {
                outtime = 10000;
                *data <<= 8;
                *data |= QSPI->RXFIFOD;
                receivedBytes += 1;
                if((receivedBytes % 2) == 0) data++;
            }
        }
        if (outtime < 0 && inventory_qspi_fault())
            return -1;
    }
    else
    {
        REG32(0x18040000) = addr;
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        *data = REG32(0x18060000); // for fpga timing
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        while (len--)
        {
            *data++ = REG32(0x18060000);
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
    }
    return 0;
}

static int FM13RDif_enable_clocks(void)
{
    int retval = 0;

    /* enable the TCXO_E pin on FM13RD */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_TCXO_EN, CPUIO_TCXO_EN, 1);

    return retval;
}

static int FM13RDif_disable_clocks(void)
{
    int retval = 0;

    /* disable the TCXO_E pin on FM13RD */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_TCXO_EN, CPUIO_TCXO_EN, 0);

    return retval;
}

static int FM13RDif_power_on_dig(void)
{
    int retval = 0;

    /* enable P18_EN VDDIO_EN pin */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_P18_EN, CPUIO_P18_EN, 1);
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_VDDIO_EN, CPUIO_VDDIO_EN, 1);

    return retval;
}

static int FM13RDif_power_on_ana(void)
{
    int retval = 0;

    /********开PA电源******/
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, 1); //=====lg=========
    /* enable P33_PLL_EN */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_P33_EN, CPUIO_P33_EN, 1);
    return retval;
}

static int FM13RDif_power_off_dig(void)
{
    int retval = 0;

    /* disable P18_EN and VDDIO_EN pin */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_P18_EN, CPUIO_P18_EN, 0);
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_VDDIO_EN, CPUIO_VDDIO_EN, 0);
    return retval;
}

static int FM13RDif_power_off_ana(void)
{
    int retval = 0;

    /* disable P33_PLL_EN */
    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_P33_EN, CPUIO_P33_EN, 0);
	  if(psam_online_flag)
		{
		   retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, 1);////=====lg=========
		}
		else
		{
		   retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, 0);////=====lg=========
		}
    return retval;
}

static int FM13RDif_assert_reset(void)
{
    int retval = 0;

    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_FM13RD_RESET, CPUIO_FM13RD_RESET, 0);

    return retval;
}

static int FM13RDif_deassert_reset(void)
{
    int retval = 0;

    retval = FM13RDif_macops->cpu.wr_gpio(CPUPORT_FM13RD_RESET, CPUIO_FM13RD_RESET, 1);

    return retval;
}

static int FM13RDif_power_on(void)
{
    int retval = 0;

    /* power stuff on in this order:
    - assert FM13RD reset
    - power on digitial sections
    - power on analog sections
    - de-assert FM13RD */

    retval = FM13RDif_assert_reset();
    if(retval != 0)
    {
        goto done_exit;
    }

    retval = FM13RDif_power_on_dig();
    if(retval != 0)
    {
        goto done_exit;
    }

    retval = FM13RDif_power_on_ana();
    if(retval != 0)
    {
        goto done_exit;
    }

    retval = FM13RDif_enable_clocks();
    if(retval != 0)
    {
        goto done_exit;
    }

    /* wait 1000us */
    FM13RDif_macops->cpu.delay_us(1000);

    /* now enable the bus  - we do this here, while FM13RD is held in reset
    so that it doesn't interpret any transiet signals that might be caused
    while initializing the bus.*/
    retval = FM13RDif_bus_en();
    if(retval != 0)
    {
        goto done_exit;
    }

    /* wait 1000us */
    FM13RDif_macops->cpu.delay_us(1000);

    retval = FM13RDif_deassert_reset();
    if(retval != 0)
    {
        goto done_exit;
    }

    /* wait */
    FM13RDif_macops->cpu.delay_ms(10);

    /* switch qspi */
    FM13RDif_switch_qspi();
done_exit:
    return retval;
}

static int FM13RDif_power_off(void)
{
    int retval;
    retval = 0;

    /* power off in this order:
    1) disable bus
    2) assert reset
    3) power down analog sections
    4) power down digital sections */
    /* now enable the bus */
    retval = FM13RDif_bus_dis();
    /* we attempt to shut everything off! */
    retval = FM13RDif_assert_reset();

    retval = FM13RDif_disable_clocks();
    retval = FM13RDif_power_off_ana();
    retval = FM13RDif_power_off_dig();

    /* wait 1000us */
    FM13RDif_macops->cpu.delay_us(1000);

    return retval;
}

int FM13RDif_switch_qspi(void)
{
    int retval = 0;

    retval = FM13RDif_macops->FM13RDif.wr_reg(FM13RD_REG_QSPI_CFG, 0x0733);
    QSPI->IOMODE = 0x03CF;

    return retval;
}

int FM13RDif_init(struct macops* themacops)
{
    int retval;

    retval = 0;

    /* first assign the macops pointer */
    FM13RDif_macops = themacops;

    /* set the FM13RDif members of macops */
    FM13RDif_macops->FM13RDif.wr_reg         = FM13RDif_wr_reg;
    FM13RDif_macops->FM13RDif.rd_reg         = FM13RDif_rd_reg;
    FM13RDif_macops->FM13RDif.wr_regs        = FM13RDif_wr_regs;
    FM13RDif_macops->FM13RDif.rd_regs        = FM13RDif_rd_regs;
    FM13RDif_macops->FM13RDif.power_off      = FM13RDif_power_off;
    FM13RDif_macops->FM13RDif.power_on       = FM13RDif_power_on;
    FM13RDif_macops->FM13RDif.power_on_dig   = FM13RDif_power_on_dig;
    FM13RDif_macops->FM13RDif.power_on_ana   = FM13RDif_power_on_ana;
    FM13RDif_macops->FM13RDif.power_off_dig  = FM13RDif_power_off_dig;
    FM13RDif_macops->FM13RDif.power_off_ana  = FM13RDif_power_off_ana;
    FM13RDif_macops->FM13RDif.assert_reset   = FM13RDif_assert_reset;
    FM13RDif_macops->FM13RDif.deassert_reset = FM13RDif_deassert_reset;
    FM13RDif_macops->FM13RDif.bus_en         = FM13RDif_bus_en;
    FM13RDif_macops->FM13RDif.bus_dis        = FM13RDif_bus_dis;

    /* reset overrun count on init */
    FM13RDif_macops->FM13RDif.rx_overruns = 0x00000000;

    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_TCXO_EN, CPUIO_TCXO_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_P18_EN, CPUIO_P18_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_VDDIO_EN, CPUIO_VDDIO_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_RESERV0_EN, CPUIO_RESERV0_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    themacops->cpu.wr_gpio(CPUPORT_RESERV0_EN, CPUIO_RESERV0_EN, 1);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_P33_EN, CPUIO_P33_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_FM13RD_RESET, CPUIO_FM13RD_RESET, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    FM13RDif_macops->cpu.cfg_gpio(CPUPORT_NIRQ0, CPUIO_NIRQ0, LL_GPIO_DIRECTION_IN, LL_GPIO_PULL_NO);//NIRQ0

    /* initialize the LED's - if they are available for use.*/
    if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
    {
        themacops->cpu.cfg_gpio(CPUPORT_LED0, CPUIO_LED0, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_UP);
        themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1); // led off
    }
    themacops->cpu.cfg_gpio(CPUPORT_LED3, CPUIO_LED3, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_UP);
    themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1); // led off

    /* power off ..*/
    FM13RDif_power_off();
    /* now power on - we do this here becuuase at init time
    FM13RD must be ready to accept register accesses by other
    components -- power management code can come into the picture
    later on and power down individual supplies etc..*/
    FM13RDif_power_on();
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_TEMP_ALARM, 0x80F3);//en temp 70
    if(retval != 0) return retval;
    return retval;
}
