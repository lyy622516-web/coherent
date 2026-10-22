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
#include <string.h>
#include <rftc_profiles.h>
#include "rftc_chanctl.h"
#include <math.h>
/* Local LBT Configuration Functions */
static int rftc_lbt_collect_lbt_result(struct macops* themacops,
                                       lbt_result_t* lbt_result_p,
                                       unsigned int intfPresent,
                                       unsigned int rssi,
                                       signed   int lbt_chans);

/* Defines for determing interferer offset value to report in LBT status packet */
#define RFTC_LBT_INTERFERER_POSITIVE_OFFSET(__x) (__x + (__x-1))
#define RFTC_LBT_INTERFERER_NEGATIVE_OFFSET(__x) ((-2)*(signed)(__x))
/*
 *****************************************************************************
 * NAME:    rftc_lbt_is_intf_present
 * DESC:    Performs LBT on the channel specified by NextFreqChan
 * USES:    Uses the following MAC virtual registers:
 *            None.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************
 */
int rftc_lbt_is_intf_present(struct macops* themacops,
                             lbt_result_t* lbt_result_p )
{
    int retval = 0;
    unsigned int listenTime;
    signed   int lbt_chans = (signed)themacops->rftc.api.lbtopts.lbt_params.lbt_chans;
    unsigned int intfPresent;
    int rssi;

    retval |= themacops->hostif.loc_rd_reg(HST_PROTSCH_FTIME,&listenTime);

    if(lbt_chans == 0)
    {
        retval |= rftc_lbt_listen_on_channel(themacops, &intfPresent, &rssi, listenTime, 0, 0);
    }
    else
    {
        retval |= rftc_lbt_listen_on_channel(themacops, &intfPresent, &rssi, listenTime, 0, 0);
        if ( intfPresent == 0 )
        {
            retval |= rftc_lbt_listen_on_channel(themacops, &intfPresent, &rssi, listenTime, 0, 0);
        }
    }
    retval |= rftc_lbt_collect_lbt_result(themacops, lbt_result_p, intfPresent, rssi, lbt_chans);


    return retval;
}

/*
 *****************************************************************************
 * NAME:    rftc_lbt_init_params
 * DESC:    Initializes LBT parameters from the MAC registers.
 * USES:    Uses the following MAC virtual registers:
 *            HST_PROTSCH_LBTCFG
 *            HST_PROTSCH_LBTRSSI
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************
 */
int rftc_lbt_init_params(struct macops* themacops)
{
    int retval = 0;
    unsigned int regval;
    lbt_params_t lbt_params;

    /* First, memset the lbt_params structure in macops */
    memset( &(themacops->rftc.api.lbtopts.lbt_params), 0x0, sizeof(lbt_params_t) );

    /* Read in the LBT parameters from the MAC registers */
    regval = 0;
    retval = themacops->hostif.loc_rd_reg(HST_PROTSCH_LBTCFG, &regval);
    if (0 != retval)
    {
        goto done_exit;
    }

    lbt_params.lbt_enabled   = HST_PROTSCH_LBTCFG_IS_LBT(regval)      ? 1 : 0;
    lbt_params.scan_enabled  = HST_PROTSCH_LBTCFG_IS_SCANMODE(regval) ? 1 : 0;
    lbt_params.lbt_chans     = HST_PROTSCH_LBTCFG_GET_LBT_CHANS(regval);
    lbt_params.lbt_gain      = HST_PROTSCH_LBTCFG_GET_LBT_GAIN(regval);

    /* Read in the RSSI threshold */
    regval = 0;
    retval = themacops->hostif.loc_rd_reg(HST_PROTSCH_LBTRSSI, &regval);
    if (0 != retval)
    {
        goto done_exit;
    }

    lbt_params.rssi_threshold = HST_PROTSCH_LBTRSSI_GET_LBTTHR(regval);

    /* Set the N multiplier offset when locking the PLL */
    /* need to tune the PLL at fcenter + 250 kHz when performing LBT. (Dicated by the filter settings.) */
    lbt_params.n_mult_offset = 1;
    /* Copy the LBT params into the main RFTC LBT OPTS structure */
    memcpy( &(themacops->rftc.api.lbtopts.lbt_params), &lbt_params, sizeof(lbt_params_t) );

#if 1
    /* Print the LBT params */
    themacops->dbg.pr_ser("LBT Params:\n\r");
    themacops->dbg.pr_ser("  LBT Enabled:    %d\n\r", themacops->rftc.api.lbtopts.lbt_params.lbt_enabled);
    themacops->dbg.pr_ser("  Scan Enabled:   %d\n\r", themacops->rftc.api.lbtopts.lbt_params.scan_enabled);
    themacops->dbg.pr_ser("  LBT Chans:      %d\n\r", themacops->rftc.api.lbtopts.lbt_params.lbt_chans);
    themacops->dbg.pr_ser("  LBT Gain:       %d\n\r", themacops->rftc.api.lbtopts.lbt_params.lbt_gain);
    themacops->dbg.pr_ser("  RSSI Threshold: %d\n\r", themacops->rftc.api.lbtopts.lbt_params.rssi_threshold);
    themacops->dbg.pr_ser("  N Mult Offset:  %d\n\r", themacops->rftc.api.lbtopts.lbt_params.n_mult_offset);
#endif

done_exit:
    return retval;
}

