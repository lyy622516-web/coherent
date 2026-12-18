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

/* command scheduler functions - see each for more detail*/
extern int maccmd_scheduler(struct macops* themacops, int init_flag);
extern int protocol_scheduler(struct macops* themacops, int init_flag);

/* hold the last command that was executed - allows for special
   processing - especially with oem configuration related stuff */
static unsigned int g_last_cmd = CMD_NONE;

/* fast access table assigned command scheduler to command types
   NOTE - The order of the entries in this table MUST be kept
   in sync with the actual command values! - otherwise the table will break!*/
static struct exec_sched_ent cmd_sched_table[NUM_CMDS] =
{
    /* command              scheduler function */
    {CMD_NONE,                maccmd_scheduler },
    {CMD_NV_MEM_UPDATE,       maccmd_scheduler },
    {CMD_WROEM,               maccmd_scheduler },
    {CMD_RDOEM,               maccmd_scheduler },
    {CMD_ENGTEST,             maccmd_scheduler },
    {CMD_MBPRDREG,            maccmd_scheduler },
    {CMD_MBPWRREG,            maccmd_scheduler },
    {CMD_FIRMWARE_UPDATE,     maccmd_scheduler },
    {CMD_DEPTH_TEST,          maccmd_scheduler },
    {CMD_POWER_CAL,           maccmd_scheduler },
    {CMD_RESERVED_0A,         maccmd_scheduler },
    {CMD_RESERVED_0B,         maccmd_scheduler },
    {CMD_RDGPIO,              maccmd_scheduler },
    {CMD_WRGPIO,              maccmd_scheduler },
    {CMD_CFGGPIO,             maccmd_scheduler },
    {CMD_18K6CINV,            protocol_scheduler },
    {CMD_18K6CREAD,           protocol_scheduler },
    {CMD_18K6CWRITE,          protocol_scheduler },
    {CMD_18K6CLOCK,           protocol_scheduler },
    {CMD_18K6CKILL,           protocol_scheduler },
    {CMD_SETPWRMGMTCFG,       maccmd_scheduler },
    {CMD_CLRERR,              maccmd_scheduler },
    {CMD_RESERVED_16,         maccmd_scheduler },
    {CMD_CWON,                maccmd_scheduler },
    {CMD_CWOFF,               maccmd_scheduler },
    {CMD_UPDATELINKPROFILE,   maccmd_scheduler },
    {CMD_RESERVED_1A,         maccmd_scheduler },
    {CMD_CALIBRATE_GG,        maccmd_scheduler },
    {CMD_LPROF_RDXCVRREG,     maccmd_scheduler },
    {CMD_LPROF_WRXCVRREG,     maccmd_scheduler },
    {CMD_18K6CBLOCKERASE,     protocol_scheduler },
    {CMD_18K6CBLOCKWRITE,     protocol_scheduler },
    {CMD_POP_SPURWATABLE,     maccmd_scheduler },
    {CMD_UPDATESENSORCOEFF,   maccmd_scheduler },
    {CMD_RESERVED_22,         maccmd_scheduler },
    {CMD_RESERVED_23,         protocol_scheduler },
    {CMD_RESERVED_24,         maccmd_scheduler },
    {CMD_OEM_STRING_READ,     maccmd_scheduler },
    {CMD_OEM_STRING_WRITE,    maccmd_scheduler },
    {CMD_SET_FREQUENCY,       maccmd_scheduler },
    {CMD_FLUSH_OEM,           maccmd_scheduler },
    {CMD_KEY_GEN,             maccmd_scheduler },
    {CMD_FORMAT_OEM,          maccmd_scheduler },
    {CMD_RESERVED_2B,         maccmd_scheduler },
    {CMD_RESERVED_2C,         maccmd_scheduler },
    {CMD_RESERVED_2D,         maccmd_scheduler },
    {CMD_18K6C_MEAS,          protocol_scheduler},
    {CMD_18K6C_START_TLOGGER, protocol_scheduler},
    {CMD_18K6C_STOP_TLOGGER,  protocol_scheduler},
    {CMD_18K6C_READMEM,       protocol_scheduler},
    {CMD_18K6C_WRITEMEM,      protocol_scheduler},
    {CMD_18K6C_REDREG,        protocol_scheduler},
    {CMD_18K6C_LOADREGS,      protocol_scheduler},
    {CMD_18K6C_LEDCTRL,       protocol_scheduler},
    {CMD_18K6C_STATECHECK,    protocol_scheduler},
#ifdef SUPPORT_29K
    {CMD_29KINV,              protocol_scheduler},
    {CMD_29KREAD,             protocol_scheduler},
    {CMD_29KWRITE,            protocol_scheduler},
    {CMD_29KLOCK,             protocol_scheduler},
    {CMD_29KKILL,             protocol_scheduler},
    {CMD_29KERASE,            protocol_scheduler},
#endif
    {CMD_RESERVED_3D,         protocol_scheduler},
    {CMD_RESERVED_3E,         protocol_scheduler},
    {CMD_RESERVED_3F,         protocol_scheduler},
    {CMD_RESERVED_40,         protocol_scheduler},
    {CMD_RESERVED_41,         protocol_scheduler},
    {CMD_RESERVED_42,         protocol_scheduler},
    {CMD_RESERVED_43,         protocol_scheduler},
    {CMD_RESERVED_44,         protocol_scheduler},
#ifdef SUPPORT_29K
    {CMD_29K_LEDCTRL,         protocol_scheduler},
    {CMD_RESERVED_46,         protocol_scheduler},
    {CMD_RESERVED_47,         protocol_scheduler},
    {CMD_RESERVED_48,         protocol_scheduler},
    {CMD_RESERVED_49,         protocol_scheduler},
    {CMD_RESERVED_4A,         protocol_scheduler},
    {CMD_RESERVED_4B,         protocol_scheduler},
    {CMD_RESERVED_4C,         protocol_scheduler},
    {CMD_RESERVED_4D,         protocol_scheduler},
#endif
    {CMD_RESERVED_4E,          protocol_scheduler},
    {CMD_RESERVED_4F,         protocol_scheduler},
    {CMD_RESERVED_50,         protocol_scheduler},
    {CMD_RESERVED_51,         protocol_scheduler},
    {CMD_RESERVED_52,         protocol_scheduler},
    {CMD_RESERVED_53,         protocol_scheduler},
    {CMD_RESERVED_54,         protocol_scheduler},
    {CMD_RESERVED_55,         protocol_scheduler},
    {CMD_RESERVED_56,         protocol_scheduler},
#ifdef SUPPORT_6B
    {CMD_6BINV,               protocol_scheduler},
    {CMD_6BREAD,              protocol_scheduler},
    {CMD_6BWRITE,             protocol_scheduler},
    {CMD_6BLOCK,              protocol_scheduler},
    {CMD_6BQUERYLOCK,         protocol_scheduler},
#endif
};

