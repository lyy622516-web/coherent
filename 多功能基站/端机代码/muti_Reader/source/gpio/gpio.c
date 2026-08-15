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

/* globals for this module only */
static struct macops* gpio_macops;

/* LOCAL function prototypes */
static int gpio_handle_write(void);
static int gpio_handle_read(void);
static int gpio_handle_cfg(void);
/*
  gpio_init

  Description:
  GPIO module initialization routine

  Returns on Success:
  0

  Returns on Failure:
  -1 - critical failure, macerrno updated appropriately
*/
int gpio_init(struct macops* themacops)
{
    int retval = 0;

    /* setup this module's macops pointer */
    gpio_macops = themacops;

#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS

    /* now setup the gpioops functions in macops */
    gpio_macops->gpio.handle_write = gpio_handle_write;
    gpio_macops->gpio.handle_read  = gpio_handle_read;
    gpio_macops->gpio.handle_cfg   = gpio_handle_cfg;

    /* load in data from oem config */
    if(gpio_macops->oemcfg.local_read(OEMCFGADDR_GPIO_AVAIL,
                                      &gpio_macops->gpio.oem_gpio_avail) != 0)
    {
        return(-1);
    }
    /* now configure the GPIO lines to default to input, pullups enabled*/
    gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, LL_GPIO_DIRECTION_IN, LL_GPIO_PULL_UP);
    gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, LL_GPIO_DIRECTION_IN, LL_GPIO_PULL_UP);
    gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, LL_GPIO_DIRECTION_IN, LL_GPIO_PULL_UP);
    gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, LL_GPIO_DIRECTION_IN, LL_GPIO_PULL_UP);

#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS
    return retval;
}

/*
  gpio_handle_write

  Description:
  Handles the WRGPIO command
   - see gpio.h, maccmds.h, maccmd_scheduler.c

  Returns on Success:
  0

  Returns on Failure:
  -1 - critical failure, macerrno updated appropriately
*/
static int gpio_handle_write(void)
{
    int retval = 0;
    unsigned int x = 0, outmskreg = 0, outvalreg = 0;

#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS

    /* pull in the output mask register */
    if(gpio_macops->hostif.loc_rd_reg(HST_GPIO_OUTMSK, &outmskreg) != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

    /* pull in the output value register */
    if(gpio_macops->hostif.loc_rd_reg(HST_GPIO_OUTVAL, &outvalreg) != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }


    /* check against the oem config gpio availability option */
    for(x = 0; x < NUM_MAC_GPIOS; x++)
    {
        if((outmskreg & (1 << x)) &&
                !OEMCFG_IS_GPIO_AVAIL(gpio_macops->gpio.oem_gpio_avail,x))
        {
            macerrno = CSM_ERR_GPIO_NOTAVAIL;
            retval = -1;
            goto done_exit;
        }
    }
    /* now write the data */
#ifdef GPIO_DMPWRITES
    gpio_macops->dbg.pr_ser("%s wrmsk=0x%x wrval=0x%x\r\n",
                            __FUNCTION__, wrmsk, wrval);
#endif //GPIO_DMPWRITES
    if(outmskreg & (1 << 0))
    {
        if(outvalreg & (1 << 0))
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, 1);
        }
        else
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, 0);
        }
    }

    if(outmskreg & (1 << 1))
    {
        if(outvalreg & (1 << 1))
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, 1);
        }
        else
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, 0);
        }
    }
    if(outmskreg & (1 << 2))
    {
        if(outvalreg & (1 << 2))
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, 1);
        }
        else
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, 0);
        }
    }
    if(outmskreg & (1 << 3))
    {
        if(outvalreg & (1 << 3))
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, 1);
        }
        else
        {
            gpio_macops->cpu.wr_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, 0);
        }
    }
done_exit:
#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS

    return retval;
}

