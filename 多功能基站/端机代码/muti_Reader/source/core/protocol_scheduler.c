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

/* state machine init function externs */
extern int generic_sm_init(struct protsched_state_data* schedstate, struct macops* themacops );

/* macops pointer for this module */
static struct macops* protcmd_macops;

/* protocol scheduler state data container
   holds a whole bunch of data for the protocol scheduler
   including the all state machine operations func ptrs */
//static struct protsched_state_data protsched_state;
struct protsched_state_data protsched_state;

/* packet buffer for antenna begin / end packets */
static unsigned char protsched_pkt_buff[(RFID_PACKET_CMN_LEN*RFID_PACKET_BYTES_PER_UNIT) +
                                                                                         (RFID_PACKET_ADDITIONAL_UNIT_LEN(RFID_PACKET_ANTENNA_BEGIN)*RFID_PACKET_BYTES_PER_UNIT) +
                                                                                         (RFID_PACKET_ADDITIONAL_UNIT_LEN(RFID_PACKET_ANTENNA_END)*RFID_PACKET_BYTES_PER_UNIT)];

/* define the common instrumentation data collection */
static unsigned int inst_data[PSINST_NUM];
unsigned int* protsched_inst;

/* protocol scheduler state machine ops functions */
static int generic_proc_state(int init_flag);
static int generic_svc_host(void);
static int generic_ant_begin(unsigned int antidx,
                             unsigned char* pktbuff);
static int generic_ant_end(unsigned int antidx,
                           unsigned char* pktbuff);
static int generic_cyc_begin(unsigned char* pktbuff);
static int generic_cyc_end(unsigned char* pktbuff);
static int generic_is_ant_switch(void);
static int generic_is_freq_cfg(void);
static int generic_is_svc_host(void);
static int generic_is_svc_host(void);
static int generic_find_en_freq(unsigned int listzero,
                                unsigned int listlast,
                                unsigned int findstart,
                                unsigned int *foundidx);
static int generic_cfg_ant(struct protsched_sm_ops* smops,
                           unsigned int trans_norm,
                           unsigned int trans_exit);
static int generic_carrier_info(unsigned char* pktbuff, unsigned short cw_flags,
                                unsigned int chanidx);
static int generic_pre_prot_cfg(void);
static int generic_post_prot_cfg(void);
static int generic_adjcw(void);
static int generic_calc_prot_time(unsigned int* prot_time_ms);
static int generic_wait_freqoff_exp(void);

/* State machine state handlers - implemented in generic_sm.c */
int generic_idle_state(void);
int generic_cfgfreq_state(void);
int generic_cfgant_state(void);
int generic_cmd_state(int init_flag);
int generic_lbt_state(void);
int generic_exit_state(void);

/*
  protocol scheduler initialization function
  This will be call at system boot time -
  it should only initialize internal data structures,
  function pointers etc to default states!
*/
int protsched_init(struct macops* themacops)
{
    int retval = 0;
    protcmd_macops = themacops;
    protsched_inst = inst_data;
    /* default state data -- at init / reinit time
     * it is very important to set these to default "SAFE" values
     */
    protsched_state.state          = PROTSCHED_STATE_IDLE;
    protsched_state.curr_cmd       = 0;
    protsched_state.max_antcycs    = 0;
    protsched_state.curr_antcycs   = 0;
    protsched_state.cw_flag        = PROTSCHED_CWFLAG_NONE;
    protsched_state.ant_flag       = PROTSCHED_ANTFLAG_START;
    protsched_state.host_lnk_timer = 0;
    protsched_state.freq_flag      = PROTSCHED_FREQFLAG_START;
    protsched_state.freq_timer     = 0;
    protsched_state.freq_off_timer = 0;
    protsched_state.freq_rem       = 0;
    protsched_state.freq_on_time   = 0;
    protsched_state.curr_freq_idx  = 0;
    protsched_state.last_freq_idx  = 0;
    protsched_state.curr_ftime_idx = 0;
    protsched_state.adjcw_time     = 0;
    protsched_state.adjcw_timer    = 0;
    protsched_state.adjcw_rem      = 0;
    protsched_state.modeflags      = PROTSCHED_MODEFLAG_NONE;
    protsched_state.ant_dwell_timer= 0;
    protsched_state.ant_dwell_rem  = 0;
    protsched_state.ant_dwell      = 0;
    protsched_state.curr_ant_idx   = 0;
    protsched_state.last_ant_idx   = 0;
    protsched_state.max_inv_cnt    = 0;
    protsched_state.curr_inv_cnt   = 0;
    protsched_state.eventflags     = PROTSCHED_EVTFLAG_NONE;
    protsched_state.lbt_threash    = 0;
    protsched_state.lbt_chans      = 0;
    protsched_state.last_prot_stat = 0;
    protsched_state.protflags      = 0;
    protsched_state.smops.proc_state       = generic_proc_state;
    protsched_state.smops.svc_host         = generic_svc_host;
    protsched_state.smops.ant_begin        = generic_ant_begin;
    protsched_state.smops.ant_end          = generic_ant_end;
    protsched_state.smops.cyc_begin        = generic_cyc_begin;
    protsched_state.smops.cyc_end          = generic_cyc_end;
    protsched_state.smops.is_ant_switch    = generic_is_ant_switch;
    protsched_state.smops.is_freq_cfg      = generic_is_freq_cfg;
    protsched_state.smops.is_svc_host      = generic_is_svc_host;
    protsched_state.smops.find_en_freq     = generic_find_en_freq;
    protsched_state.smops.cfg_ant          = generic_cfg_ant;
    protsched_state.smops.carrier_info     = generic_carrier_info;
    protsched_state.smops.pre_prot_cfg     = generic_pre_prot_cfg;
    protsched_state.smops.post_prot_cfg    = generic_post_prot_cfg;
    protsched_state.smops.adjcw            = generic_adjcw;
    protsched_state.smops.calc_prot_time   = generic_calc_prot_time;
    protsched_state.smops.wait_freqoff_exp = generic_wait_freqoff_exp;

    /* setup the packet buffer pointer */
    protsched_state.ppktbuff = protsched_pkt_buff;

    /* now call the generic state machine init function
       so they can fix up their function pointers*/
    retval = generic_sm_init(&protsched_state, protcmd_macops);

    return retval;
}

