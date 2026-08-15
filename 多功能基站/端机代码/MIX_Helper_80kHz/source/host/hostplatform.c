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

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFFWDPWR_A2                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a2[NUM_PLATFORMS] =
{
    CAL_RFFWDPWR_A2_FM15F336,
    CAL_RFFWDPWR_A2_FM15F336
};

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFFWDPWR_A1                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a1[NUM_PLATFORMS] =
{
    CAL_RFFWDPWR_A1_FM15F336,
    CAL_RFFWDPWR_A1_FM15F336
};

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFFWDPWR_A0                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rffwdpwr_a0[NUM_PLATFORMS] =
{
    CAL_RFFWDPWR_A0_FM15F336,
    CAL_RFFWDPWR_A0_FM15F336
};

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFREVPWR_A2                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a2[NUM_PLATFORMS] =
{
    CAL_RFREVPWR_A2_FM15F336,
    CAL_RFREVPWR_A2_FM15F336
};

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFREVPWR_A1                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a1[NUM_PLATFORMS] =
{
    CAL_RFREVPWR_A1_FM15F336,
    CAL_RFREVPWR_A1_FM15F336
};

/*****************************************************************************/
/* Default Values for HST_RFTC_CAL_RFREVPWR_A0                               */
/*****************************************************************************/
const unsigned int host_platform_defaults_hst_rftc_cal_rfrevpwr_a0[NUM_PLATFORMS] =
{
    CAL_RFREVPWR_A0_FM15F336,
    CAL_RFREVPWR_A0_FM15F336
};

/*****************************************************************************/
/* Default Values for SIR during Format OEM                        */
/*****************************************************************************/
//const hostplatform_formatoemdata_t host_platform_formatoem_sjc_defaults[NUM_OEMCFG_SIR_ENTRIES] =
//{
//    { OEMCFGADDR_SIR_CFG,     0x00003431 },
//    { OEMCFGADDR_HW_OPTIONS3, 0x00000011 }
//};

/******************************************************************************/
/* Table to initialize HST_RFTC_CAL_RFFWDPWR_A0 to A2 from OEM or FW Defaults */
/******************************************************************************/
const hostif_macreg_default_value_init_tuple_t  hostif_macreg_default_value_init_table_cal_rffwdpwr[] =
{
    { HST_RFTC_CAL_RFFWDPWR_A0, OEMCFGADDR_RFCAL_FWDPWR_A0, host_platform_defaults_hst_rftc_cal_rffwdpwr_a0 },
    { HST_RFTC_CAL_RFFWDPWR_A1, OEMCFGADDR_RFCAL_FWDPWR_A1, host_platform_defaults_hst_rftc_cal_rffwdpwr_a1 },
    { HST_RFTC_CAL_RFFWDPWR_A2, OEMCFGADDR_RFCAL_FWDPWR_A2, host_platform_defaults_hst_rftc_cal_rffwdpwr_a2 },
};

/******************************************************************************/
/* Table to initialize HST_RFTC_CAL_RFREVPWR_A0 to A2 from OEM or FW Defaults */
/******************************************************************************/
const hostif_macreg_default_value_init_tuple_t  hostif_macreg_default_value_init_table_cal_rfrevpwr[] =
{
    { HST_RFTC_CAL_RFREVPWR_A0, OEMCFGADDR_RFCAL_REVPWR_A0, host_platform_defaults_hst_rftc_cal_rfrevpwr_a0 },
    { HST_RFTC_CAL_RFREVPWR_A1, OEMCFGADDR_RFCAL_REVPWR_A1, host_platform_defaults_hst_rftc_cal_rfrevpwr_a1 },
    { HST_RFTC_CAL_RFREVPWR_A2, OEMCFGADDR_RFCAL_REVPWR_A2, host_platform_defaults_hst_rftc_cal_rfrevpwr_a2 },
};

const unsigned int host_platform_defaults_hst_rftc_cal_pa_bias_dac[NUM_PLATFORMS] =
{
    1860,//1860 2.7V 1930 2.8V
    1930
};

///********************************************************************************/
///* Table to initialize HST_RFTC_CAL_PA_BIAS_DAC from OEM or FW Defaults  */
///********************************************************************************/
const hostif_macreg_default_value_init_tuple_t  hostif_macreg_default_value_init_table_cal_pa_bias_dac[] =
{
    { HST_RFTC_CAL_PA_BIAS_DAC, OEMCFGADDR_CAL_PA_BIAS_DAC, host_platform_defaults_hst_rftc_cal_pa_bias_dac }
};

///********************************************************************************/
///* Table to initialize HST_RFTC_CAL_RSSI from OEM or FW Defaults                */
///********************************************************************************/
//const hostif_macreg_default_value_init_tuple_t  hostif_macreg_default_value_init_table_cal_epc_rssi[] =
//{
//    { HST_RFTC_CAL_EPC_RSSI, OEMCFGADDR_CAL_EPC_RSSI, host_platform_defaults_hst_rftc_cal_epc_rssi }
//};

/*********************************/
/* Platform Table - Host IF Init */
/*********************************/
const hostif_macreg_default_value_init_table_t  hostif_platform_init_table_list[] =
{
    {
        &(hostif_macreg_default_value_init_table_cal_rffwdpwr[0]),
        NUM_CAL_RFFWDPWR_ENTRIES,
        MAC_FW_DEFAULT_VALUE_SRC_CAL_RFFWDPWR_SHIFT
    },
    {
        &(hostif_macreg_default_value_init_table_cal_rfrevpwr[0]),
        NUM_CAL_RFREVPWR_ENTRIES,
        MAC_FW_DEFAULT_VALUE_SRC_CAL_RFREVPWR_SHIFT
    },

    {
        &(hostif_macreg_default_value_init_table_cal_pa_bias_dac[0]),
        NUM_CAL_PA_BIAS_DAC_ENTRIES,
        MAC_FW_DEFAULT_VALUE_SRC_CAL_PA_BIAS_DAC_SHIFT
    },

//    {
//        &(hostif_macreg_default_value_init_table_cal_epc_rssi[0]),
//        NUM_CAL_RSSI,
//        MAC_FW_DEFAULT_VALUE_SRC_CAL_RSSI_SHIFT
//    },
    { 0, 0, 0 } /* Table terminator */
};

/* EOF - hostplatform.c */
