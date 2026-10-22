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

/* protocol scheduler state machine functions (local to this module) */
static int generic_pretx_task(void);

/* pointer to some important common data structures */
static struct protsched_state_data* generic_schedstate;
static struct macops* generic_macops;
static struct protsched_sm_ops* generic_smops;

/* common state change function */
extern void protsched_setNewState(unsigned int newstate);

/* defines used for constructing the LBT status packet */
#define CSM_PROTSCHED_LBT_STATUS_FLAG_ANA_CTL_FORMAT_FM13RD 0x00
#define CSM_PROTSCHED_LBT_STATUS_FLAG_GAIN_SETTING_HIGH    0x00
#define CSM_PROTSCHED_LBT_STATUS_FLAG_GAIN_SETTING_LOW     0x02

/*
  generic_sm_init
  State machine init file - this is called at boot
  so don't do anything fancy - just setup state data.
*/
int generic_sm_init(struct protsched_state_data* schedstate, struct macops* themacops)
{
    int retval = 0;

    /* setup some pointers to important structs */
    generic_macops = themacops;
    generic_schedstate = schedstate;
    generic_smops = &generic_schedstate->smops;

    /* set initial value for timer - every bit of firmware overhead
       needs to counts towards the off time requirement */
    generic_macops->cpu.get_lltimer(&generic_schedstate->freq_off_timer);

    /* we don't have an errors to report here - yet */
    return retval;
}