double calc_rssi(unsigned short nb_rssi,unsigned int rssi_compensation)
{
    /*******640k           temp_rssi=0x34 *********/
    /*******400K 300k 250K temp_rssi=0x4C *********/
    /*******80k  160k      temp_rssi=0x5D *********/
    double x, y;
    int a, b;
    double rssi;
    //double angle;
    a = (nb_rssi& 0xff)  - 10.0 - rssi_compensation;
    b = ((nb_rssi>>8)& 0xff) - 10.0 - rssi_compensation;
    x = pow(10, a / 20.0);
    y = pow(10, b / 20.0);
    //angle = atan(x/y) * 180.0 / 3.1415926535;//计算相位使用
    rssi = sqrt(x*x + y*y);
    rssi = 20.0 * log10(rssi) + 10.0 - 56.0 + 3.0; // gain 51
    return rssi;
}

/*******************************LBT test*************************/
int get_lbt_rssi(struct macops* themacops)
{
    int retval = 0;
    double rssi[5];
    int average_rssi;
    unsigned short nb_rssi=0;
    unsigned short regTxcfg,regRctune;
    unsigned int rssi_compensation;
    (void)themacops->cpu.wr_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, 1);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_UMIX_CTL, 0x0430);
    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(retval != 0) return retval;
    /*lock the pll */
    /**********************************************/
    //FCC   pllmultoff=1，检测频率+250Khz
    //China pllmultoff=2，检测频率+250Khz
    //欧标  pllmultoff=2，检测频率+200Khz
    if ((retval = rftc_lockfreqchan(themacops,1)) != 0) {
        /* return without modifying macerrno */
        return(retval);
    }
    /* clear fifo */
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8044);//digit 载波
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_RXFIF0, 0x8000);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0044);

    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0x0FD8);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x8000);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0x0FD8); // field on, DSB:7fd8, ssb:7fdc
    (void)themacops->cpu.delay_us(300);

    /* ramp on */
    regTxcfg |= 0x645;
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg); // cwon
    regTxcfg |= 0x100;
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg); // rampup
    themacops->cpu.delay_us(500);//延时
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0x077b);//0x073b->0x077b
    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_RC_TUNE_CAP_MO, &regRctune);
    if(retval != 0) return retval;
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CAP_MO, 0x7F5A);//
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RX_SCR, 0x3F00);//
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0000);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0002);
    for(uint8_t i = 0; i <5; i++)
    {
        (void)themacops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI, 0xFFFF);
        (void)themacops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x803f); // start nb rssi
        (void)themacops->cpu.delay_us(100);
        (void)themacops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0); // start nb rssi
#if RFTC_PER_TAG_RSSI
        (void)themacops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI_STATE, &(themacops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
        (void)themacops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI, &(themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
        //printf("themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES = %d,%d\r\n", (themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES>>8)&0xff, themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES&0xff);
        nb_rssi = themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES;
#endif
        (void)themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_RSSIAVECFG,&rssi_compensation);
        rssi[i]=calc_rssi(nb_rssi,rssi_compensation);
        //printf("rssi[%d] = %f\r\n",i,rssi[i]);
    }
    average_rssi = (rssi[1] + rssi[2] + rssi[3] +  rssi[4])/4;
    printf("average_rssi = %d\r\n",average_rssi);
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CAP_MO, regRctune);//
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RX_SCR, 0x3E40);//
    (void)themacops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0000);

    return average_rssi;
}
/*
 *****************************************************************************
 * NAME:    rftc_lbt_listen_on_channel
 * DESC:    Performs LBT measurement on current channel
 *          Cordic Configuration Override
 *          0 = Normal Operation, sequence through cordic indexes
 *          1 = Directly use cordicOverrideValue for cordic configuration
 *          2 = Use cordicOverrideValue as index into internal cordics
 * USES:    Uses the following MAC virtual registers:
 *            None.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************
 */
int rftc_lbt_listen_on_channel(struct macops* themacops,
                               unsigned int *intfPresent,   /* 0 = not present, 1 = present */
                               int *rssi,          /* Interferer RSSI level */
                               unsigned int listenTimeUs,   /* Max Listen Time in us */
                               unsigned int cordicOverride, /* Cordic Configuration Override */
                               unsigned int cordicOverrideValue)   /* Cordic Configuration Override Value */
{
    int retval = 0;
    unsigned int listenstart =0;
    unsigned int elapsedTime = 0;

    rftc_lbtops_t* lbtops_p = &(themacops->rftc.api.lbtopts);

    *intfPresent = 0;

    themacops->cpu.get_lltimer(&listenstart);

    while(elapsedTime <= listenTimeUs)
    {
//      themacops->cpu.delay_ms(RFSENSE_LBT_CFG_SETTLE_TIME);
        *rssi = get_lbt_rssi(themacops);
        if(*rssi >= (int)lbtops_p->lbt_params.rssi_threshold)
        {
            *intfPresent = 1;
            goto done_exit;
        }
        if ( retval )
        {
            goto done_exit;
        }
        elapsedTime = themacops->cpu.diff_us(listenstart);
    }

done_exit:
    return retval;
}
/*
 *****************************************************************************
 * NAME:    rftc_lbt_collect_lbt_result
 * DESC:    Constructs the LBT status to be returned to the CSM layer
 * USES:    Uses the following MAC virtual registers:
 *            None.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************
 */
int rftc_lbt_collect_lbt_result(struct macops* themacops,
                                lbt_result_t* lbt_result_p,
                                unsigned int intfPresent,
                                unsigned int rssi,
                                signed   int lbt_chans)
{
    int retval = 0;
    /* memset the lbt_status structure */
    memset(lbt_result_p, 0x0, sizeof(lbt_result_t));
    /* LBT Result */
    lbt_result_p->intf_present = intfPresent;
    lbt_result_p->rssi         = rssi;
    return (retval);
}