/* pointer for all functions in this module to use */
static struct macops* execmacops;

/* function prototypes for this module */
static int pre_exec_proc(unsigned int cmd);
static int post_exec_proc(unsigned int cmd);

/*
  csm_exec_state

  Description:
  The mac state machines EXEC state logic

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
 */
int csm_exec_state(struct macops* themacops, int init_flag)
{
    int retval = 0;
    int tmpret = 0;
    unsigned int loc_pwr_mode_reg = 0;

    static unsigned int loc_hst_cmd_reg  = 0;
    static int exec_state_step = 0;
    static int scheduler_init_flag = 0;

    if (init_flag == 1) {
        exec_state_step = 0;
        scheduler_init_flag = 1;
    }

    //printf("exec_state_step %d\r\n", exec_state_step);

    switch (exec_state_step) {
    case 0:
        /* set the modules macops ptr */
        execmacops = themacops;
#ifdef CSMDBG_EXECSTATE
        execmacops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
        /* read the current host command register */
        tmpret = execmacops->hostif.loc_rd_reg(HST_CMD, &loc_hst_cmd_reg);
        if(tmpret != 0)
        {
            /* this is BAD */
            retval = -1;
            goto done_exit;
        }

        /* first, do some pre command exec logic - let's the host know we started */
        tmpret = pre_exec_proc(loc_hst_cmd_reg);
        switch(tmpret)
        {
        case -1: /* crit error */
            retval = -1;
            /* don't override macerrno */
            goto done_exit;

        case -2:
        case -3:
            /* cancel and abort, skip around command handling without setting error*/
            goto done_exit;
            /* Unreachable break follows. Its presence generates a compiler warning. Commented out so we know its absence is deliberate */
            //break;
        }

        /* bounds check command! */
        if (loc_hst_cmd_reg >= NUM_CMDS)
        {
            /* invalid command - ignore it, set macerrno, but ths is not a critical error */
            /* don't return here - we want post_exec_proc to run*/
            macerrno = CSM_ERR_UNKNOWNCMD;
        }
        else
        {

            /* special work to be done before command is executed ..*/
            if(g_last_cmd == CMD_WROEM &&
                    loc_hst_cmd_reg != CMD_WROEM)
            {
                /* if the last command was CMD_WROEM and the current command
                	 is anything but CMD_WROEM - then we have the oemcfg module
                	 flush any pending write data */
                execmacops->oemcfg.flush();
            }
            /* update the last command value */
            g_last_cmd = loc_hst_cmd_reg;

            if(execmacops->hostif.loc_rd_reg(HST_PWRMGMT_STATUS, &loc_pwr_mode_reg) != 0)
            {
                /* BAD */
                retval = -1;
                goto done_exit;
            }

            /* This if statement prevents any gen2 operations when a critical failure has
            occurred during system init in main. All non-gen2 operations are permitted, so
            the cause of the system init can be determined and hopefully cleared.*/
            if(execmacops->criticalInitError == 1)
            {
                switch(loc_hst_cmd_reg)
                {
                case CMD_18K6CINV:
                case CMD_18K6CREAD:
                case CMD_18K6CWRITE:
                case CMD_18K6CLOCK:
                case CMD_18K6CKILL:
                case CMD_18K6CBLOCKERASE:
                case CMD_18K6CBLOCKWRITE:
                    execmacops->dbg.pr_ser("Command 0x%x not supported in EXEC state during critical error condition\r\n",
                                           loc_hst_cmd_reg);
                    macerrno = CSM_ERR_INVALID_CMD_WHILE_IN_CRIT_ERROR;
                    goto done_exit;
                default:
                    /* Permit all but Gen2 commands */
                    break;
                }
            }

            /* certain commands cause the power management mode to change */
            if(loc_pwr_mode_reg != HST_PWRMGMT_MODE_NORMAL)
            {
                switch(loc_hst_cmd_reg)
                {
                case CMD_NONE:
                case CMD_WROEM:
                case CMD_RDOEM:
                case CMD_SETPWRMGMTCFG:
                case CMD_CLRERR:
                    /* ok to leave in lower power state for these */
                    break;
                default:
#ifdef CSMDBG_PWRMGMT_DBG
                    execmacops->dbg.pr_ser("%s Force HST_PWRMGMT_MODE_NORMAL based on Command [0x%x]\r\n",
                                           __FUNCTION__, loc_hst_cmd_reg);
#endif //CSMDBG_PWRMGMT_DBG							
                    /* by default we pull back up into normal, full powered state */
                    if(execmacops->csm.setPwrMgmtMode(HST_PWRMGMT_MODE_NORMAL) != 0)
                    {
                        /* BAD */
                        retval = -1;
                        goto done_exit;
                    }
                    break;
                }
            }
        }
        exec_state_step = 1;
        break;
    case 1:
        /* command within bounds - use the table to all appropriate scheduler
        which will ensure the command is handled - the scheduler is required to
        return an appropriate status for the CSM */
        tmpret = cmd_sched_table[loc_hst_cmd_reg].scheduler(execmacops, scheduler_init_flag);
        scheduler_init_flag = 0;
        if(tmpret != 0)
        {
            if (tmpret != 1) {
                execmacops->dbg.pr_ser("ERROR: MAC Command [Cmd:0x%x MacError:0x%x Return:%d]\r\n",
                                       loc_hst_cmd_reg,macerrno,tmpret);
                execmacops->dbg.pr_ser("       Diagnostics [0x%x,0x%x,0x%x] [%d,%d,%d]\r\n\r\n",
                                       macerrdiag[0],macerrdiag[1],macerrdiag[2],
                                       macerrdiag[0],macerrdiag[1],macerrdiag[2]);
            }

            exec_state_step = 2;
        }
        break;
    case 2:
    default:
done_exit:
        /* REQUIRED - call the common post command execution clearup logic no matter what */
        tmpret = post_exec_proc(loc_hst_cmd_reg);
        if(tmpret != 0)
        {
            execmacops->dbg.pr_ser("%s BAD - failed post exec cleanup\r\n",
                                   __FUNCTION__);
            /* don't touch macerrno! */
            retval = -1;
        }
#ifdef CSMDBG_EXECSTATE
        execmacops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
        loc_hst_cmd_reg = 0;
        exec_state_step = 0;
        break;
    }

    return retval;
}


