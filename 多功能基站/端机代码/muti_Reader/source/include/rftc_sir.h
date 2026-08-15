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
//-----------------------------------------------------------------------------
// Routines to support sir operations.
//-----------------------------------------------------------------------------
#ifndef __RFTC_SIR_H__
#define __RFTC_SIR_H__

int rftc_sir_init(struct macops* themacops);
int rftc_sir_runcoarsefullscan(struct macops* themacops,unsigned char step_size, unsigned char scan_size);
int rftc_sir_run3by3matrixscan(struct macops* themacops);
int rftc_sir_deinit(struct macops* themacops);
int rftc_sir_pre_algo(struct macops* themacops);
int rftc_sir_runfullalgo(struct macops* themacops);
int rftc_sir_post_algo(struct macops* themacops);
int rftc_sir_manual_fullscan(struct macops *themacops, int *result);
int rftc_ant_chk(void);
#endif
