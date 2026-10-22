/*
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

#ifndef __RFTC_CHANCTL_H__
#define __RFTC_CHANCTL_H__

#include <macfeat.h>

typedef enum {
    RX_FILTER,
    TX_FILTER,
    RX_FILTER_LBT,
    TX_FILTER_LBT
} FilterType_e;

int rftc_lockfreqchan(struct macops* themacops,int pllmultoff);
int rftc_lock_frequency(struct macops* themacops, int kHertz);
int rftc_unlock_frequency(struct macops* themacops);
int rftc_ramp_rf_power(struct macops* themacops,
                       unsigned int minHoldTime,
                       unsigned int *pTimeStampAt90Percent,
                       unsigned int cwon_flag);
int rftc_slam_rf_power_to_given_settings(  struct macops* themacops,
                                unsigned int minHoldTime,
                                unsigned int *pTimeStampAt90Percent,
                                unsigned int cwon_flag);											 
int rftc_cw_on(struct macops* themacops, unsigned int flags);
int rftc_cw_off(struct macops* themacops);
int rftc_set_antenna(struct macops* themacops, unsigned int port, unsigned int flags);
int rftc_enableexternalpa(struct macops *themacops);
int rftc_disableexternalpa(struct macops *themacops);
int rftc_extractinitialdrmxcvrregs(struct macops* themacops);
void rftc_set_externalpabias(float v);

#endif
