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
#ifndef H_RFIDHWIF_H
#define H_RFIDHWIF_H

#ifdef RFTC_DEBUGSHELL
/* The contents of this file are only required when enabling the debug shell */

/* RF Transceiver Control debugshell function */
extern int rftc_debugshell(struct macops* themacops);

#endif /* ifdef RFTC_DEBUGSHELL */

#endif /* H_RFIDHWIF_H -- way at the top*/