/*
  pre_exec_proc

  Description:
  Performs PRE command execution processing logic

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
  -2 a cancel was received from the host interface
     no macerrno set - not a critical error
  -3 and abort was received.
 */
static int pre_exec_proc(unsigned int cmd)
{
    int retval = 0;
    int tmpret = 0;
	uint16_t txlen;
	
    static struct hostpkt_cmd_beg cmdbegin;

    execmacops->cpu.get_msctr(&execmacops->macCommandStartTimeMs);
    //printf("execmacops->macCommandStartTimeMs%d\r\n",execmacops->macCommandStartTimeMs);
    /* whenever we send the command begin packet, it is the start of a new command, so clear
    the host tx saturate detector, so end packet reporting of saturate conditions are
    on a per command basis
    */
    execmacops->hostif.setTxSaturate(TX_SATURATE_CLEAR);

    /* build and transmit the Command Begin Packet*/
    cmdbegin.cmn.pkt_ver = RFID_PACKET_VER_COMMAND_BEGIN;
    /* need to adjust flags properly - according to a whole variety of factors*/
    cmdbegin.cmn.flags = 0;
    if(cmd == CMD_18K6CINV)
    {
        unsigned int tmpreg;
        rssiFilterConfig_t rssiFilterConfig;
        rssiFilterThreshold_t rssiFilterThreshold;
        tmpret |= execmacops->hostif.loc_rd_reg(HST_ANT_CYCLES, &tmpreg);
        tmpret |= execmacops->hostif.loc_rd_reg(HST_INV_RSSI_FILTERING_CONFIG, &execmacops->rssiFilterConfig.raw);
        tmpret |= execmacops->hostif.loc_rd_reg(HST_INV_RSSI_FILTERING_THRESHOLD, &execmacops->rssiFilterThreshold.raw);
        execmacops->rssiFilterCount = 0;

        if(tmpret != 0)
        {
            retval = -1;
            goto done_exit;
        }

        rssiFilterConfig = execmacops->rssiFilterConfig;
        rssiFilterThreshold = execmacops->rssiFilterThreshold;

        // Validate RSSI Filtering Configuration and thresholds
        if ((rssiFilterConfig.fld.type > 2) ||
                ((rssiFilterConfig.fld.option == 3) && (rssiFilterThreshold.fld.threshold_1 > rssiFilterThreshold.fld.threshold_2)) ||
                ((rssiFilterConfig.fld.option == 4) && (rssiFilterThreshold.fld.threshold_1 > rssiFilterThreshold.fld.threshold_2)) ||
                (rssiFilterConfig.fld.option > 4))
        {
            macerrno = HOSTIF_ERR_INVALID_RSSI_FILTERING;
            retval = -1;
            goto done_exit;
        }

#ifndef RFTC_PER_TAG_RSSI
//        if (execmacops->rssiFilterConfig.fld.configuration > 0)
//        {
//            macerrno = HOSTIF_ERR_INVALID_RSSI_FILTERING;
//            retval = -1;
//            goto done_exit;
//        }
#endif

        //rftc_rssi_init(execmacops);

        if(tmpreg == HST_ANT_CYCLES_CYCLES_INFINITE)
        {
            cmdbegin.cmn.flags |= 0x1;
        }
    }

    cmdbegin.cmn.pkt_type = RFID_PACKET_TYPE_COMMAND_BEGIN;
    cmdbegin.cmn.pkt_len  = RFID_PACKET_LEN_COMMAND_BEGIN;
    cmdbegin.cmn.res0 = 0;
    cmdbegin.command  = cmd;
    execmacops->cpu.get_msctr(&cmdbegin.ms_ctr);

    //begin packet
    if((hostcmd_hstcmd_exec)||(hostcmd_hstcmd_write))
        goto done_exit;

	txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_BEGIN);
    hostcmd_ctrl_inpacket(PACKET_TYPE_BEGIN,FM_OK,(uint8_t*)&cmdbegin, txlen);
	
    tmpret = HOSTIF_IO_OK;
    switch(tmpret)
    {
    case HOSTIF_IO_OK:
        /* good - nothing to do*/
        break;

    case HOSTIF_IO_CANCEL:
        /* we return error to caller - but no need to set macerrno */
        retval = -2;
        break;

    case HOSTIF_IO_ABORT:
        /* we return error to caller - but no need to set macerrno */
        retval = -3;
        break;

    /* all of these are considered "critical" in the context of pre-exec
    processing ..so we return -1 - caller can do as it wishes */
    case HOSTIF_IO_NOTXBUFFS:
    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_CRITERR:
    default:
        /* pass these all on to caller - don't touch macerrno */
        /* this is BAD! */
        retval = -1;
        macerrno = CSM_ERR_PREEXECPROC;
        goto done_exit;
    }