/*
  gpio_handle_read

  Description:
  Handles the RDGPIO command
   - see gpio.h, maccmds.h, maccmd_scheduler.c

  Returns on Success:
  0

  Returns on Failure:
  -1 - critical failure, macerrno updated appropriately
*/
static int gpio_handle_read(void)
{
    int retval = 0, x;
    unsigned int inmskreg = 0,rddata = 0, txlen = 0;
    struct hostpkt_gpio_read rdpkt;
    struct hostif_txflags txflags;
#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS
    /* pull in the input mask register */
    if(gpio_macops->hostif.loc_rd_reg(HST_GPIO_INMSK, &inmskreg) != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }
    /* check against the oem config gpio availability option */
    for(x = 0; x < NUM_MAC_GPIOS; x++)
    {
        if((inmskreg & (1 << x)) &&
                !OEMCFG_IS_GPIO_AVAIL(gpio_macops->gpio.oem_gpio_avail,x))
        {
            macerrno = CSM_ERR_GPIO_NOTAVAIL;
            retval = -1;
            goto done_exit;
        }
    }
#ifdef GPIO_DMPREADS
    gpio_macops->dbg.pr_ser("%s rdmsk=0x%x rddata=0x%x\r\n",
                            __FUNCTION__, rdmsk, rddata);
#endif //GPIO_DMPWRITES

    /* setup common packet fields */
    rdpkt.cmn.pkt_ver  = RFID_PACKET_VER_GPIO_READ;
    rdpkt.cmn.flags    = 0;
    rdpkt.cmn.pkt_type = RFID_PACKET_TYPE_GPIO_READ;
    rdpkt.cmn.pkt_len  = RFID_PACKET_LEN_GPIO_READ;
    rdpkt.data = 0;
    if(inmskreg & (1 << 0))
    {
        gpio_macops->cpu.rd_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, &rddata);
        if(rddata)
        {
            rdpkt.data |= (1 << 0);
        }
    }

    if(inmskreg & (1 << 1))
    {
        gpio_macops->cpu.rd_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, &rddata);
        if(rddata)
        {
            rdpkt.data |= (1 << 1);
        }
    }

    if(inmskreg & (1 << 2))
    {
        gpio_macops->cpu.rd_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, &rddata);
        if(rddata)
        {
            rdpkt.data |= (1 << 2);
        }
    }
    if(inmskreg & (1 << 3))
    {
        gpio_macops->cpu.rd_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, &rddata);
        if(rddata)
        {
            rdpkt.data |= (1 << 3);
        }
    }
    /* now transmit */
    txlen = RFID_PACKET_FULL_BYTE_LEN(rdpkt.cmn.pkt_len);
    txflags.flags = HOSTTX_NONE;
    if(gpio_macops->hostif.tx((unsigned char*)&rdpkt, &txlen, &txflags) !=
            HOSTIF_IO_OK)
    {
        /* critical error - don't override macerrno*/
        retval = -1;
        goto done_exit;
    }

done_exit:
#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS
    return retval;
}

/*
  gpio_handle_cfg

  Description:
  Handles the CFGGPIO command
   - see gpio.h, maccmds.h, maccmd_scheduler.c

  Returns on Success:
  0

  Returns on Failure:
  -1 - critical failure, macerrno updated appropriately
*/
static int gpio_handle_cfg(void)
{
    int retval = 0;
    unsigned int cfgreg = 0,x = 0;

#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS

    /* pull in the config register */
    if(gpio_macops->hostif.loc_rd_reg(HST_GPIO_CFG, &cfgreg) != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

    /* check against the oem config gpio availability option */
    for(x = 0; x < NUM_MAC_GPIOS; x++)
    {
        if((cfgreg & (1 << x)) &&
                !OEMCFG_IS_GPIO_AVAIL(gpio_macops->gpio.oem_gpio_avail,x))
        {
            macerrno = CSM_ERR_GPIO_NOTAVAIL;
            retval = -1;
            goto done_exit;
        }
    }

#ifdef GPIO_DMPCFGS
    gpio_macops->dbg.pr_ser("%s cfgreg=0x%x\r\n",
                            __FUNCTION__, cfgval);
#endif //GPIO_DMPCFGS

    /* finally - configure it - with pullups disabled*/

    if(cfgreg & (1 << 0))
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, LL_GPIO_DIRECTION_OUT, 0x00000000);
    }
    else
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_0,CPUIO_GPIO_0, LL_GPIO_DIRECTION_IN, 0x00000000);
    }
    if(cfgreg & (1 << 1))
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, LL_GPIO_DIRECTION_OUT, 0x00000000);
    }
    else
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_1,CPUIO_GPIO_1, LL_GPIO_DIRECTION_IN, 0x00000000);
    }
    if(cfgreg & (1 << 2))
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, LL_GPIO_DIRECTION_OUT, 0x00000000);
    }
    else
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_2,CPUIO_GPIO_2, LL_GPIO_DIRECTION_IN, 0x00000000);
    }
    if(cfgreg & (1 << 3))
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, LL_GPIO_DIRECTION_OUT, 0x00000000);
    }
    else
    {
        gpio_macops->cpu.cfg_gpio(CPUPORT_GPIO_3,CPUIO_GPIO_3, LL_GPIO_DIRECTION_IN, 0x00000000);
    }
done_exit:
#ifdef GPIO_FUNCS
    gpio_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //GPIO_FUNCS
    return retval;
}