/*
  protsched_setNewState
*/
void protsched_setNewState(unsigned int newstate)
{
#ifdef PROTSCHED_STATETRANS
    protcmd_macops->dbg.pr_ser("protsched: state trans F(%d) T(%d)\r\n",
                               protsched_state.state, newstate);
#endif //PROTSCHED_STATETRANS
    protsched_state.state = newstate;
}

/* 保持本次命令的累计计数，刷新时不清零，也不主动向上位机发包。 */
static void publish_inventory_stats(void)
{
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_QUERY,    getInvAllStat(QUERYS));
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_RN16RCV,  getInvAllStat(RN16RCV));
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_RN16TO,   getInvAllStat(RN16TO));
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_EPCTO,    getInvAllStat(EPCTO));
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_TAGREADS, getInvAllStat(TAGREADS));
    protcmd_macops->hostif.loc_wr_reg(HST_INV_STATS_EPCCRC,   getInvAllStat(EPCCRC));
}

/*
  protocol_scheduler

  Description:
  This function is the outer most scheduling function
  called from csm_exec_state() to schedule handling of
  RFID protocol related commands.

  This function continuously calls the generic state machine
  proc_state() function. When the state machine returns to IDLE
  state processing is deemed done and this function returns to the caller.

  Note: it is the generic state machine's responsibility to leave the common
  "protsched_state" data in a suitable condition when it returns to IDLE state.


  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
int protocol_scheduler(struct macops* themacops, int init_flag)
{
    int retval = 0;
    int tmpret = 0;
    unsigned int loc_HST_REGULATORY_REGION = REGION_UNDEFINED;

    static int protocol_scheduler_step = 0;
    static int proc_state_init_flag = 0;
    static unsigned int stats_last_ms;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

    if (init_flag == 1) {
        protocol_scheduler_step = 0;
        proc_state_init_flag = 1;
    }
    //printf("protocol_scheduler_step %d\r\n", protocol_scheduler_step);

    switch (protocol_scheduler_step) {
    case 0:
        /* Clear All Statistics */
        clrInvStats(2);

        /* Clear LBT Statisitcs */
        //    protcmd_macops->rftc.api.lbtopts.lbt_intf_present_flag = 0;
        //    protcmd_macops->rftc.api.lbtopts.lbt_intf_present_starttime = 0;
        //    protcmd_macops->rftc.api.lbtopts.lbt_stats_intf_duration = 0;
        //    protcmd_macops->rftc.api.lbtopts.lbt_stats_intf_count = 0;

        /* pull in the current regulatory region */
        tmpret = protcmd_macops->hostif.loc_rd_reg(HST_REGULATORY_REGION, &loc_HST_REGULATORY_REGION);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_REGULATORY_REGION"
                                       " register???\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }

        /* sanity check */
        if(loc_HST_REGULATORY_REGION >= NUM_VALID_REGIONS)
        {
#ifdef PROTSCHED_VERBERRS
            protcmd_macops->dbg.pr_ser("%s BAD - invalid regulatory region selected",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            macerrno = CSM_ERR_PROTSCHED_BADREGION;
            retval = -1;
            goto done_exit;
        }

        /* call an rf control setup command - needs to be run prior to any protocol command! */
        //printf("InitQueryParms\r\n");
        tmpret = protcmd_macops->rftc.rfcomm.InitQueryParms();
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            protcmd_macops->dbg.pr_ser("%s BAD - rftc.rfcomm.InitQueryParms() failed (0x%x)\r\n", tmpret);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno */
            retval = -1;
            goto done_exit;
        }

        protocol_scheduler_step = 1;
        break;
    case 1:
        /* run the generic protocol scheduler state machine now!
           NOTE - the state machine MUST implement and MUST return to
           PROTSCHED_STATE_IDLE to cause the protocol scheduler to
           exit processing! */
        tmpret = protsched_state.smops.proc_state(proc_state_init_flag);

        /* 连续开场盘点在启动时、每秒及正常退出时刷新。出错由 done_exit 处理。 */
        if (tmpret == 0 && (protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY))
        {
            unsigned int now_ms;
            protcmd_macops->cpu.get_msctr(&now_ms);
            if (proc_state_init_flag || protsched_state.state == PROTSCHED_STATE_IDLE ||
                now_ms - stats_last_ms >= 1000U)
            {
                publish_inventory_stats();
                stats_last_ms = now_ms;

                /* 沿用开场配置，只读片内告警，不触发重调谐或重新开场。 */
                if (protsched_state.state == PROTSCHED_STATE_CMD &&
                    protcmd_macops->rftc.api.carrierWaveIsOn && !protsched_state.inventory_fault)
                {
                    unsigned short alarm = 0;
                    if (protcmd_macops->FM13RDif.rd_reg(FM13RD_REG_TEMP_ALARM, &alarm))
                        protsched_state.inventory_fault = RFTC_ERR_XVCR_HEALTH_CHECK_FAIL;
                    else if (alarm & 0x8000U)
                        protsched_state.inventory_fault = RFTC_ERR_XCVRTEMPTOOHOT;
                }
            }
        }
        proc_state_init_flag = 0;
        if(tmpret != 0)
        {
#ifdef PROTSCHED_EXIT_COND
            protcmd_macops->dbg.pr_ser("protsched: exiting on error\r\n"
                                       " error    = 0x%X\r\n"
                                       " macerrno = 0x%X\r\n"
                                       " state    = 0x%X\r\n",
                                       tmpret, macerrno, protsched_state.state);
#endif //PROTSCHED_EXIT_COND
            /* don't override macerrno */
            retval = -1;
            goto done_exit;
        }

        if(protsched_state.state == PROTSCHED_STATE_IDLE)
        {
#ifdef PROTSCHED_EXIT_COND
            protcmd_macops->dbg.pr_ser("protsched: exiting prot. sched. sm"
                                       " normally at IDLE state\r\n");
#endif //PROTSCHED_EXIT_COND
            /* we break when the state machine is at PROTSCHED_STATE_IDLE */
            retval = 1;
        }
        break;
    case 2:
    default:
done_exit:
        /* remove the pre_cmdresp_tx_task callback */
        protcmd_macops->hostif.pre_cmdresp_tx_task = 0x00000000;
        /* we always set protocol scheduler state back to IDLE before exit*/
        protsched_setNewState(PROTSCHED_STATE_IDLE);
        publish_inventory_stats();
        protcmd_macops->hostif.loc_wr_reg(HST_INV_RSSI_FILTERING_COUNT, protcmd_macops->rssiFilterCount);