done_exit:
    return retval;
}

/*
  post_exec_proc

  Description:
  Performs post command execution processing logic

  - send final common response packet with more=0
  - flush the host interface
  - reset the HST_CMD register

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
 */
static int post_exec_proc(unsigned int cmd)
{
    int retval = 0;
    static struct hostpkt_cmd_end cmdend;
    int hostif_txsaturate = 0;
    unsigned int timestamp;
    unsigned int autoLowPowerCmdMask = 0;
    unsigned int autoLowPowerCmd = 0;
	  uint16_t txlen;
	
    /* if there is an abort condition set, we skip any TXs - and get out asap */
    if(execmacops->hostif.llif.isABORT())
    {
        goto done_proc;
    }

    /* whenever we send the command end packet, it is the end of a new command, so get
    the host tx saturate detector and report saturate conditions in the end packet flag word */
    hostif_txsaturate = execmacops->hostif.getTxSaturate();

    /* build and transmit the Command End Packet */
    cmdend.cmn.pkt_ver = RFID_PACKET_VER_COMMAND_END;
    cmdend.cmn.flags = 0;
    if (TX_SATURATE_CLEAR != hostif_txsaturate)
    {
        cmdend.cmn.flags |= HOSTIF_TX_SATURATE_FLAG;
    }
    cmdend.cmn.pkt_type = RFID_PACKET_TYPE_COMMAND_END;
    cmdend.cmn.pkt_len = RFID_PACKET_LEN_COMMAND_END;
    cmdend.cmn.res0 = 0;
    execmacops->cpu.get_msctr(&cmdend.ms_ctr);
    if ((protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY) &&
        protsched_state.inventory_fault)
        macerrno = protsched_state.inventory_fault;
    cmdend.status = macerrno;

//    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_END);
    /* note that setting HOSTTX_BLOCK is of critical importance here as it
    will cause the underlying TX functoin to transmit ALL buffers and then
    finally transmit the buffer we are passing in */

    //end packet
	txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_BEGIN);

    if(hostcmd_hstcmd_exec)
    {
        hostcmd_hstcmd_exec = 0;
    }
    else if(hostcmd_hstcmd_write)
    {
		hostcmd_ctrl_inpacket(PACKET_TYPE_DATA,FM_OK,(uint8_t*)&cmdend, txlen);
        hostcmd_hstcmd_write = 0;
    }
    else
    {
        uint8_t status = ((protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY) &&
                          protsched_state.inventory_fault) ? FM_DEVDEFINE_FAIL : FM_OK;
        hostcmd_ctrl_inpacket(PACKET_TYPE_END,status,(uint8_t*)&cmdend, txlen);
    }

