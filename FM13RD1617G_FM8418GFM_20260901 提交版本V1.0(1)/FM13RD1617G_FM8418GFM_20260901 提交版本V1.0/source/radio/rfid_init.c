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
#include <rftc_init.h>
#include "rftc_chanctl.h"
#include "rftc_profiles.h"
#include "rftc_sir.h"

oemcfg_hwopt0_t oem_hwoptions0;

int rftc_sircfg_init(struct macops* themacops)
{
    int retval = 0;
    unsigned int sircfg = 0;

    if((retval = themacops->hostif.loc_wr_reg(HST_RFTC_SIR_CFG, sircfg)) != 0) {
        return retval;
    }

    return retval;
}

int rftc_initpredistortioncoeffs(struct macops* themacops)
{
    unsigned int predist_coeff0 = 0;
    int retval = 0;

    /* predist_coeff0 is equivalent to the DC Offset Coefficient */
    if((retval = themacops->hostif.loc_wr_reg(HST_RFTC_DC_OFFSET_COEFF, predist_coeff0 )) != 0) {
        return retval;
    }

    return retval;
}
int rftc_hw_install_opthndlrs(struct macops* themacops) {
    int retVal=0;

//    oemcfg_hwopt3_t oem_hwoptions3;
    unsigned int oem_hwoptions_format;
//    unsigned int configDrmGpioOutput = 0;

    /* Read the relevant configurable hardware options
     * from the OEMCfg area (flash).
     */
    if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS_FORMAT, &oem_hwoptions_format )) != 0 ) {
        return(retVal);
    }

    if (oem_hwoptions_format == 0) {
        if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS0, &oem_hwoptions0.raw )) != 0 ) {
            return(retVal);
        }
        switch(oem_hwoptions0.format0.drm_filter_option) {
        case 0:
            themacops->rftc.api.EnableDrmFilter = 0;
            break;
        case 1:
//            // Disable All DRM filtering
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Disable All DRM filtering\n\r");
//            }

            themacops->rftc.api.EnableDrmFilter = 0;
            //themacops->rftc.api.DisableDrmFilter = rftc_noop;
            break;
        case 2:
            // Enable External DRM filter switching (R2000)
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Enable External DRM filter switching\n\r");
//            }

            themacops->rftc.api.EnableDrmFilter = 1;
            //themacops->rftc.api.DisableDrmFilter = rftc_disabledrmfilter;
//            configDrmGpioOutput = 1;
            break;
        case 3:
            // Enable Internal and External DRM filter switching (R2000)
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Enable Internal and External DRM filter switching\n\r");
//            }
            themacops->rftc.api.EnableDrmFilter = 1;
//            themacops->rftc.api.DisableDrmFilter = rftc_disableinternalexternaldrmfilter;
//            configDrmGpioOutput = 1;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADDRMFILTOPT;
            return(-1);
        }

//        // Set handlers based on External DRM GPO Level
//        if ( configDrmGpioOutput )
//        {
//          themacops->rftc.api.ConfigDrmFilterGpio = rftc_configdrmfiltergpio;
//          if ( oem_hwoptions0.format0.ext_drm_gpo_level == 0 )
//          {
//            themacops->rftc.api.DrmFilterGpioActivate = rftc_setdrmfiltergpiolow;
//            themacops->rftc.api.DrmFilterGpioDeactivate = rftc_setdrmfiltergpiohigh;
//          }
//          else
//          {
//            themacops->rftc.api.DrmFilterGpioActivate = rftc_setdrmfiltergpiohigh;
//            themacops->rftc.api.DrmFilterGpioDeactivate = rftc_setdrmfiltergpiolow;
//          }
//        }
//        else
//        {
//          themacops->rftc.api.ConfigDrmFilterGpio = rftc_noop;
//          themacops->rftc.api.DrmFilterGpioActivate = rftc_noop;
//          themacops->rftc.api.DrmFilterGpioDeactivate = rftc_noop;
//        }

				oem_hwoptions0.format0.fwd_rfpwr_det_option = 2; //zzh
       // switch(oem_hwoptions0.format0.fwd_rfpwr_det_option) {
				switch(2) {
        case 0:
            /* Use default handler */

            break;
        case 1:
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Disabling closed-loop control of forward RF power ramp based on OEMCfg setting\n\r");
//            }
//            themacops->rftc.api.llcwops.RampCW = rftc_slam_rf_power_to_max;
//            themacops->rftc.api.llcwops.EnableExternalPa = rftc_noop;
//            themacops->rftc.api.llcwops.DisableExternalPa = rftc_noop;
//            themacops->rftc.api.llcwops.AdjustCW = rftc_noop1uint1puint;
            break;
        case 2:
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Using configurable open-loop forward RF power ramp based on OEMCfg setting\n\r");
//            }
            themacops->rftc.api.llcwops.RampCW = rftc_slam_rf_power_to_given_settings;
//            themacops->rftc.api.llcwops.EnableExternalPa = rftc_conditionallyenableexternalpa;
//            themacops->rftc.api.llcwops.AdjustCW = rftc_noop1uint1puint;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADFWDPWROPT;
            return(-1);
        }

