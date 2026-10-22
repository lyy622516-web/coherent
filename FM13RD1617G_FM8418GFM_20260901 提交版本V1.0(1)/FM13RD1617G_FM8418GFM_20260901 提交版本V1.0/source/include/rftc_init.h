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
#ifndef __RFTC_INIT_H__
#define __RFTC_INIT_H__

#include <mac.h>
#include <rftc_sensors.h>
#include <rftc_comm.h>
#include <rftc_regs.h>
#include <rftc_profiles.h>
#include <rftc_lbt.h>

typedef struct rftc_pllops {
    int (*LockFreqChan)(struct macops* themacops, int kHz);
    int (*UnlockFreqChan)(struct macops* themacops);
    unsigned int NextFreqChan;
} rftc_pllops_t;

typedef struct rftc_lowlevelcwops {
		int (*RampCW)(struct macops* themacops,
								unsigned int minHoldTime,
								unsigned int *pTimeStampAt90Percent,
								unsigned int cwon_flag);
		int (*AdjustCW)(struct macops* themacops,
								unsigned int minAdjustTimeUsecs,
								unsigned int *usecsUsed);		
    int (*EnableExternalPa)(struct macops *themacops);
    int (*DisableExternalPa)(struct macops *themacops);
} rftc_lowlevelcwops_t;

// The following structure is used for storing register settings
// that differ between DRM and non-DRM operation, some flags, and low-level
// functions used by RFTC for DRM management
typedef struct rftc_lowleveldrmops {
//    unsigned short nondrm_MIXER_IFLNA_INTERF_val;
//    unsigned short nondrm_ANA_CTRL2_val;
//    unsigned short nondrm_FILTER_CAP_VAL_val;
//    unsigned short nondrm_FILTER_RTUNE_val;
//    unsigned short drm_FILTER_CAP_VAL_val;
//    unsigned short drm_FILTER_RTUNE_val;
    unsigned short drm_enabled;
} rftc_lowleveldrmops_t;

typedef struct rftc_sir_ops {
    int (*PreRunAlgo)(struct macops* themacops);
    int (*RunFullAlgo)(struct macops* themacops);    // Use this one immediately following CWON - this starts at the origin
    int (*PostRunAlgo)(struct macops* themacops);

    // These are the underlying low-level operations needed by the SIR algo.
    // Avoid calling these directly unless modifying the SIR algorithm or invoking them
    // through test operations. In general, all that is needed to run the SIR algo
    // is to call the functions above.
    struct llops_s {
        int (*Init)(struct macops* themacops);
        int (*RunCoarseFullScan)(struct macops* themacops,unsigned char step_size, unsigned char scan_size);
        int (*Run3by3MatrixScan)(struct macops* themacops);
        int (*Deinit)(struct macops* themacops);
        int (*ManualSIR)(struct macops* themacops, int *result);
    } llops;
} rftc_sir_ops_t;
/* RFTC LBT Data Structure */
typedef struct rftc_lbtops
{
    int (*IsIntfPresent)(struct macops* themacops,
                         lbt_result_t* lbt_result);

    int (*ListenOnChannel)(struct macops* themacops,
                           unsigned int *intfPresent,
                           int *rssi,
                           unsigned int listenTimeMs,
                           unsigned int cordicOverride,
                           unsigned int cordicOverrideValue);

    int (*PreListenOnChannel)(struct macops* themacops);

    int (*PostListenOnChannel)(struct macops* themacops);
    
    int (*InitParams)(struct macops* themacops);

    /* LBT parameters taken from MAC registers */
    lbt_params_t         lbt_params;

    /* Flag to determine if the LBT registers have been loaded from OEM */
    unsigned int         lbt_regs_loaded;

    /* Pointer to structure that holds the LBT Indy register values.
     * This holds the values from OEMCFGADDR_LBT_REGCFG.
     */
    lbt_reg_ent_t        lbt_regs[OEMCFGLEN_LBT_REGCFG];
    unsigned int         lbt_regs_len;

    /* Pointer to structure that holds the CORDIC values for LBT.
     * This holds the values from OEMCFGADDR_LBT_CORDIC.
     */
    lbt_cordic_ent_t     cordic_vals[OEMCFGLEN_LBT_CORDIC];
    unsigned int         cordic_vals_len;
    
    /* Filter Tuning Values */
    unsigned short rx_tune_c_res;
    unsigned short tx_tune_c_res;
    
    /* LBT Statistics */
    unsigned int lbt_intf_present_flag;
    unsigned int lbt_intf_present_starttime;
    unsigned int lbt_stats_intf_duration;
    unsigned int lbt_stats_intf_count;

} rftc_lbtops_t;

/* RX Path gain stepping values */
enum RXPATH_GAINS
{
    RXGAIN_NOADJUST = 0,
    RXGAIN_LEV_1,
    RXGAIN_LEV_2,
    RXGAIN_LEV_3,
    RXGAIN_LEV_4,
    RXGAIN_LEV_5
};

