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
#ifndef H_RFTC_TYPES_H
#define H_RFTC_TYPES_H

typedef unsigned char   Uint8;
typedef unsigned short  Uint16;
typedef unsigned int    Uint32;
typedef signed char     Int8;
typedef signed short    Int16;
typedef signed int      Int32;

#define MAX_SIZE_GROSS_GAIN_TABLE 95



typedef struct GrossGain_s {
    unsigned short pa_ctrl_1;
	  unsigned short pa_ctrl_2;
    unsigned short txmix_pwr;
	  unsigned short txlpf_ctl;
	  unsigned short pa_apc;
} GrossGain_t;

#endif /* ifndef H_RF_XCVR_H */