#ifdef PROTSCHED_FUNCS
        protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
        protocol_scheduler_step = 0;
        break;
    }

    return retval;
}

/*
  generic_proc_state

  Description:
  Runs protocol scheduler state machine logic
  This handles enabling / disabling CW, switching antennas and switching freqs
  and updating internal state machine data

  GENERIC IMPLEMENTATION STATE MACHINE.

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno updated
*/
static int generic_proc_state(int init_flag)
{
    int retval = 0;
    static int generic_cmd_state_init_flag = 1;

    if (init_flag == 1)
        protsched_state.state = PROTSCHED_STATE_IDLE;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* 由调度器统一关场，驱动层不递归发送报文或切换状态。 */
    if ((protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY) &&
        protsched_state.inventory_fault)
    {
        macerrno = protsched_state.inventory_fault;
        protsched_setNewState(PROTSCHED_STATE_EXIT);
    }

    /* first service the host if we need to */
    if(protsched_state.smops.is_svc_host())
    {
        /* service the host (this is fast) */
        if(protsched_state.smops.svc_host() != 0)
        {
#ifdef PROTSCHED_EXIT_COND
            protcmd_macops->dbg.pr_ser("GENERIC SM: exiting on host service event/error\r\n"
                                       " macerrno = 0x%X\r\n",macerrno);
#endif //PROTSCHED_EXIT_COND
            /* transition to exit state */
            protsched_setNewState(PROTSCHED_STATE_EXIT);
        }
    }

    if(protcmd_macops->hostif.llif.isABORT() && (protsched_state.state != PROTSCHED_STATE_EXIT))
    {
        /* here's a doozy to check if we need to unwind
          on an ABORT event from the host*/

#ifdef PROTSCHED_EXIT_COND
        protcmd_macops->dbg.pr_ser("GENERIC SM: detected ABORT, going to EXIT early\r\n");
#endif //PROTSCHED_EXIT_COND
        /* transition to PROTSCHED_STATE_CFGFREQ */
        protsched_setNewState(PROTSCHED_STATE_EXIT);

        /* DO NOT NOT NOT clear the abort condition here..  that will happen up higher in the csm */
    }
    else if(protcmd_macops->hostif.llif.isCANCEL())
    {
        /* we are done if we get a CANCEL - no matter how many cycles have
           been requested */
#ifdef PROTSCHED_EXIT_COND
        protcmd_macops->dbg.pr_ser("GENERIC SM: exiting ");
        if(protsched_state.max_antcycs == HST_ANT_CYCLES_CYCLES_INFINITE)
        {
            protcmd_macops->dbg.pr_ser("continuous ");
        }
        else
        {
            protcmd_macops->dbg.pr_ser("finite ");
        }
        protcmd_macops->dbg.pr_ser("mode on CANCEL (ant cyc %d)\r\n",protsched_state.curr_antcycs);
#endif //PROTSCHED_EXIT_COND
        /* clear cancel condition */
        protcmd_macops->hostif.llif.clrCANCEL();

        /* FYI - we don't send Antenna end packet here because we DID NOT FINISH WITH THE ANTENNA */
        /* FYI - we don't send Cycle end packet here because we DID NOT COMPLETE THE CYCLE */

        /* transition to EXIT state */
        protsched_setNewState(PROTSCHED_STATE_EXIT);
    }

    switch(protsched_state.state)
    {
    case PROTSCHED_STATE_IDLE:
        //printf("PROTSCHED_STATE_IDLE\r\n");
        retval = generic_idle_state();
        generic_cmd_state_init_flag = 1;
        break;

    case PROTSCHED_STATE_CFGFREQ:
        //printf("PROTSCHED_STATE_CFGFREQ\r\n");
        retval = generic_cfgfreq_state();
        break;

    case PROTSCHED_STATE_CFGANT:
        //printf("PROTSCHED_STATE_CFGANT\r\n");
        retval = generic_cfgant_state();
        break;

    case PROTSCHED_STATE_LBT:
        //printf("PROTSCHED_STATE_LBT\r\n");
        retval = generic_lbt_state();
        break;

    case PROTSCHED_STATE_CMD:
        //printf("PROTSCHED_STATE_CMD\r\n");
        retval = generic_cmd_state(generic_cmd_state_init_flag);
        generic_cmd_state_init_flag = 0;
        break;

    case PROTSCHED_STATE_EXIT:
        //printf("PROTSCHED_STATE_EXIT\r\n");
        retval = generic_exit_state();
        break;

    default:
        protcmd_macops->dbg.pr_ser("GENERIC SM: BAD UNKNOWN STATE (Corruption?)!\r\n");
        retval = -1;
        macerrno = CSM_ERR_PROTSCHED_UNKST;
        goto done_exit;
    }

done_exit:
    if(retval != 0)
    {
#ifdef PROTSCHED_EXIT_COND
        protcmd_macops->dbg.pr_ser("GENERIC SM: errors occurred forcing EXIT state\r\n");
#endif //PROTSCHED_EXIT_COND
        /* 主循环下一次执行前会清 macerrno，保留开场、锁相或对消失败原因。 */
        if ((protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY) &&
            !protsched_state.inventory_fault)
            protsched_state.inventory_fault = macerrno ? macerrno : RFTC_ERR_XVCR_HEALTH_CHECK_FAIL;

        /* force exit state for given SM*/
        protsched_setNewState(PROTSCHED_STATE_EXIT);
        generic_exit_state();
    }

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    return retval;
}