/* max gain steps for each of the RX gain stages */
#define RXGAIN_RFLNA_MAX  RXGAIN_LEV_5
#define RXGAIN_IFLNA_MAX  RXGAIN_LEV_4
#define RXGAIN_AGCMIX_MAX RXGAIN_LEV_4

/*
  rx_path_gain
  Used with rftc.api.SetRxPathGains to adjust RX path gains
  at runtime.
  members of this struct must be set using the RXGAIN_xxx_yyy enum values
*/
typedef struct rx_path_gain {
    unsigned int rflna;
    unsigned int iflna;
    unsigned int agcmix;
    /* future - add a flags value for auto vs manual adjust */
} rx_path_gain_t;

#define RFTC_CWON_FLAG_LOCKPLL          0x0001
#define RFTC_CWON_FLAG_SKIPTEMPCHK      0x0002
#define RFTC_CWON_FLAG_SKIPRFPWRCHK     0x0004
#define RFTC_CWON_FLAG_SKIPANTSENSCHK   0x0008
#define RFTC_CWON_FLAG_SKIPFWDPWRCHK    0x0010
#define RFTC_CWON_FLAG_USE_TEST_RFPOWER 0x0020
#define RFTC_CWON_FLAG_SAVE_POWER_CAL   0x0040
#define RFTC_CWON_FLAG_Depth_MODE       0x0080

#define RFTC_SET_ANTENNA_TEST           0x0001
#define RFTC_SET_ANTENNA_VALIDATE_ONLY  0x0002

#define RFTC_GROSSGAIN_MIN_INDEX        0
#define RFTC_GROSSGAIN_MAX_INDEX        31

typedef struct rftc_api_s {
					
    int (*CarrierWave_On)(struct macops *themacops, unsigned int flags);
    int (*CarrierWave_Off)(struct macops *themacops);

    int carrierWaveIsOn; // Informational - indicates whether CW is on or not
	  int ExternalPaIsOn; // Informational - indicates whether CW is on or not
	  int SelectIsOn;
    int pllOutputFreqKhz; // Informational - indicates the PLL freq last time PLL was locked
    int (*SetAntenna)(struct macops *themacops, unsigned int port, unsigned int flags);
    int (*TuneXcvrFilters)(struct macops *themacops);
    int (*UpdateLinkProfile)(struct macops *themacops);
    int (*GetLinkProfile)(struct macops *themacops,
                          unsigned int nSelector,
                          rftc_link_profile_hdr_t *pLinkProfileHdr,
                          rftc_link_profile_xcvr_regs_t *pLinkProfileRegs);
    int (*ReadLinkProfXcvrReg)(struct macops *themacops);
    int (*WriteLinkProfXcvrReg)(struct macops *themacops);
    int (*ValidateXcvrAddr)(unsigned short addr);
    //int (*CalibrateGrossPower)(struct macops *themacops);
    int (*CalibrateDCOffset)(struct macops *themacops);
    int (*CalibratePABiasCurrent)(struct macops *themacops);
    int EnableDrmFilter;
    int (*SetRxPathGains)(struct macops *themacops,
                          struct rx_path_gain* newgain);

    unsigned int tx_prop_latency_usecs;
    rftc_lowlevelcwops_t llcwops;
    rftc_lowleveldrmops_t lldrmops;
    rftc_sir_ops_t sirops;

    unsigned int lowGainEnableActiveLevel;
    unsigned short customRxLoSelectEnable;
    unsigned short customRxLoSelectValue;
    rftc_lbtops_t  lbtopts;
} rftc_api_t;

/* Flags for use with rftc_ops_t flags field */
#define RFTC_FLAGS_MISSIONMODE_ENABLED  0x0001
#define RFTC_FLAGS_TXGO_ENABLED         0x0002

typedef struct rftc_ops {
	  adc_ops_t adc;
    rftc_pllops_t pll;
	  rftc_sens_ops_t sens;
    rftc_rfcomm_18k6c_ops_t rfcomm;	
#ifdef SUPPORT_29K
    rftc_rfcomm_29k_ops_t rfcomm29k;
#endif
#ifdef SUPPORT_6B	
    rftc_rfcomm_6b_ops_t rfcomm6b;
#endif		
    rftc_api_t api;
    int (*LoadXcvrRegs)(struct macops *themacops,rftc_xcvrregs_t *pRegList);
    unsigned short flags;
    rftc_link_profile_xcvr_regs_t *LinkProfileXcvrRegsTable;
    /* Cached value of the active link profile (ie, the last profile loaded into transceiver) */
    unsigned short activeLinkProfile;  
    unsigned int oem_ants_avail;
    //GrossGainConfig_t grossGainConfig;
} rftc_ops_t;

/* RFID interface init function */
extern int rftc_init(struct macops* themacops);
extern int rftcsens_noop5(struct macops * dummy0);
#endif
