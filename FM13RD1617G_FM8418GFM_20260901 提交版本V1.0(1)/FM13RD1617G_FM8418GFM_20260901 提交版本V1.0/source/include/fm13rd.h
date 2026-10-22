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
#ifndef __FM13RD_H__
#define __FM13RD_H__

//#define REG_T(X)		    (*(volatile unsigned long *)(X))
//#define REG32(addr)     	(*((volatile unsigned long *)(addr)))

struct FM13RDif_ops
{
    /* FM13RD bus type, qspi or fsmc */
    unsigned int bus;
    
    /* write FM13RD register */
    int (*wr_reg)(unsigned short addr, unsigned short data);

    /* read FM13RD register */
    int (*rd_reg)(unsigned short addr, unsigned short* data);
    
    /* write FM13RD registers */
    int (*wr_regs)(unsigned short addr, unsigned short *data, int len);

    /* read FM13RD registers */
    int (*rd_regs)(unsigned short addr, unsigned short *data, int len);

    /* macro function to completely remove power to FM13RD supplies */
    int (*power_off)(void);

    /* macro function to apply power to all supplies */
    int (*power_on)(void);

    /* power on the FM13RD digital supplies */
    int (*power_on_dig)(void);

    /* power on the FM13RD analog supplies */
    int (*power_on_ana)(void);

    /* power off the FM13RD digital supplies */
    int (*power_off_dig)(void);

    /* power on the FM13RD analog supplies */
    int (*power_off_ana)(void);

    /* assert the FM13RD reset line */
    int (*assert_reset)(void);

    /* de-assert the FM13RD reset line also waits the appropriate amount of time for FM13RD to complete
    reset logic before returning to caller */
    int (*deassert_reset)(void);

    /* low level bus enable and disable routines */
    int (*bus_en)(void);
    int (*bus_dis)(void);
    
    unsigned int rx_overruns;
};
extern unsigned short rxFirCoeff[84];
/* Initialization function - called by CSM at power up*/
int FM13RDif_init(struct macops* themacops);
int FM13RDif_switch_qspi(void);

#endif