/*
  generic_is_ant_switch

  Description:
  Utility to update the antenna flag state and tell the caller
  if an antenna switch is required or not

  Returns 1 if a switch is required, 0 if no switch is required.
  When 1 is returned the caller should transition to CFGANT state
*/
static int generic_is_ant_switch(void)
{
    int retval = 0;
    unsigned int diff = 0;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* check inventory round counter */
    if((protsched_state.max_inv_cnt > 0) && (protsched_state.curr_inv_cnt >= protsched_state.max_inv_cnt))
    {
        dwtFlagvh = 0;
        dwtZeroCrossing = 0;
#ifdef PROTSCHED_INVCNT
        protcmd_macops->dbg.pr_ser("protsched: inv rnd max (0x%x), ant 0x%x\r\n",
                                   protsched_state.curr_inv_cnt,
                                   protsched_state.curr_ant_idx);
#endif //PROTSCHED_INVCNT
        retval = 1;
        goto done_exit;
    }

    /* check dwell time */
    //diff = protcmd_macops->cpu.diff_ms(protsched_state.ant_dwell_timer);
    diff = cpu_diff_ms_once(protsched_state.ant_dwell_timer);
    //protcmd_macops->dbg.pr_ser("diff: %d,ant_dwell_timer: 0x%x,DWT->CYCCNT: 0x%x,dwtFlagvh:%d\r\n",diff,protsched_state.ant_dwell_timer,DWT->CYCCNT,dwtFlagvh);

    if((protsched_state.ant_dwell > 0) && (diff >= protsched_state.ant_dwell))
    {
        dwtFlagvh = 0;
        dwtZeroCrossing = 0;
#ifdef PROTSCHED_ANTDWELL
        protcmd_macops->dbg.pr_ser("protsched: dwell exp, ant 0x%x\r\n",
                                   protsched_state.curr_ant_idx);
#endif //PROTSCHED_ANTDWELL
        /* set the last antenna desc. index here - it can only be valid at this point */
        protsched_state.last_ant_idx = protsched_state.curr_ant_idx;
        retval = 1;
        goto done_exit;
    }

    /* if we're using dwell - update remaining time*/
    if(protsched_state.ant_dwell > 0)
    {
        protsched_state.ant_dwell_rem = protsched_state.ant_dwell - diff;
    }

done_exit:
    if(retval == 1)
    {
        /* increment the current antenna descriptor index */
        protsched_state.curr_ant_idx++;
        /* reset current inventory counter */
        protsched_state.curr_inv_cnt = 0;
        /* update event flags - an antenna switch causes
           the protocol algorythm reset event to be set */
        protsched_state.eventflags |= PROTSCHED_EVTFLAG_PROTALGRST;
    }
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  protsched_ant_begin
  Sends an antenna begin packet using the caller supplied packet buffer

  Returns
  0 on success
  -1 on failure and macerrno set appropriately
*/
static int generic_ant_begin(unsigned int antidx, unsigned char* pktbuff)
{
    int retval = 0, tmpret = 0;
    RFID_PACKET_ANTENNA_BEGIN* antbeg;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;

    antbeg = (RFID_PACKET_ANTENNA_BEGIN*)pktbuff;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s 0x%x\r\n", __FUNCTION__, antidx);
#endif //PROTSCHED_FUNCS

    if (!PACKET_ENABLED(protcmd_macops, STATUS_PACKETS_ENABLED))
    {
        /* short circuit - no errror */
        goto done_exit;
    }

    /* setup the packet */
    antbeg->cmn.pkt_ver = RFID_PACKET_VER_ANTENNA_BEGIN;
    antbeg->cmn.flags = 0;
    antbeg->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_BEGIN;
    antbeg->cmn.pkt_len = RFID_PACKET_LEN_ANTENNA_BEGIN;
    antbeg->cmn.res0 = 0;
    antbeg->antenna = antidx;

    /* TX it */
    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_ANTENNA_BEGIN);
    txflags.flags = HOSTTX_NONE;
    tmpret = protcmd_macops->hostif.tx((unsigned char*)antbeg, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK && tmpret != HOSTIF_IO_CANCEL)
    {
        /* error - don't touch macerrno*/
        retval = -1;
        goto done_exit;
    }

    /* reset the host link timer after touching the host interface*/
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_ant_end
  Sends an antenna end packet using the caller supplied packet buffer

  Returns
  0 on success
  -1 on failure and macerrno set appropriately
*/
static int generic_ant_end(unsigned int antidx, unsigned char* pktbuff)
{
    int retval = 0, tmpret = 0;
    RFID_PACKET_ANTENNA_END* antend;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;

    antend = (RFID_PACKET_ANTENNA_END*)pktbuff;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s 0x%x\r\n", __FUNCTION__, antidx);
#endif //PROTSCHED_FUNCS

    if (!PACKET_ENABLED(protcmd_macops, STATUS_PACKETS_ENABLED))
    {
        /* short circuit - no errror */
        goto done_exit;
    }

    /* setup the packet */
    antend->cmn.pkt_ver = RFID_PACKET_VER_ANTENNA_END;
    antend->cmn.flags = 0;
    antend->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_END;
    antend->cmn.pkt_len = RFID_PACKET_LEN_ANTENNA_END;
    antend->cmn.res0 = 0;

    /* TX it */
    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_ANTENNA_END);
    txflags.flags = HOSTTX_NONE;
    tmpret = protcmd_macops->hostif.tx((unsigned char*)antend, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK && tmpret != HOSTIF_IO_CANCEL)
    {
        /* error - don't touch macerrno*/
        retval = -1;
        goto done_exit;
    }
    /* reset the host link timer after touching the host interface*/
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_cyc_begin
  Sends an ANTENNA cycle begin packet using the caller supplied packet buffer

  Returns
  0 on success
  -1 on failure and macerrno set appropriately
*/
static int generic_cyc_begin(unsigned char* pktbuff)
{
    int retval = 0, tmpret = 0;
    RFID_PACKET_ANTENNA_CYCLE_BEGIN* cycbeg;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;

    cycbeg = (RFID_PACKET_ANTENNA_CYCLE_BEGIN*)pktbuff;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

    if (!PACKET_ENABLED(protcmd_macops, STATUS_PACKETS_ENABLED))
    {
        /* short circuit - no errror */
        goto done_exit;
    }

    /* setup the packet */
    cycbeg->cmn.pkt_ver = RFID_PACKET_VER_CYCLE_BEGIN;
    cycbeg->cmn.flags = 0;
    cycbeg->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_CYCLE_BEGIN;
    cycbeg->cmn.pkt_len = RFID_PACKET_LEN_CYCLE_BEGIN;
    cycbeg->cmn.res0 = 0;

    /* TX it */
    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_CYCLE_BEGIN);
    txflags.flags = HOSTTX_NONE;
    tmpret = protcmd_macops->hostif.tx((unsigned char*)cycbeg, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK && tmpret != HOSTIF_IO_CANCEL)
    {
        /* error - don't touch macerrno*/
        retval = -1;
        goto done_exit;
    }
    /* reset the host link timer after touching the host interface*/
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_cyc_end
  Sends an ANTENNA cycle end packet using the caller supplied packet buffer

  Returns
  0 on success
  -1 on failure and macerrno set appropriately
*/
static int generic_cyc_end(unsigned char* pktbuff)
{
    int retval = 0, tmpret = 0;
    RFID_PACKET_ANTENNA_CYCLE_END* cycend;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;

    cycend = (RFID_PACKET_ANTENNA_CYCLE_END*)pktbuff;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

    if (!PACKET_ENABLED(protcmd_macops, STATUS_PACKETS_ENABLED))
    {
        /* short circuit - no errror */
        goto done_exit;
    }

    /* setup the packet */
    cycend->cmn.pkt_ver = RFID_PACKET_VER_CYCLE_END;
    cycend->cmn.flags = 0;
    cycend->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_CYCLE_END;
    cycend->cmn.pkt_len = RFID_PACKET_LEN_CYCLE_END;
    cycend->cmn.res0 = 0;

    /* TX it */
    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_CYCLE_END);
    txflags.flags = HOSTTX_NONE;
    tmpret = protcmd_macops->hostif.tx((unsigned char*)cycend, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK && tmpret != HOSTIF_IO_CANCEL)
    {
        /* error - don't touch macerrno*/
        retval = -1;
        goto done_exit;
    }
    /* reset the host link timer after touching the host interface*/
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_carrier_info
  Sends a carrier info packet using the caller supplied packet buffer

  Returns
  0 on success
  -1 on failure and macerrno set appropriately
*/
static int generic_carrier_info(unsigned char* pktbuff, unsigned short cw_flags, unsigned int chanidx)
{
    int retval = 0, tmpret = 0;
    RFID_PACKET_CARRIER_INFO* cwinfo;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;
    unsigned int tmpreg = 0;

    if(HostCmdData.prot_num != 4)
    {		
		return retval;
    }
    hostcmd_idle_recount();
    cwinfo = (RFID_PACKET_CARRIER_INFO*)pktbuff;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

    if (!PACKET_ENABLED(protcmd_macops, STATUS_PACKETS_ENABLED))
    {
        /* short circuit - no errror */
        goto done_exit;
    }

    /* setup the common packet fields */
    cwinfo->cmn.pkt_ver = RFID_PACKET_VER_CARRIER_INFO;
    cwinfo->cmn.flags = 0;
    cwinfo->cmn.pkt_type = RFID_PACKET_TYPE_CARRIER_INFO;
    cwinfo->cmn.pkt_len = RFID_PACKET_LEN_CARRIER_INFO;
    cwinfo->cmn.res0 = 0;

    /* set selector to desired channel */
    tmpret = protcmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, chanidx);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        protcmd_macops->dbg.pr_ser("%s BAD - failed to write HST_RFTC_FRQCH_SEL register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    /* now get PLLDIVMULT value for the channel we're interested in */
    tmpret = protcmd_macops->hostif.loc_rd_reg(HST_RFTC_FRQCH_DESC_PLLDIVMULT, &tmpreg);
    if(tmpret != 0)
    {
        /* this is BAD */
#ifdef PROTSCHED_VERBERRS
        protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_RFTC_FRQCH_DESC_PLLDIVMULT register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    /* set plldivmult value */
    cwinfo->plldivmult = tmpreg;

    /* set chan value */
    cwinfo->chan = chanidx;

    /* set cw_flags based on callers arg*/
    cwinfo->cw_flags = cw_flags;

    /* set ms_ctr - as close to TX as possible */
    protcmd_macops->cpu.get_msctr(&cwinfo->ms_ctr);

    /* TX it */
    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_CARRIER_INFO);
    txflags.flags = HOSTTX_NONE;
    tmpret = protcmd_macops->hostif.tx((unsigned char*)cwinfo, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK && tmpret != HOSTIF_IO_CANCEL)
    {
        /* error - don't touch macerrno*/
        retval = -1;
        goto done_exit;
    }
    /* reset the host link timer after touching the host interface*/
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_is_freq_cfg

  Description:
  Utility to determine if a frequency hop is required

  Returns 1 if a hop is required, 0 otherwise
  When 1 is returned the caller should transition to CFGFREQ state
*/
static int generic_is_freq_cfg(void)
{
    int retval = 0;
    unsigned int diff = 0;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

    diff = protcmd_macops->cpu.diff_ms(protsched_state.freq_timer);
    /* check freq time */
    if(diff >= protsched_state.freq_on_time)
    {
#ifdef PROTSCHED_FREQTIME
        protcmd_macops->dbg.pr_ser("GENERIC SM: freq exp (%d), freq 0x%x\r\n",
                                   diff, protsched_state.curr_freq_idx);
#endif //PROTSCHED_FREQTIME

        /* Note, This state doesn't need to update
           freq indexes etc in here - it will handle that in cfg freq state */

        /* freq on timer expired - return 1 */
        retval = 1;
        goto done_exit;
    }

    /* update the remaining time */
    protsched_state.freq_rem = protsched_state.freq_on_time - diff;

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/*
  generic_is_svc_host

  Description:
  Utility to determine if the host interface needs to be serviced

  VERY FAST FUNCTION

  Returns 1 if the host should be serviced, 0 otherwise

  Caller should call protsched_svc_host() as soon as possible.
*/
static int generic_is_svc_host(void)
{
    int retval = 0;

    /* need to schedule in the host interface link manager */
    if(protcmd_macops->cpu.diff_ms(protsched_state.host_lnk_timer) >= PROTSCHED_HOST_LNK_MS)
    {
#ifdef PROTSCHED_HOSTSVC
        /* DEBUG for bug fix for timeout issues found with host*/
        protcmd_macops->dbg.pr_ser("protsched: host svc timer exp\r\n");
#endif //PROTSCHED_HOSTSVC
        retval = 1;
    }

    return retval;
}

/*
  generic_svc_host

  Description:
  Utility to actually perform *MINIMAL HOST INTERFACE* servicing..

  Returns on success:
  0

  Returns on Error:
  -1 - might be a critical error - migbt be a connection lost.
*/
static int generic_svc_host(void)
{
    int retval = 0;
    int tmpret = 0;

    /* run the host interface link manager */
    tmpret = protcmd_macops->hostif.linkmgr();
    if(tmpret != HOSTIF_IO_OK)
    {
        retval = -1;
    }
    /* reset the host link timer now */
    protcmd_macops->cpu.get_lltimer(&protsched_state.host_lnk_timer);

    return retval;
}

/*
  generic_adjcw

  Description:
  Generic routine to adjust carrier based on timer setup

  Returns on success:
  0

  Returns on Error:
  -1 - critical error
*/
static int generic_adjcw(void)
{
    int retval = 0;
    unsigned int diff = 0;
    int adjit = 0;
#ifdef PROTSCHED_FUNCS
    {
        unsigned int currms = 0;
        protcmd_macops->cpu.get_msctr(&currms);
        protcmd_macops->dbg.pr_ser("+%s,msctr,%d\r\n",
                                   __FUNCTION__,
                                   currms);
    }
#endif // PROTSCHED_FUNCS
    if(protsched_state.adjcw_time == 0)
    {
        /* short circuit */
        goto done_exit;
    }


    /* diff current taime against time stamp - if we
       have gone past 50% of the time period we go ahead
       and do an adjust - to avoid wasting time chugging with the
       protocol module when it can't do anything with a small
       amount of remaining time.
       This basically allows us to do more cw adjustment, which is quite fast
       to avoid giving the protocol module tiny amounts of time in which
       it can't do anything*/
    diff = protcmd_macops->cpu.diff_ms(protsched_state.adjcw_timer);
    if((protsched_state.adjcw_time > 0) && (diff >= (protsched_state.adjcw_time >> 1)))
    {
#ifdef PROTSCHED_ADJCW
        {
            unsigned int currms = 0;
            protcmd_macops->cpu.get_msctr(&currms);
            protcmd_macops->dbg.pr_ser("protsched,adjcw timer exp,ms,%d\r\n",currms);
        }
#endif //PROTSCHED_ADJCW
        adjit = 1;
    }

    /* update remaining time*/
    if(protsched_state.adjcw_time > 0)
    {
        protsched_state.adjcw_rem = protsched_state.adjcw_time - diff;
    }

    if(adjit)
    {
//        unsigned int howlong = 0;
//        /* Recommend 400 us here */
//        if(protcmd_macops->rftc.api.llcwops.AdjustCW(protcmd_macops,400,&howlong)!= 0)
//        {
//            /* don't override macerrno */
//            retval = -1;
//            goto done_exit;
//        }

//        /* reset carrier adjust timer now */
//        protcmd_macops->cpu.get_lltimer(&protsched_state.adjcw_timer);
    }

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_calc_prot_time

  Description:
  calculates protocol run time based on
  TX on timer
  Antenna dwell timer
  Carrier adjust timer

  Returns on success:
  0 - with prottime containing the number of milliseconds for the protocol to run
*/
static int generic_calc_prot_time(unsigned int* prot_time_ms)
{
    int retval = 0;
    unsigned int timetorun;

    /* seed the value with the TX on time setting */
    timetorun = protsched_state.freq_on_time;

    /* adjust down for remaining TX on time */
    if(protsched_state.freq_rem < timetorun)
    {
        timetorun = protsched_state.freq_rem;
    }

    /* if antenna dwell is enabled, adjust down to remaining antenna dwell time*/
    if(protsched_state.ant_dwell != 0 && protsched_state.ant_dwell_rem < timetorun)
    {
        timetorun = protsched_state.ant_dwell_rem;
    }

    /* if carrier adjust is enabled, adjust down to remaining cw adjust time*/
    if(protsched_state.adjcw_time != 0 && protsched_state.adjcw_rem < timetorun)
    {
        timetorun = protsched_state.adjcw_rem;
    }

    *prot_time_ms = timetorun;

    return retval;
}

/*
  generic frequency channel search routine

  Finds the first enabled freq chan starting at the 'findstart' index
  given the list defined by 'listzero' and 'listlast'.

  Created to avoid duplicating the same loop logic all over the place
  - all state machines can use this logic - or create their own version.

  Args:
    listzero = zeroth index in the freq chan list
    listlast = last index in the freq chan list
    findstart = indext to start looking for enabled (logic will wrap!)
    *foundidx = teh indext of the next enabled freq from srchstart

  Return:
  0 - success - *foundidx is valid
  -1 - error - no enabled channels!
*/
static int generic_find_en_freq(unsigned int listzero,
                                unsigned int listlast,
                                unsigned int findstart,
                                unsigned int *foundidx)
{
    int retval = 0, tmpret = 0;
    unsigned int fnddesc = 0;
    unsigned int tmpregval = 0;
    unsigned int curridx = findstart;
    unsigned int x;

    for (x = listzero; x <= listlast; x++,curridx++)
    {
        if(curridx > listlast)
        {
            curridx = listzero;
        }

        /* set selector to current channel */
        tmpret = protcmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, curridx);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            protcmd_macops->dbg.pr_ser("%s BAD - failed to write HST_RFTC_FRQCH_SEL"
                                       " register???\r\n",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }

        /* read in the current channel's config register */
        tmpret = protcmd_macops->hostif.loc_rd_reg(HST_RFTC_FRQCH_CFG, &tmpregval);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_RFTC_FRQCH_CFG"
                                       " register???\r\n",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }

        /* break if the channel is enabled - set tmpret = 1 indicating an enabled descriptor was found*/
        if(HST_RFTC_FRQCH_CFG_IS_ENABLED(tmpregval))
        {
            fnddesc = 1;
            *foundidx = curridx;
            break;
        }
    }
    if(fnddesc == 0)
    {
        /* ERROR - no enabled channels!!! */
        retval = -1;
        macerrno = CSM_ERR_PROTSCHED_NOFRQCH;
        goto done_exit;
    }

done_exit:
    return retval;
}

/*
  generic_cfg_ant

  Generic antenna configuration routine
  ACTUALLY SWITCHES ANTENNAS IN HW DO NOT USE FOR EMULATION.

  This routine was brought in here to avoid duplicating the same
  antenna configuration logic in every state machine implementation. This
  is ok since both ETSI and FCC state machines differ in frequency use and
  not antenna switching.

  This routine obeys protsched_state_data.ant_flag | PROTSCHED_ANTFLAG_START
  and follow appropriate logic for that.

  Args
  transto - on success, the routine will transition to this state
            on error no transition is done, caller can do this.

  Returns
  0 on success
  -1 - critical error and macerrno set appropriately
*/
//protsched_state and protcmd_macops
static int generic_cfg_ant(struct protsched_sm_ops* smops, unsigned int trans_norm, unsigned int trans_exit)
{
    int retval = 0;
    int x, tmpret, fnddesc, cycflag = 0;
    unsigned int tmpregval = 0, portDef = 0;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* turn off CW - RIGHT AWAY! - we only come into this state when an antenna switch is required */

    retval = protcmd_macops->rftc.api.CarrierWave_Off(protcmd_macops);
    if(retval != 0)
    {
#ifdef PROTSCHED_VERBERRS
        protcmd_macops->dbg.pr_ser("%s - failed to turn CW off\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
    }

    /* remove pre_cmdresp_tx_task callback */
    protcmd_macops->hostif.pre_cmdresp_tx_task = 0x00000000;

    if(protsched_state.cw_flag & PROTSCHED_CWFLAG_CWON)
    {
        /* only update timer if the CW was actually on in the first place*/

        /* now update the freq off timer - this is done immediately after
        we turn off CW - so that every bit of firmware overhead counts towards
        the off time requirement */
        protcmd_macops->cpu.get_lltimer(&protsched_state.freq_off_timer);

        /* clear flag */
        protsched_state.cw_flag &= ~PROTSCHED_CWFLAG_CWON;
        /* send a carrier info packet */
        if(smops->carrier_info(protsched_state.ppktbuff, CWFLAGS_CWOFF, protsched_state.curr_freq_idx) != 0)
        {
            retval = -1;
            goto done_exit;
        }
    }

    /* find the next available "enabled" antenna descriptor - looping AT MOST once through the entire list */
    fnddesc = 0;
    for (x = FIRST_ANT_DESC; x <= LAST_ANT_DESC; x++,protsched_state.curr_ant_idx++)
    {
        if(protsched_state.curr_ant_idx > LAST_ANT_DESC) {
            protsched_state.curr_ant_idx = FIRST_ANT_DESC;
            /* set the cycle flag whenever we have gone through a complete antenna cycle - logic below checks this */
            cycflag = 1;
            /* increment the current cycle counter here - even if in continuous mode as it can be a useful diagnostic*/
            protsched_state.curr_antcycs++;
        }
        /* set selector to current antenna */
        tmpret = protcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_SEL, protsched_state.curr_ant_idx);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            protcmd_macops->dbg.pr_ser("%s BAD - failed to write HST_ANT_DESC_SEL register???\r\n",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }

        /* read in the current descriptor's config register */
        tmpret = protcmd_macops->hostif.loc_rd_reg(HST_ANT_DESC_CFG, &tmpregval);
        if(tmpret != 0)
        {
#ifdef PROTSCHED_VERBERRS
            /* this is BAD */
            protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_ANT_DESC_DWELL register???\r\n",
                                       __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            /* don't override macerrno here */
            retval = -1;
            goto done_exit;
        }
        /* break if the descriptor is enabled - set tmpret = 1 indicating an enabled descriptor was found*/
        if(HST_ANT_DESC_CFG_IS_ENABLED(tmpregval)) {
            fnddesc = 1;
            break;
        }
    }
    if(fnddesc == 0) {
        /* ERROR - no enabled descriptors!!! */
        retval = -1;
        macerrno = CSM_ERR_PROTSCHED_NODESC;
        goto done_exit;
    }

    tmpret = protcmd_macops->hostif.loc_rd_reg(HST_ANT_DESC_PORTDEF, &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_ANT_DESC_PORTDEF register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }

    /* Deprecate RX Port field by masking it out*/
    portDef = tmpregval & 0xFFFF;

    tmpret = protcmd_macops->rftc.api.SetAntenna(protcmd_macops,portDef,RFTC_SET_ANTENNA_VALIDATE_ONLY);
    if(tmpret != 0) {
        retval = -1;
        goto done_exit;
    }

#ifdef PROTSCHED_ANTDESC
    protcmd_macops->dbg.pr_ser("protsched cfg_ant: Ant switch, desc = 0x%x, phys ant = %d\r\n",
                               protsched_state.curr_ant_idx,(tmpregval&0xFFFF));
#endif //PROTSCHED_ANTDESC

    if(cycflag)
    {
        /* we need to send :
           antenna end
           cycle end
           cycle begin */

        /* if we're not in continuous mode and have met the cycle count we are done - transition EXIT */
        if((protsched_state.max_antcycs != HST_ANT_CYCLES_CYCLES_INFINITE) &&
                protsched_state.curr_antcycs >= protsched_state.max_antcycs)
        {
#ifdef PROTSCHED_EXIT_COND
            protcmd_macops->dbg.pr_ser("protsched cfg_ant: exiting finite mode at max ant cyc %d\r\n",
                                       protsched_state.curr_antcycs);
#endif //PROTSCHED_EXIT_COND
            protsched_setNewState(trans_exit);
            goto done_exit;
        }
    } //if (cygflag)

    if(protsched_state.ant_flag & PROTSCHED_ANTFLAG_START)
    {
        /* no need to send an Antenna END when we just started */
        /* clear start flag*/
        protsched_state.ant_flag &= ~(PROTSCHED_ANTFLAG_START);

        /* on the first run through antenna config state
           we set the protocol algo reset flag - because we want to cause
           the protocol to reset since the last command execution */
        protsched_state.eventflags |= PROTSCHED_EVTFLAG_PROTALGRST;
    }

    tmpret = protcmd_macops->rftc.api.SetAntenna(protcmd_macops,portDef,0);
    if(tmpret != 0) {
        retval = -1;
        goto done_exit;
    }

    // Update Physical and Logical Antenna for Inventory Packet Reporting
    protcmd_macops->rftc.rfcomm.inv_logical_antenna = protsched_state.curr_ant_idx & 0x3F;
    protcmd_macops->rftc.rfcomm.inv_physical_antenna = portDef & 0xF;//支持16通道

    /* pull in initial antenna dwell timer value for current antenna */
    tmpret = protcmd_macops->hostif.loc_rd_reg(HST_ANT_DESC_DWELL, &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_ANT_DESC_DWELL register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    protsched_state.ant_dwell = tmpregval;

    /* Pull in mac inventory count for current antenna */
    tmpret = protcmd_macops->hostif.loc_rd_reg(HST_ANT_DESC_INV_CNT, &tmpregval);
    if(tmpret != 0)
    {
#ifdef PROTSCHED_VERBERRS
        /* this is BAD */
        protcmd_macops->dbg.pr_ser("%s BAD - failed to read HST_ANT_DESC_INV_CNT register???\r\n",
                                   __FUNCTION__);
#endif //PROTSCHED_VERBERRS
        /* don't override macerrno here */
        retval = -1;
        goto done_exit;
    }
    protsched_state.max_inv_cnt = tmpregval;

    /* error check dwell time and inventory count
    - ERROR if both zero - ambiguous config */
    if(protsched_state.max_inv_cnt == 0 && protsched_state.ant_dwell == 0)
    {
        macerrno = CSM_ERR_PROTSCHED_AMBANT;
        retval = -1;
        goto done_exit;
    }

    /* everthing is good with config ... */

    /* if we're using dwell - update timer and remaining time values*/
    if(protsched_state.ant_dwell > 0)
    {
        protcmd_macops->cpu.get_lltimer(&protsched_state.ant_dwell_timer);
        protsched_state.ant_dwell_rem = protsched_state.ant_dwell;
    }

    /* transition to the state indicated by the caller*/
    protsched_setNewState(trans_norm);

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_pre_prot_cfg

  This function is called prior to executing protocol operations.

  Returns on success
  0

  Returns on error
  -1
*/
static int generic_pre_prot_cfg(void)
{
    int retval = 0;

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS

    /* check for the protocol algorythm reset event */
    if(protsched_state.eventflags & PROTSCHED_EVTFLAG_PROTALGRST)
    {
        /* on aglo reset - set the protocol's initial query target */
        protcmd_macops->proto.target = HST_QUERY_CFG_GET_TARG(protsched_state.prot_query_cfg);
#ifdef SUPPORT_29K
        protcmd_macops->proto29k.target = protcmd_macops->proto.target;
#endif
#ifdef SUPPORT_6B
        protcmd_macops->proto6b.target = protcmd_macops->proto.target;
#endif
        /* on algo reset - clear the local event flag, the flag passed to protocol */
        protsched_state.protflags |= PROTO_ALG_RESET;
    }
    else
    {
        protsched_state.protflags &= ~PROTO_ALG_RESET;
    }

    /* before we leave clear the algo reset flag */
    protsched_state.eventflags &= ~PROTSCHED_EVTFLAG_PROTALGRST;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_post_prot_cfg

  End of protocol cycle handling logic.

  Returns on success
  0

  Returns on error
  -1
*/
static int generic_post_prot_cfg(void)
{
    int retval = 0;
    int toggle_ab = 0;
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    /* if CW was turned off while protocol was running to ensure to TX time limit
    was not violated we need to send a carrier info packet here*/
    if(!(protsched_state.cw_flag & PROTSCHED_CWFLAG_CWON))
    {
        /* send a carrier info packet indicating carrier is off */
        if(protsched_state.smops.carrier_info(protsched_state.ppktbuff, CWFLAGS_CWOFF, protsched_state.curr_freq_idx) != 0)
        {
            retval = -1;
            goto done_exit;
        }
    }

    /* end of cycle handling logic */
    if(protsched_state.last_prot_stat & INVENTORY_CYCLE_END)
    {
        protsched_state.last_prot_stat = 0;

        /* increment the cycle counter - always need to do this here */
        protsched_state.curr_inv_cnt++;

        /* common A/B toggle logic */
        /* SET A/B target and Toggle if toggling enabled*/
        switch(HST_INV_CFG_GET_ALGO(protsched_state.prot_inv_cfg))
        {
        case HST_INV_CFG_ALGO_FIXED_Q:
            if(HST_INV_ALG_PARM_2_ALGO0_TOGGLE_IS_ENABLED(protsched_state.prot_parm2)) toggle_ab = 1;
            break;
        case HST_INV_CFG_ALGO_ADAPTIVE_Q_TRSH:
            if(HST_INV_ALG_PARM_2_ALGO1_TOGGLE_IS_ENABLED(protsched_state.prot_parm2)) toggle_ab = 1;
            break;
        default:
#ifdef PROTSCHED_VERBERRS
            protcmd_macops->dbg.pr_ser("Unknown protocol algo - scheduler out of sync (%s) (3)\r\n", __FUNCTION__);
#endif //PROTSCHED_VERBERRS
            retval = -1;
            macerrno = CSM_ERR_PROTSCHED_UNK_ALGO;
            goto done_exit;
        }

        if(toggle_ab) {
            protcmd_macops->proto.target ^= 0x1;
#ifdef SUPPORT_29K
            protcmd_macops->proto29k.target ^= 0x1;
#endif
#ifdef SUPPORT_6B
            protcmd_macops->proto6b.target ^= 0x1;
#endif
        }
    }
    /* non end of cycle logic */

done_exit:
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif // PROTSCHED_FUNCS
    return retval;
}

/*
  generic_wait_freqoff_exp

  Utility function to wait until the freq_off_timer has expired

  This could include logic to "do some other work" while waiting
  but it seems that the caller is usually in a better position to
  do things before calling this function.
  For now the design requires the caller to only call this when
  there is nothing left to do.

  Returns
  0 - success
  -1 - critical error and macerrno set appropriately
*/
static int generic_wait_freqoff_exp(void)
{
    /* Bug 10430 - Dynamic Wait Time Feature in freq_off_timer */
    int retval = 0;
    unsigned int diff = 0;
#ifdef PROTSCHED_FREQOFF_WAIT
    unsigned int freqoff_start_stamp;
#endif //PROTSCHED_FREQOFF_WAIT

    if(0 == protsched_state.freq_off_time) {
        /* Don't do anything, just return */
        return (retval);
    }

#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS

#ifdef PROTSCHED_FREQOFF_WAIT
    protcmd_macops->cpu.get_lltimer(&freqoff_start_stamp);
#endif //PROTSCHED_FREQOFF_WAIT

    while(1)
    {
        diff = protcmd_macops->cpu.diff_ms(protsched_state.freq_off_timer);
        /* check freq time */
        if( diff >= protsched_state.freq_off_time)
        {
#ifdef PROTSCHED_FREQTIME
            protcmd_macops->dbg.pr_ser("GEN SM: freq off exp\r\n");
#endif //PROTSCHED_FREQTIME
            /* yay - we're done */
            break;
        }
    }



#ifdef PROTSCHED_FREQOFF_WAIT
    diff = protcmd_macops->cpu.diff_ms(freqoff_start_stamp);
    protcmd_macops->dbg.pr_ser("GEN SM: freqoff wait was %d ms\r\n", diff);
#endif //PROTSCHED_FREQOFF_WAIT
#ifdef PROTSCHED_FUNCS
    protcmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //PROTSCHED_FUNCS
    return retval;
}

/* EOF */
