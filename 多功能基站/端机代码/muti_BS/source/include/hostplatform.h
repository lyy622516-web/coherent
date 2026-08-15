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
#ifndef H_HOSTPLATFORM_H
#define H_HOSTPLATFORM_H

/* Enumeration of available platforms */
enum
{
    PLATFORM_FM15F366       =  (0),
    PLATFORM_FM15F366_A,

    NUM_PLATFORMS,
//  PLATFORM_UNDEFINED     =  (0xFFFFFFFF)
	  PLATFORM_UNDEFINED     =  (0xFFFF)
};

typedef struct hostplatform_formatoemdata_s 
{
    unsigned int address;
    unsigned int data;
} hostplatform_formatoemdata_t;

#define NUM_OEMCFG_SIR_ENTRIES  (2)

/*****************************************************************************/
/* Defines for HST_RFTC_CAL_RFFWDPWR_A2 to HST_RFTC_CAL_RFFWDPWR_A0          */
/*****************************************************************************/
#define NUM_CAL_RFFWDPWR_ENTRIES     3

#define CAL_RFFWDPWR_A2_FM15F336    0xFFFFFFEF // -0.000001
#define CAL_RFFWDPWR_A1_FM15F336    0x000573EA // 0.0213
#define CAL_RFFWDPWR_A0_FM15F336    0xF3C7AE14 // -12.22

/*****************************************************************************/
/* Defines for HST_RFTC_CAL_RFREVPWR_A2 to HST_RFTC_CAL_RFREVPWR_A0          */
/*****************************************************************************/
#define NUM_CAL_RFREVPWR_ENTRIES     3

#define CAL_RFREVPWR_A2_FM15F336   0x00000000 //
#define CAL_RFREVPWR_A1_FM15F336   0x0004DD2F // 0.019
#define CAL_RFREVPWR_A0_FM15F336   0xEFCF5C29 // -16.19

/*****************************************************************************/
/* Defines for HST_RFTC_CAL_PA_BIAS_DAC                                      */
/*****************************************************************************/
#define NUM_CAL_PA_BIAS_DAC_ENTRIES     1

#define CAL_PA_BIAS_DAC_FM15F336         0
/*****************************************************************************/
/* Defines for HST_RFTC_CAL_RSSI                                             */
/*****************************************************************************/
#define NUM_CAL_RSSI                            1

#define CAL_EPC_RSSI_FM15F336            0xFFFFFBB4 // -110 dBm Reference

extern const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a2[NUM_PLATFORMS];
extern const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a1[NUM_PLATFORMS];
extern const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a0[NUM_PLATFORMS];
extern const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a2[NUM_PLATFORMS];
extern const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a1[NUM_PLATFORMS];
extern const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a0[NUM_PLATFORMS];

extern const unsigned int host_platform_defaults_hst_rftc_cal_pa_bias_dac[NUM_PLATFORMS];
//extern const unsigned int host_platform_defaults_hst_rftc_cal_epc_rssi[NUM_PLATFORMS];

//extern const hostplatform_formatoemdata_t host_platform_formatoem_sjc_defaults[NUM_OEMCFG_SIR_ENTRIES];

extern const hostif_macreg_default_value_init_table_t  hostif_platform_init_table_list[];

#endif //H_HOSTPLATFORM_H