/*
  generic_idle_state

  Protocol Scheduler PROTSCHED_STATE_IDLE state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
*/
int generic_idle_state(void)
{
    int retval = 0, tmpret = 0;
    unsigned int tmpregval = 0;

#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* pull in the current command */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_CMD,
             &generic_schedstate->curr_cmd);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_CMD register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* pull in antenna cycles reg*/
    tmpret = generic_macops->hostif.loc_rd_reg(HST_ANT_CYCLES,
             &generic_schedstate->max_antcycs);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_ANT_CYCLES register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* mask off appropriate bits */
    generic_schedstate->max_antcycs &= 0xFFFF;

    /* zero out the current cycle counter */
    generic_schedstate->curr_antcycs = 0;

    /* set initial antenna state flag */
    generic_schedstate->ant_flag = PROTSCHED_ANTFLAG_START;

    /* reset the current antenna descriptor indexs! */
    generic_schedstate->curr_ant_idx = FIRST_ANT_DESC;
    generic_schedstate->last_ant_idx = FIRST_ANT_DESC;

    /* set initial freq flag */
    generic_schedstate->freq_flag |= PROTSCHED_FREQFLAG_START;

    /* clear event flags when coming through idle */
    generic_schedstate->eventflags = PROTSCHED_EVTFLAG_NONE;


    /* pull in protocol parameters */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_INV_CFG,
             &generic_schedstate->prot_inv_cfg);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_INV_CFG register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    tmpret = generic_macops->hostif.loc_rd_reg(HST_QUERY_CFG,
             &generic_schedstate->prot_query_cfg);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_QUERY_CFG register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* now write the HST_INV_SEL register to set selector for current algo */
    tmpret = generic_macops->hostif.loc_wr_reg(HST_INV_SEL,
             HST_INV_CFG_GET_ALGO(generic_schedstate->prot_inv_cfg));
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to wr HST_INV_SEL register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    tmpret = generic_macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2,
             &generic_schedstate->prot_parm2);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_INV_ALG_PARM_2 register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_ADJCW,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_ADJCW register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    generic_schedstate->adjcw_time = HST_PROTSCH_ADJCW_GET_ADJ_TIME(tmpregval);

    /* set the initial host service timer here*/
    generic_macops->cpu.get_lltimer(&generic_schedstate->host_lnk_timer);

    /* pull in HST_RFTC_FRQCH_CMDSTART to see if the user as requested
       that this command start on a specific channel */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_RFTC_FRQCH_CMDSTART,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_RFTC_FRQCH_CMDSTART register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    if(HST_RFTC_FRQCH_CMDSTART_EN(tmpregval))
    {
        /* Ok - Command Start channel is enabled, sanity check the index.
         * This just verifies if the channel index is within the range of the number of banked channel registers,
         * and does not verify if the actual channel is enabled.
         */
        if(HST_RFTC_FRQCH_CMDSTART_CHAN(tmpregval) > LAST_CHAN) {
            /* start channel is out of range */
            retval = -1;
            macerrno = CSM_ERR_INVAL_START_CHAN;
            goto done_exit;
        }
        else
        {
            /* start channel is in range - use it */
            generic_schedstate->curr_freq_idx = HST_RFTC_FRQCH_CMDSTART_CHAN(tmpregval);
        }
    }

    /* pull in our programmable frequency ON and OFF time millisecond values */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_TXTIME_ON,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_TXTIME_ON register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    generic_schedstate->freq_on_time = HST_PROTSCH_TXTIME_GETTIME(tmpregval);

    /* Account for TX on time Overhead */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_TXTIME_ON_OVHD,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_TXTIME_ON_OVHD register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* subtract overhead if on time is larger than overhead */
    if(generic_schedstate->freq_on_time > HST_PROTSCH_TXTIME_OVHD_GETTIME(tmpregval)) {
        generic_schedstate->freq_on_time -= HST_PROTSCH_TXTIME_OVHD_GETTIME(tmpregval);
    }

    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_TXTIME_OFF,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_TXTIME_OFF register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    generic_schedstate->freq_off_time = HST_PROTSCH_TXTIME_GETTIME(tmpregval);

    /* Account for TX off time Overhead */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_TXTIME_OFF_OVHD,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_TXTIME_OFF_OVHD register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* subtract overhead if off time is larger than overhead */
    if(generic_schedstate->freq_off_time > HST_PROTSCH_TXTIME_OVHD_GETTIME(tmpregval)) {
        generic_schedstate->freq_off_time -= HST_PROTSCH_TXTIME_OVHD_GETTIME(tmpregval);
    }

    /* pull in HST_PROTSCH_LBTCFG and update mode flags appropriately */
    generic_schedstate->modeflags = PROTSCHED_MODEFLAG_NONE;
    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_LBTCFG,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_LBTCFG register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    if(HST_PROTSCH_LBTCFG_IS_LBT(tmpregval))
    {
        generic_schedstate->modeflags |= PROTSCHED_MODEFLAG_LBT;
    }
    if(HST_PROTSCH_LBTCFG_IS_SCANMODE(tmpregval))
    {
        generic_schedstate->modeflags |= PROTSCHED_MODEFLAG_SCAN;
    }
    if(HST_PROTSCH_LBTCFG_GET_LBT_GAIN(tmpregval) == 0)
    {
        generic_schedstate->modeflags |= PROTSCHED_MODEFLAG_LBT_HIGHGAIN;
    }

    generic_schedstate->lbt_chans = HST_PROTSCH_LBTCFG_GET_LBT_CHANS(tmpregval);

    /* if LBT is enabled, sanity check cordic settings - make sure at least one is non-zero */
    if(generic_schedstate->modeflags & PROTSCHED_MODEFLAG_LBT)
    {
    }

    /* If LBT is enabled, account for the LBT listen time in the TX OFF time */
    if (generic_schedstate->modeflags & PROTSCHED_MODEFLAG_LBT)
    {
        unsigned int listenTimeMs = 0;

        tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_FTIME, &tmpregval);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_FTIME register???\r\n",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }

        /* Convert LBT listen time from us to ms */
        listenTimeMs = tmpregval / 1000;

        /* subtract LBT listen time if off time is larger */
        if(generic_schedstate->freq_off_time > listenTimeMs)
        {
            generic_schedstate->freq_off_time -= listenTimeMs;
        }
    }

    /* Get the RSSI threshold */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_PROTSCH_LBTRSSI,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_PROTSCH_LBTRSSI register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    generic_schedstate->lbt_threash = HST_PROTSCH_LBTRSSI_GET_LBTTHR(tmpregval);

    /* Initialize LBT parameters for the RFTC layer */
    generic_macops->rftc.api.lbtopts.InitParams(generic_macops);

    /* Read in HST_TEST_INVENTORY_CFG */
    tmpret = generic_macops->hostif.loc_rd_reg(HST_TEST_INVENTORY_CFG,
             &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        generic_macops->dbg.pr_ser("%s BAD - failed to read HST_TEST_INVENTORY_CFG register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* Configure for continuous TX if enabled */
    if(HST_TEST_INVENTORY_CFG_IS_CONTINUOUSTX(tmpregval))
    {
        generic_schedstate->freq_flag |= PROTSCHED_FREQFLAG_CONTINUOUSTX;
    }
    else
    {
        generic_schedstate->freq_flag &= ~(PROTSCHED_FREQFLAG_CONTINUOUSTX);
    }

    /* transition to PROTSCHED_STATE_CFGFREQ */
    protsched_setNewState(PROTSCHED_STATE_CFGFREQ);

    TracePreProtocolMemoryDump(generic_macops);



done_exit:
#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_exit_state

  Protocol Scheduler PROTSCHED_STATE_EXIT state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
  also returns -1 if macerrno already non-SUCCESS
*/
int generic_exit_state(void)
{
    int retval = 0, tmpret = 0;
#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS    
    /* we always make sure CW is off here*/
    if(led_on_flag)
    {
    }
    else
    {
        tmpret = generic_macops->rftc.api.CarrierWave_Off(generic_macops);
    }

    if(tmpret != 0) {
        /* don't override macerrno */
        retval = -1;
    }
    /* remove the pre_cmdresp_tx_task callback */
    generic_macops->hostif.pre_cmdresp_tx_task = 0x00000000;

    /* now update the freq off timer - this is done immediately after
    we turn off CW - so that every bit of firmware overhead counts towards
    the off time requirement */
    generic_macops->cpu.get_lltimer(&generic_schedstate->freq_off_timer);

    /* note: since exit state is concerned with cleanup we have to be careful not to send packets if an abort
     is pending as this could hang communications until the next abort */
    if(generic_macops->hostif.llif.isABORT())
    {
#ifdef PROTSCHED_EXIT_STATE_ABORTS
        generic_macops->dbg.pr_ser("GENERIC SM: not sending carrier info pkt due to pending abort\r\n");
#endif //PROTSCHED_EXIT_STATE_ABORTS
    }
    else
    {
        if(generic_schedstate->cw_flag & PROTSCHED_CWFLAG_CWON)
        {
            /* clear the flag now that carrier is off */
            generic_schedstate->cw_flag &= ~PROTSCHED_CWFLAG_CWON;
            /* send a carrier info packet */
            if(generic_smops->carrier_info(generic_schedstate->ppktbuff, CWFLAGS_CWOFF, generic_schedstate->curr_freq_idx) != 0)
            {
                retval = -1;
            }
        }
    }

    /* Always increment the the freq idx in exit state - so that next run will ALWAYS start with a new freq*/
    generic_schedstate->curr_freq_idx++;
    if(generic_schedstate->curr_freq_idx > LAST_CHAN)
    {
        generic_schedstate->curr_freq_idx = FIRST_CHAN;
    }
    generic_schedstate->curr_freq_idx = 0;//每次都从chanel 0开始
    //盘点状态退出，清除
    dwtFlagvh = 0;
    dwtZeroCrossing = 0;
#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* transition to PROTSCHED_STATE_IDLE */
    protsched_setNewState(PROTSCHED_STATE_IDLE);

    return retval;
}

/*
  generic_lbt_state

  Protocol Scheduler PROTSCHED_STATE_LBT state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
*/
int generic_lbt_state(void)
{
    int retval = 0, tmpret = 0;
    lbt_result_t  lbt_result;

    /* Check if there is an interferer on the current channel */
    tmpret = generic_macops->rftc.api.lbtopts.IsIntfPresent(generic_macops,
             &lbt_result);
    if(0 != tmpret)
    {
        retval = -1;
        goto done_exit;
    }

    /* Send an LBT status packet to the host */
//    if(PACKET_ENABLED(generic_macops, CSM_DIAG_PACKETS_ENABLED))
    {
        struct hostpkt_csm_protsched_lbt_status  pkt_protsched_status;
        struct hostif_txflags txflags;
        unsigned int txlen = 0;
        unsigned int endTime;

        /* Set up the common packet header */
        pkt_protsched_status.cmn.pkt_ver   = RFID_PACKET_VER_CSM_PROTSCHED_LBT_STATUS;
        pkt_protsched_status.cmn.flags     = 0;
        pkt_protsched_status.cmn.pkt_type  = RFID_PACKET_TYPE_CSM_PROTSCHED_LBT_STATUS;
        pkt_protsched_status.cmn.pkt_len   = RFID_PACKET_LEN_CSM_PROTSCHED_LBT_STATUS;

        /* Indicate the overall gain setting in the flags */
        if ( generic_schedstate->modeflags & PROTSCHED_MODEFLAG_LBT_HIGHGAIN )
        {
            pkt_protsched_status.cmn.flags |= CSM_PROTSCHED_LBT_STATUS_FLAG_GAIN_SETTING_HIGH;
        }
        else
        {
            pkt_protsched_status.cmn.flags |= CSM_PROTSCHED_LBT_STATUS_FLAG_GAIN_SETTING_LOW;
        }

        /* Set up LBT status */
        pkt_protsched_status.intf_present     = lbt_result.intf_present;
        pkt_protsched_status.rssi             = lbt_result.rssi;
        pkt_protsched_status.ana_ctrl         = lbt_result.lbt_gains.raw;
        pkt_protsched_status.lbt_chans_offset = lbt_result.lbt_chans_offset;
        pkt_protsched_status.curr_freq_idx    = generic_schedstate->curr_freq_idx;
        pkt_protsched_status.curr_ant_idx     = generic_schedstate->curr_ant_idx;
        pkt_protsched_status.rfu0             = 0;
        pkt_protsched_status.rfu1             = 0;

        generic_macops->cpu.get_msctr(&endTime);
        pkt_protsched_status.ms_ctr          = endTime;

        /* tx the packet to the host */
        txlen = RFID_PACKET_FULL_BYTE_LEN(pkt_protsched_status.cmn.pkt_len);
        tmpret = generic_macops->hostif.tx((unsigned char*)&pkt_protsched_status, &txlen, &txflags);
        if( tmpret != HOSTIF_IO_OK )
        {
            retval = -1;
            goto done_exit;
        }
    }

    /* check to see if we need to switch antennas */
    if(generic_smops->is_ant_switch())
    {
        /* transition to config. antenna state*/
        protsched_setNewState(PROTSCHED_STATE_CFGANT);
        goto done_exit;
    }

    /* Determine the next state transition */
    if(lbt_result.intf_present)
    {
        /* LBT Statistics - Increment Interferer Count */
        if ( generic_macops->rftc.api.lbtopts.lbt_intf_present_flag == 0 )
        {
            generic_macops->cpu.get_msctr(&generic_macops->rftc.api.lbtopts.lbt_intf_present_starttime);
            generic_macops->rftc.api.lbtopts.lbt_stats_intf_count++;
        }
        generic_macops->rftc.api.lbtopts.lbt_intf_present_flag = 1;

        if(generic_schedstate->modeflags & PROTSCHED_MODEFLAG_SCAN)
        {
            /* There was an interferer - since Scan mode is enabled,
             * select the next channel on which to perform LBT.
             */
            protsched_setNewState(PROTSCHED_STATE_CFGFREQ);
        }
        else
        {
            /* Keep performing LBT until the channel becomes clear */
            protsched_setNewState(PROTSCHED_STATE_LBT);
        }
    }
    else
    {
        /* LBT Statistics - Update Interferer Duration */
        if ( generic_macops->rftc.api.lbtopts.lbt_intf_present_flag == 1 )
        {
            unsigned int endtime;
            generic_macops->cpu.get_msctr(&endtime);
            generic_macops->rftc.api.lbtopts.lbt_stats_intf_duration += endtime - generic_macops->rftc.api.lbtopts.lbt_intf_present_starttime;
        }

        generic_macops->rftc.api.lbtopts.lbt_intf_present_flag = 0;
        /* There was no interferer - proceed to process the command */
        protsched_setNewState(PROTSCHED_STATE_CMD);
    }

done_exit:
    return (retval);
}

/*
  generic_cfgfreq_state

  Protocol Scheduler PROTSCHED_STATE_CFGFREQ state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
*/
int generic_cfgfreq_state(void)
{
    int retval = 0;

#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    if(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_START)
    {
        /* this block provides an opportunity to do any priming needed
        for freq config prior to first radio use - for this run
        - basically it will catch any config changes since last run etc*/

        /* update the last freq chan index before potentially
        switching to a new one one */
        generic_schedstate->last_freq_idx = generic_schedstate->curr_freq_idx;

        /* find the next available "enabled" freq channel*/
        if(generic_smops->find_en_freq(FIRST_CHAN,
                                       LAST_CHAN,
                                       generic_schedstate->curr_freq_idx,
                                       &generic_schedstate->curr_freq_idx) != 0)
        {
            /* don't override macerrno */
            retval = -1;
            goto done_exit;
        }

        /* now tell the RFTC module what the current channel is */
        generic_macops->rftc.pll.NextFreqChan = generic_schedstate->curr_freq_idx;

        /* clear start flag */
        generic_schedstate->freq_flag &= ~(PROTSCHED_FREQFLAG_START);

        /* at start up we transition to CFGANT state first to get antenna logic primed*/
        protsched_setNewState(PROTSCHED_STATE_CFGANT);
        goto done_exit;
    } //if PROTSCHED_FREQFLAG_START

    /* --- turn CW off --- */

    retval = generic_macops->rftc.api.CarrierWave_Off(generic_macops);
    if(retval != 0)
    {
#ifdef PROTSCHED_VERBERRS
        generic_macops->dbg.pr_ser("%s - failed to turn CW off\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
    }
#ifdef PROTSCHED_CWOFFDEBUG
    generic_macops->dbg.pr_ser("%s - turned off CW\r\n", __FUNCTION__);
    generic_macops->cpu.delay_ms(1000);
#endif //PROTSCHED_CWOFFDEBUG

    /* remove the pre_cmdresp_tx_task callback */
    generic_macops->hostif.pre_cmdresp_tx_task = 0x00000000;

    if(generic_schedstate->cw_flag & PROTSCHED_CWFLAG_CWON)
    {
        /* update the freq off timer - this is done immediately after
           we turn off CW - so that every bit of firmware overhead counts towards
           the off time requirement */
        generic_macops->cpu.get_lltimer(&generic_schedstate->freq_off_timer);

        /* clear flag */
        generic_schedstate->cw_flag &= ~PROTSCHED_CWFLAG_CWON;

        /* send a carrier info packet */
        if(generic_smops->carrier_info(generic_schedstate->ppktbuff, CWFLAGS_CWOFF, generic_schedstate->curr_freq_idx) != 0)
        {
            retval = -1;
            goto done_exit;
        }
    }

    /* --- Select the new channel --- */

    /* update the last freq chan index before potentially switching to a new one one */
    generic_schedstate->last_freq_idx = generic_schedstate->curr_freq_idx;

    /* increment the curr_freq_idx*/
    generic_schedstate->curr_freq_idx++;
    if(generic_schedstate->curr_freq_idx > LAST_CHAN)
    {
        generic_schedstate->curr_freq_idx = FIRST_CHAN;
    }

    /* Bug 10439  - Add RFID_PACKET_FREQUENCY_HOP_DIAGS packet */
    /* find first enabled freq channel - NOTE THAT CW IS STILL ON*/
    if(generic_smops->find_en_freq(FIRST_CHAN,
                                   LAST_CHAN,
                                   generic_schedstate->curr_freq_idx,
                                   &generic_schedstate->curr_freq_idx) != 0)
    {
        /* don't override macerrno */
        retval = -1;
        goto done_exit;
    }

    /* now tell the RFTC module what the current channel is */
    generic_macops->rftc.pll.NextFreqChan = generic_schedstate->curr_freq_idx;

#ifdef PROTSCHED_FRQCHAN
    generic_macops->dbg.pr_ser("GENERIC SM: chan 0x%x\r\n",generic_schedstate->curr_freq_idx);
    if(generic_schedstate->last_freq_idx != generic_schedstate->curr_freq_idx)
    {
        generic_macops->dbg.pr_ser("GENERIC SM: new chan 0x%x\r\n",
                                   generic_schedstate->curr_freq_idx);
    }
#endif //PROTSCHED_FRQCHAN

    if(generic_schedstate->modeflags & PROTSCHED_MODEFLAG_LBT)
    {
        /* Perform LBT */
        protsched_setNewState(PROTSCHED_STATE_LBT);
    }
    else
    {
        /* transition to CMD state when frequency config complete */
        protsched_setNewState(PROTSCHED_STATE_CMD);
    }

    /* Obey the TX off time here - after configuring the frequency.
     * All the overhead, and LBT listen time (if enabled) will be accounted for
     * during this off time.
     */
    if(generic_smops->wait_freqoff_exp() != 0) {
        retval = -1;
        goto done_exit;
    }

done_exit:
    /* we can always turn on the update timer flag here */
    generic_schedstate->freq_flag |= PROTSCHED_FREQFLAG_UPDTIMER;

#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    return retval;
}

/*
  generic_cfgant_state

  Protocol Scheduler PROTSCHED_STATE_CFGANT state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
*/
int generic_cfgant_state(void)
{
    int retval = 0;
#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS


    if(generic_schedstate->modeflags & PROTSCHED_MODEFLAG_LBT)
    {
        retval = generic_smops->cfg_ant(generic_smops, PROTSCHED_STATE_LBT, PROTSCHED_STATE_EXIT);
    }
    else
    {
        retval = generic_smops->cfg_ant(generic_smops, PROTSCHED_STATE_CMD, PROTSCHED_STATE_EXIT);
    }

#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_cmd_state

  Protocol Scheduler PROTSCHED_STATE_CMD state handler logic

  Returns on Success
  0

  Returns on Error
  -1 and macerrno updated
*/
int generic_cmd_state(int init_flag)
{
    int retval = 0, tmpret = 0, protrunms = 0, proterr = 0;
    unsigned int cwramptime = 0;
    unsigned int pllDivMult, pllDacCtl;
    unsigned int selectTime;
#ifdef PROTSCHED_FUNCS
    generic_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //#ifdef PROTSCHED_FUNCS
    static uint32_t generic_cmd_state_step = 0;
    static int inventory_init_flag = 0;

    if (init_flag == 1) {
        generic_cmd_state_step = 0;
        inventory_init_flag = 1;
    }

    switch (generic_cmd_state_step) {
    case 0:
        /* If it is currently OFF - we can turn on now..*/
        if(!(generic_schedstate->cw_flag & PROTSCHED_CWFLAG_CWON))
        {
            /* POSSIBLE - we are supposed to wait at least 1ms before powering on
               however, we don't have code to do that because we've measure at least 1ms
               overhead in system - for now. - this may be required in the future
               after more opt*/
            tmpret = generic_macops->rftc.api.CarrierWave_On(generic_macops, RFTC_CWON_FLAG_LOCKPLL);
            if(tmpret != 0)
            {
                /* Bug 10437 - Addition of Packet RFID_PACKET_NONCRITICAL_FAULT */
                /* FYI - if we check this code and determine that the error isn't critical
                we could simply transition to CFGANT state and try the next antenna */
                retval = -1;
#ifdef PROTSCHED_VERBERRS
                generic_macops->dbg.pr_ser("%s - failed to turn CW on, exiting\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
                /* drop out - don't override macerrno*/
                goto done_exit;
            }
            /* need to delay for appropriate amount of time before allowing protocol to
               run - this is minimum 1500us as indicated in ISO 18000-6C section 6.3.1.2.6 page 15*/
            cwramptime = generic_macops->cpu.diff_us(cwramptime);
            if(cwramptime <= 1500)
            {
                generic_macops->cpu.delay_us(cwramptime);
            }
            else
            {
                /* safety */
                generic_macops->cpu.delay_us(1500);
            }

            /* CW is on - update flag */
            generic_schedstate->cw_flag |= PROTSCHED_CWFLAG_CWON;

#ifdef PROTSCHED_EN_PSINST_CWON
            generic_macops->dbg.pr_ser("GENERIC SM: cwon ms = %d\r\n",
                                       generic_macops->cpu.diff_ms(protsched_inst[PSINST_CWON]));
#endif //PROTSCHED_EN_PSINST_CWON       
            /* update the frequency hop timer right AFTER turning on CW
             and if the update timer flag is set (set in CFGFREQ state by the way)*/
            if(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_UPDTIMER)
            {
                generic_schedstate->freq_flag &= ~PROTSCHED_FREQFLAG_UPDTIMER;
                generic_macops->cpu.get_lltimer(&generic_schedstate->freq_timer);
                generic_schedstate->freq_rem = generic_schedstate->freq_on_time;

                /* ensure the the pre_cmdresp_tx_task callback is configured */
                generic_macops->hostif.pre_cmdresp_tx_task = generic_pretx_task;
            }
        /* send a carrier info packet - note that timeouts are in effect! */
        if(generic_smops->carrier_info(generic_schedstate->ppktbuff, CWFLAGS_CWON, generic_schedstate->curr_freq_idx) != 0)
        {
            retval = -1;
            goto done_exit;
        }

            generic_macops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDIVMULT, &pllDivMult);
            generic_macops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDACCTL,  &pllDacCtl);

            // Update Channel Index for Inventory Packet Reporting
            if (0 != pllDivMult && 0 != pllDacCtl)
            {
                generic_macops->rftc.rfcomm.inv_channel_index = 0x3F;
#ifdef SUPPORT_29K
                generic_macops->rftc.rfcomm29k.inv_channel_index = 0x3F;
#endif
#ifdef SUPPORT_6B
                generic_macops->rftc.rfcomm6b.inv_channel_index = 0x3F;
#endif
            }
            else
            {
                generic_macops->rftc.rfcomm.inv_channel_index = generic_schedstate->curr_freq_idx;
#ifdef SUPPORT_29K
                generic_macops->rftc.rfcomm29k.inv_channel_index = generic_schedstate->curr_freq_idx;
#endif
#ifdef SUPPORT_6B
                generic_macops->rftc.rfcomm6b.inv_channel_index = generic_schedstate->curr_freq_idx;
#endif
            }

            /* if enabled, reset the carrier adjust timer */
            if(generic_schedstate->adjcw_time > 0)
            {
                generic_macops->cpu.get_lltimer(&generic_schedstate->adjcw_timer);
            }
        }
        generic_cmd_state_step = 1;
        break;

    case 1:
#ifdef PROTSCHED_ANT_CYCS
        generic_macops->dbg.pr_ser("GENERIC SM: ant cyc 0x%X\r\n", generic_schedstate->curr_antcycs);
#endif //PROTSCHED_ANT_CYCS

        /* command specific scheduling logic here */
        if(generic_schedstate->curr_cmd == CMD_18K6CINV)
        {
            /* inventory command must obey:
             - freq hop timer
             - antenna dwell timer
             - inv cycle counter */
            /* prime the value so that we don't needlessly call protocol and waste time*/
            //while(1)
            {
                if(generic_macops->hostif.llif.isCANCEL()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* we only really need to service the host for inventories - because
                   everything else will only run for a finite amount of time
                   EVENTUALLY - we should just another state for servicing the host interface */
                if(generic_smops->is_svc_host()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* ensure that the pre_cmdresp_tx_task callback is configured */
                generic_macops->hostif.pre_cmdresp_tx_task = generic_pretx_task;

                /* Only switch frequency/antenna if continuous TX is not enabled */
                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* check to see if we need to switch frequencies */
                    if(generic_smops->is_freq_cfg())
                    {
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto.sched2proto_notify(generic_macops, PROTSCHED_EVT_FREQCFG);

                        /* transition to config. freq state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGFREQ);
                        goto done_exit;
                    }

                    /* check to see if we need to switch antennas */
                    if(generic_smops->is_ant_switch())
                    {
                        if (xmitSelectCmd_S2_inventoriedA(generic_macops, &selectTime))//盘点结束反转一下标志
                        {
                            return -1;
                        }
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto.sched2proto_notify(generic_macops, PROTSCHED_EVT_ANTCFG);

                        /* transition to config. antenna state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGANT);
                        goto done_exit;
                    }
                }

                /* if required, call carrier adjust routine */
                if(generic_schedstate->adjcw_time > 0)
                {
                    if(generic_smops->adjcw() != 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }

                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* ok - we now know that we have some time to run protocol */
                    if(generic_smops->calc_prot_time((unsigned int*)&protrunms)!= 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }
                else
                {
                    /* if doing continuous tx just set the time to run to the tx on time */
                    protrunms = generic_schedstate->freq_on_time;
                }

#ifdef PROTSCHED_PMS_INV
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms inv: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_INV
                /* call the protocol reset logic */
                generic_smops->pre_prot_cfg();
                //printf("proto inventory\r\n");
                proterr = generic_macops->proto.inventory(generic_macops,
                          protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat, inventory_init_flag);
                inventory_init_flag = 0;
                if(proterr != 0)
                {
                    /* short circuit the inventory loop when protocol indicates error - note
                       that we don't actually change state, counters or cease operations
                       we just short circuit the current loop - external code will determine
                       if an event occurred that should cease further state machine operations*/
                    goto done_exit;
                }
                if(generic_schedstate->last_prot_stat & INVENTORY_CMD_END)
                {
                    //printf("last prot stat CMD END\r\n");
                    /* we need to short circuit further inventory processing
                       when we get this flag */

                    /* transition to EXIT state - we're done no antenna switching
                       or frequency hopping for access cmds*/
                    protsched_setNewState(PROTSCHED_STATE_EXIT);
                    /* short circuit */
                    goto done_exit;
                }

                /* post protocol config logic*/
                if(generic_smops->post_prot_cfg() != 0) {
                    retval = -1;
                    goto done_exit;
                }
            } //while(1) from above
        }
#ifdef SUPPORT_29K
        else if(generic_schedstate->curr_cmd == CMD_29KINV)
        {
            /* inventory command must obey:
             - freq hop timer
             - antenna dwell timer
             - inv cycle counter */
            /* prime the value so that we don't needlessly call protocol and waste time*/
            //while(1)
            {
                if(generic_macops->hostif.llif.isCANCEL()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* we only really need to service the host for inventories - because
                   everything else will only run for a finite amount of time
                   EVENTUALLY - we should just another state for servicing the host interface */
                if(generic_smops->is_svc_host()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* ensure that the pre_cmdresp_tx_task callback is configured */
                generic_macops->hostif.pre_cmdresp_tx_task = generic_pretx_task;

                /* Only switch frequency/antenna if continuous TX is not enabled */
                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* check to see if we need to switch frequencies */
                    if(generic_smops->is_freq_cfg())
                    {
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto29k.sched2proto_notify(generic_macops, PROTSCHED_EVT_FREQCFG);

                        /* transition to config. freq state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGFREQ);
                        goto done_exit;
                    }

                    /* check to see if we need to switch antennas */
                    if(generic_smops->is_ant_switch())
                    {
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto29k.sched2proto_notify(generic_macops, PROTSCHED_EVT_ANTCFG);

                        /* transition to config. antenna state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGANT);
                        goto done_exit;
                    }
                }

                /* if required, call carrier adjust routine */
                if(generic_schedstate->adjcw_time > 0)
                {
                    if(generic_smops->adjcw() != 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }

                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* ok - we now know that we have some time to run protocol */
                    if(generic_smops->calc_prot_time((unsigned int*)&protrunms)!= 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }
                else
                {
                    /* if doing continuous tx just set the time to run to the tx on time */
                    protrunms = generic_schedstate->freq_on_time;
                }
                /* call the protocol reset logic */
                generic_smops->pre_prot_cfg();
                proterr = generic_macops->proto29k.inventory(generic_macops,
                          protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat, inventory_init_flag);
                inventory_init_flag = 0;
                if(proterr != 0)
                {
                    /* short circuit the inventory loop when protocol indicates error - note
                       that we don't actually change state, counters or cease operations
                       we just short circuit the current loop - external code will determine
                       if an event occurred that should cease further state machine operations*/
                    goto done_exit;
                }
                if(generic_schedstate->last_prot_stat & INVENTORY_CMD_END)
                {
                    /* we need to short circuit further inventory processing
                       when we get this flag */

                    /* transition to EXIT state - we're done no antenna switching
                       or frequency hopping for access cmds*/
                    protsched_setNewState(PROTSCHED_STATE_EXIT);
                    /* short circuit */
                    goto done_exit;
                }

                /* post protocol config logic*/
                if(generic_smops->post_prot_cfg() != 0) {
                    retval = -1;
                    goto done_exit;
                }
            } //while(1) from above
        }
#endif
#ifdef SUPPORT_6B
        else if(generic_schedstate->curr_cmd == CMD_6BINV)
        {
            /* inventory command must obey:
             - freq hop timer
             - antenna dwell timer
             - inv cycle counter */
            /* prime the value so that we don't needlessly call protocol and waste time*/
            while(1)
            {
                if(generic_macops->hostif.llif.isCANCEL()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* we only really need to service the host for inventories - because
                   everything else will only run for a finite amount of time
                   EVENTUALLY - we should just another state for servicing the host interface */
                if(generic_smops->is_svc_host()) {
                    /* just a short circuit - outer proc_state() function handles common tasks*/
                    goto done_exit;
                }
                /* ensure that the pre_cmdresp_tx_task callback is configured */
                generic_macops->hostif.pre_cmdresp_tx_task = generic_pretx_task;

                /* Only switch frequency/antenna if continuous TX is not enabled */
                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* check to see if we need to switch frequencies */
                    if(generic_smops->is_freq_cfg())
                    {
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto6b.sched2proto_notify(generic_macops, PROTSCHED_EVT_FREQCFG);

                        /* transition to config. freq state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGFREQ);
                        goto done_exit;
                    }

                    /* check to see if we need to switch antennas */
                    if(generic_smops->is_ant_switch())
                    {
                        /* notify the protocol module of this event - about to config freq */
                        generic_macops->proto6b.sched2proto_notify(generic_macops, PROTSCHED_EVT_ANTCFG);

                        /* transition to config. antenna state*/
                        protsched_setNewState(PROTSCHED_STATE_CFGANT);
                        goto done_exit;
                    }
                }

                /* if required, call carrier adjust routine */
                if(generic_schedstate->adjcw_time > 0)
                {
                    if(generic_smops->adjcw() != 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }

                if(!(generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX))
                {
                    /* ok - we now know that we have some time to run protocol */
                    if(generic_smops->calc_prot_time((unsigned int*)&protrunms)!= 0) {
                        retval = -1;
                        goto done_exit;
                    }
                }
                else
                {
                    /* if doing continuous tx just set the time to run to the tx on time */
                    protrunms = generic_schedstate->freq_on_time;
                }
                /* call the protocol reset logic */
                generic_smops->pre_prot_cfg();
                proterr = generic_macops->proto6b.inventory(generic_macops,
                          protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                if(proterr != 0)
                {
                    /* short circuit the inventory loop when protocol indicates error - note
                       that we don't actually change state, counters or cease operations
                       we just short circuit the current loop - external code will determine
                       if an event occurred that should cease further state machine operations*/
                    goto done_exit;
                }
                if(generic_schedstate->last_prot_stat & INVENTORY_CMD_END)
                {
                    /* we need to short circuit further inventory processing
                       when we get this flag */

                    /* send antenna and cycle end packets here */
                    tmpret = generic_smops->ant_end(generic_schedstate->curr_ant_idx, generic_schedstate->ppktbuff);
                    if(tmpret != 0) {
                        retval = -1;
                        goto done_exit;
                    }

                    tmpret = generic_smops->cyc_end(generic_schedstate->ppktbuff);
                    if(tmpret != 0) {
                        retval = -1;
                        goto done_exit;
                    }

                    /* transition to EXIT state - we're done no antenna switching
                       or frequency hopping for access cmds*/
                    protsched_setNewState(PROTSCHED_STATE_EXIT);
                    /* short circuit */
                    goto done_exit;
                }

                /* post protocol config logic*/
                if(generic_smops->post_prot_cfg() != 0) {
                    retval = -1;
                    goto done_exit;
                }
            } //while(1) from above
        }
#endif
        else
        {
            generic_smops->pre_prot_cfg();
            /* other commands must obey: - frequency hop timer */
            protrunms = generic_schedstate->freq_rem;
            tmpret = 0;
            switch(generic_schedstate->curr_cmd)
            {
            case CMD_18K6CREAD:
#ifdef PROTSCHED_PMS_RD
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms rd: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_RD
                proterr = generic_macops->proto.read(generic_macops,protrunms,
                                                     generic_schedstate->protflags,
                                                     &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6CTESTREAD:
#ifdef PROTSCHED_PMS_RD
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms rd: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_RD
                proterr = generic_macops->proto.testread(generic_macops,protrunms,
                                                     generic_schedstate->protflags,
                                                     &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6CWRITE:
#ifdef PROTSCHED_PMS_WR
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms wr: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_WR
                proterr = generic_macops->proto.write(generic_macops,protrunms,
                                                      generic_schedstate->protflags,
                                                      &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6CTESTWRITE:
#ifdef PROTSCHED_PMS_WR
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms wr: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_WR
                proterr = generic_macops->proto.testwrite(generic_macops,protrunms,
                                                      generic_schedstate->protflags,
                                                      &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6CLOCK:
#ifdef PROTSCHED_PMS_LK
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms lk: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_LK
                proterr = generic_macops->proto.lock(generic_macops,protrunms,
                                                     generic_schedstate->protflags,
                                                     &generic_schedstate->last_prot_stat);
                break;

            case CMD_18K6CKILL:
#ifdef PROTSCHED_PMS_KL
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms kl: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_KL
                proterr = generic_macops->proto.kill(generic_macops,protrunms,
                                                     generic_schedstate->protflags,
                                                     &generic_schedstate->last_prot_stat);
                break;

            case CMD_18K6CBLOCKERASE:
#ifdef PROTSCHED_PMS_BE
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms be: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_BE
                proterr = generic_macops->proto.blockErase(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;

            case CMD_18K6CBLOCKWRITE:
#ifdef PROTSCHED_PMS_BWR
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms bwr: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_BWR
                proterr = generic_macops->proto.blockWrite(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;

            case CMD_18K6C_MEAS:
#ifdef PROTSCHED_PMS_MEAS
                generic_macops->dbg.pr_ser("GENERIC SM: protrunms meas: %d\r\n",protrunms);
#endif //PROTSCHED_PMS_MEAS
                proterr = generic_macops->proto.meas(generic_macops,protrunms,
                                                     generic_schedstate->protflags,
                                                     &generic_schedstate->last_prot_stat);
                break;

            case CMD_18K6C_START_TLOGGER:
                proterr = generic_macops->proto.startMeas(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_STOP_TLOGGER:
                proterr = generic_macops->proto.stopMeas(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_READMEM:
                proterr = generic_macops->proto.readMemory(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_WRITEMEM:
                proterr = generic_macops->proto.writeMemory(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_REDREG:
                proterr = generic_macops->proto.readReg(generic_macops,protrunms,
                                                        generic_schedstate->protflags,
                                                        &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_LOADREGS:
                proterr = generic_macops->proto.loadRegs(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_18K6C_LEDCTRL:
                proterr = generic_macops->proto.ledCtrl(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;  
            case CMD_18K6C_STATECHECK:
                proterr = generic_macops->proto.stateCheck(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;  
            case CMD_18K6C_DEEPSLEEP:
                proterr = generic_macops->proto.deepSleep(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;  
            case CMD_18K6C_WAKEUP:
                proterr = generic_macops->proto.wakeUp(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;              
#ifdef SUPPORT_29K            
            case CMD_29KREAD:
                proterr = generic_macops->proto29k.read(generic_macops,protrunms,
                                                        generic_schedstate->protflags,
                                                        &generic_schedstate->last_prot_stat);
                break;

            case CMD_29KWRITE:
                proterr = generic_macops->proto29k.write(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;

            case CMD_29KLOCK:
                proterr = generic_macops->proto29k.lock(generic_macops,protrunms,
                                                        generic_schedstate->protflags,
                                                        &generic_schedstate->last_prot_stat);
                break;

            case CMD_29KKILL:
                proterr = generic_macops->proto29k.kill(generic_macops,protrunms,
                                                        generic_schedstate->protflags,
                                                        &generic_schedstate->last_prot_stat);
                break;

            case CMD_29KERASE:
                proterr = generic_macops->proto29k.erase(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
            case CMD_29K_LEDCTRL:
                proterr = generic_macops->proto29k.ledCtrl(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
#endif
#ifdef SUPPORT_6B
            case CMD_6BREAD:
                proterr = generic_macops->proto6b.read(generic_macops,protrunms,
                                                       generic_schedstate->protflags,
                                                       &generic_schedstate->last_prot_stat);
                break;
            case CMD_6BWRITE:
                proterr = generic_macops->proto6b.write(generic_macops,protrunms,
                                                        generic_schedstate->protflags,
                                                        &generic_schedstate->last_prot_stat);
                break;
            case CMD_6BLOCK:
                proterr = generic_macops->proto6b.lock(generic_macops,protrunms,
                                                       generic_schedstate->protflags,
                                                       &generic_schedstate->last_prot_stat);
                break;
            case CMD_6BQUERYLOCK:
                proterr = generic_macops->proto6b.querylock(generic_macops,protrunms,
                          generic_schedstate->protflags,
                          &generic_schedstate->last_prot_stat);
                break;
#endif
            default:
                /* command is not supported yet - BUT IS A VALID COMMAND!*/
                generic_macops->dbg.pr_ser("GENERIC SM: command %x IS valid, but has no code support yet\r\n",
                                           generic_schedstate->curr_cmd);
                break;
            }

            /* NOTE - don't have a generic_smops->cyc_end_handler()end handler here.
               This is currently by design because the access commands are not running
               multiple cycles. */
            
            /* transition to EXIT state - we're done no antenna switching or frequency hopping for access cmds*/
						{
						  protsched_setNewState(PROTSCHED_STATE_EXIT);
						}

            goto done_exit;
        }
        break;

    case 3:
    default:
done_exit:
        generic_cmd_state_step = 0;
        if(proterr != 0)
        {
            /* just output a warning for now */
            /* Bug 10438 - Protocol Error Handling Mechanism */
#ifdef PROTSCHED_VERBERRS
            generic_macops->dbg.pr_ser("GENERIC SM: FYI protocol module indicated failure: %X\r\n",
                                       proterr);
#endif //PROTSCHED_VERBERRS
        }

#ifdef PROTSCHED_FUNCS
        generic_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
        break;
    }

    return retval;
}

/*
  generic_pretx_task

  This function is set as the hostif.pre_cmdresp_tx_task callback
  when CW is turned on - so that when time runs out during a blocking
  hostif tx, it can turn off CW in order to maintain regulatory
  compliance

  WARNING!!
  NEVER NEVER TRY TO TRANSMIT HOST PACKETS IN THIS FUNCTION

*/
static int generic_pretx_task(void)
{
    int retval = 0;
    unsigned int diff = 0;

    /* if doing continuous TX, just exit */
    if (generic_schedstate->freq_flag & PROTSCHED_FREQFLAG_CONTINUOUSTX)
    {
        goto done_exit;
    }

    diff = generic_macops->cpu.diff_ms(generic_schedstate->freq_timer);
    /* check freq time */
    if(diff >= generic_schedstate->freq_on_time)
    {
        /* we've run out of time for CW - must turn it off! */
        if(generic_macops->rftc.api.CarrierWave_Off(generic_macops) != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is critical! - don't override macerrno
               but do print a message! */
            generic_macops->dbg.pr_ser("%s BAD! failed to turn of CW!\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            retval = -1;
            goto done_exit;
        }

        /* update the freq off timer - this is done immediately after
           we turn off CW - so that every bit of firmware overhead counts towards
           the off time requirement */
        generic_macops->cpu.get_lltimer(&generic_schedstate->freq_off_timer);

        /* clear the flag now - so that other code will actually attempt to turn it back on.*/
        generic_schedstate->cw_flag &= ~PROTSCHED_CWFLAG_CWON;
    }

done_exit:
    return retval;
}