done_proc:
    /* 正常结束、CANCEL 和 ABORT 均清除本次自动开场状态。 */
    hostcmd_tagflag_query = 0;
    if (protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY)
    {
        if (protsched_state.inventory_fault)
            protsched_state.inventory_status |= INV_STATUS_FAULT;
        protsched_state.freq_flag &= ~(PROTSCHED_FREQFLAG_AUTO_INVENTORY |
                                      PROTSCHED_FREQFLAG_CONTINUOUSTX);
        protsched_state.cw_flag &= ~PROTSCHED_CWFLAG_CWON;
        protsched_state.curr_inv_cnt = 0;
        protsched_state.last_prot_stat = 0;
    }
    /* reset host command register */
    execmacops->hostif.loc_wr_reg(HST_CMD, CMD_NONE);

    /* clear the wait state transition table copy of HST_CMD */
    execmacops->csm.waitstate_clrsavreg(HST_CMD);

    /* now - transition to WAIT state */
    execmacops->csm.state = MACSTATE_WAIT;

//done_exit:
    // Write Last Mac Command Duration
    // Only support mod 2^32 ms (~50 days)
    execmacops->cpu.get_msctr(&timestamp);
    timestamp = timestamp - execmacops->macCommandStartTimeMs;
    execmacops->hostif.loc_wr_reg(MAC_LAST_COMMAND_DURATION, timestamp);
    if(cmd == CMD_18K6CINV)
    {
        execmacops->hostif.loc_wr_reg(HST_INV_STATS_DURATION, timestamp);
    }

    /* make sure we clear abort - very important! */
    if(execmacops->hostif.llif.isABORT())
    {
        execmacops->hostif.llif.clrABORT();
    }

    // Prior to exiting the current command, enter into low power mode for certain commands based on OEM Config
    if (cmd >= 0x40)
    {
        autoLowPowerCmdMask = execmacops->csm.auto_low_power_cmd_2;
        autoLowPowerCmd = cmd - 0x40;
    }
    else if (cmd >= 0x20)
    {
        autoLowPowerCmdMask = execmacops->csm.auto_low_power_cmd_1;
        autoLowPowerCmd = cmd - 0x20;
    }
    else
    {
        autoLowPowerCmdMask = execmacops->csm.auto_low_power_cmd_0;
        autoLowPowerCmd = cmd;
    }

    if (autoLowPowerCmdMask & (1 << autoLowPowerCmd))
    {
        retval |= execmacops->csm.setPwrMgmtMode(HST_PWRMGMT_MODE_LOWPOWER_STANDBY);
    }

    return retval;
}