//        if (oem_hwoptions0.format0.xmit_gain_prog_option & OEMCFG_XMIT_GAIN_PROG_MIDMATCH_ENABLE) {
//            themacops->rftc.api.llcwops.SetPaMidMatch = rftc_setpamidmatch;
//        } else {
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Disabling setting of ANA_CTRL7.pa_mid_match based on OEMCfg setting\n\r");
//            }
//            themacops->rftc.api.llcwops.SetPaMidMatch = rftc_noop1ushort;
//        }

//        if (oem_hwoptions0.format0.xmit_gain_prog_option & OEMCFG_XMIT_GAIN_PROG_INMATCH_ENABLE) {
//            themacops->rftc.api.llcwops.SetPaInMatch = rftc_setpainmatch;
//        } else {
//            if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(themacops->bootopts))
//            {
//              themacops->dbg.pr_ser("Disabling setting of ANA_CTRL6.pa_in_match based on OEMCfg setting\n\r");
//            }
//            themacops->rftc.api.llcwops.SetPaInMatch = rftc_noop1uint;
//        }
//
//        if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS3, &oem_hwoptions3.raw )) != 0 ) {
//            return(retVal);
//        }
//
//        themacops->rftc.api.lowGainEnableActiveLevel = oem_hwoptions3.format0.low_gain_en_gpo_level;
//        themacops->rftc.api.customRxLoSelectEnable = oem_hwoptions3.format0.custom_rx_lo_sel_enable;
//        themacops->rftc.api.customRxLoSelectValue = oem_hwoptions3.format0.custom_rx_lo_sel_value;

    } else {
        macerrno = RFTC_ERR_UNREC_HWOPTFORMAT;
        return(-1);
    }
    return(0);
}
/*
    rftc_init

    Description:
    Performs host interface initializtion - this
    includes setting up default states for host interface
    registers.

    On successful return the host interface is ready to
    be used by the MAC firmware. Note, this function has
    no affect on mac firmware execution state, that is
    handled in other code!

    Returns on success:
    0

    Returns on failure:
    -1
*/
int rftc_init(struct macops* themacops)
{
    int retval = 0;

    if ((retval = macadc_init(themacops)) != 0) {
        return(retval);
    }

    if ((retval = rftcsens_init(themacops)) != 0) {
        return(retval);
    }

    if ((retval = rftc_comm_init(themacops)) != 0) {
        return(retval);
    }

    if ((retval = rftc_sircfg_init(themacops)) != 0) {
        return(retval);
    }

    /* Clear the flags */
    themacops->rftc.flags = 0;

    /* Expose the PLL functions */
    themacops->rftc.pll.LockFreqChan   = rftc_lockfreqchan;
    themacops->rftc.pll.UnlockFreqChan = rftc_unlock_frequency;
    themacops->rftc.pll.NextFreqChan   = 0; /* chan 0 is the first one to use. */

    /* Expose general api functions */
    themacops->rftc.api.CarrierWave_On = rftc_cw_on;
    themacops->rftc.api.CarrierWave_Off = rftc_cw_off;
    themacops->rftc.api.carrierWaveIsOn = 0;
    themacops->rftc.api.pllOutputFreqKhz = 0;
    themacops->rftc.api.SetAntenna = rftc_set_antenna;
    if(themacops->csm.auto_low_power_config & 1)
    {
        themacops->rftc.api.llcwops.EnableExternalPa = rftc_enableexternalpa;
        themacops->rftc.api.llcwops.DisableExternalPa = rftc_disableexternalpa;
        themacops->hostif.loc_wr_reg(HST_PWRMGMT_STATUS, HST_PWRMGMT_MODE_NORMAL);
    }
    else
    {
        themacops->rftc.api.llcwops.EnableExternalPa = rftc_enableexternalpa;
        themacops->rftc.api.llcwops.DisableExternalPa = rftc_disableexternalpa;
        //rftc_enableexternalpa(themacops);
        themacops->hostif.loc_wr_reg(HST_PWRMGMT_STATUS, HST_PWRMGMT_MODE_LOWPOWER_STANDBY);
    }


    themacops->rftc.api.lldrmops.drm_enabled = 0; // start the flag off indicating that DRM is disabled

    //themacops->rftc.api.llcwops.RampCW = rftc_ramp_rf_power; //====LG=====
    //themacops->rftc.api.llcwops.AdjustCW = rftc_adjust_rf_power;

    /* Expose sir api functions */
    themacops->rftc.api.sirops.llops.Init = rftc_sir_init;
    themacops->rftc.api.sirops.llops.RunCoarseFullScan = rftc_sir_runcoarsefullscan;
    themacops->rftc.api.sirops.llops.Run3by3MatrixScan = rftc_sir_run3by3matrixscan;
    //themacops->rftc.api.sirops.llops.ManualSIR = rftc_sir_manual_fullscan;
    themacops->rftc.api.sirops.PreRunAlgo = rftc_sir_pre_algo;
    themacops->rftc.api.sirops.RunFullAlgo = rftc_sir_runfullalgo;
    themacops->rftc.api.sirops.PostRunAlgo = rftc_sir_post_algo;

    //themacops->rftc.api.SetCustomRxLOSource = rftc_set_custom_rx_lo_source;
    themacops->rftc.api.lbtopts.IsIntfPresent = rftc_lbt_is_intf_present;
    themacops->rftc.api.lbtopts.ListenOnChannel = rftc_lbt_listen_on_channel;
    themacops->rftc.api.lbtopts.InitParams = rftc_lbt_init_params;
    themacops->rftc.api.lbtopts.rx_tune_c_res = 0;
    themacops->rftc.api.lbtopts.tx_tune_c_res = 0;

    /* Now install non-default handlers if needed. */
    if ((retval = rftc_hw_install_opthndlrs(themacops)) != 0) {
        return(retval);
    }

    if ((retval = rftc_profile_init(themacops)) != 0) {
        return retval;
    }

    /* Enable Antenna GPIO lines used by protocol scheduler */
    /**************ANT GPIO CFG**************/
    if((hw_ver_flag&0xFF0000) != 0x100000)//·Ç16Í¨µÀ
    {
       // themacops->cpu.cfg_gpio(CPUPORT_ANT_V1, CPUIO_ANT_V1, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
       // themacops->cpu.cfg_gpio(CPUPORT_ANT_V2, CPUIO_ANT_V2, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        //themacops->cpu.cfg_gpio(CPUPORT_ANT_V3, CPUIO_ANT_V3, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);  //====LG===
    }
    else
    {
        themacops->cpu.cfg_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.cfg_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);

        themacops->cpu.cfg_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.cfg_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.cfg_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);

        themacops->cpu.cfg_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.cfg_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.cfg_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);

        //LL_GPIO_SetOutputPin(CPUPORT_P33_EN,CPUIO_P33_EN);

        themacops->cpu.cfg_gpio(CPUPORT_ANT_A_EN, CPUIO_ANT_A_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.wr_gpio(CPUPORT_ANT_A_EN, CPUIO_ANT_A_EN,0);

        themacops->cpu.cfg_gpio(CPUPORT_ANT_B_EN, CPUIO_ANT_B_EN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
        themacops->cpu.wr_gpio(CPUPORT_ANT_B_EN, CPUIO_ANT_B_EN,0);
    }

    /* Set Initial Antenna values to Test Antenna */
    if ((retval = themacops->rftc.api.SetAntenna(themacops, 0, RFTC_SET_ANTENNA_TEST)) != 0) {
        /* Return the error without perturbing with macerrno */
        return retval;
    }

    return retval;
}

