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

/* command handler for fail state */
static int csm_fail_handle_cmd(unsigned int cmd);
static unsigned int last_hst_cmd = CMD_NONE;
static struct macops* fail_macops = 0;

/* pre and post command exec processing funcs */
static int fail_pre_exec_proc(void);
static int fail_post_exec_proc(void);

/*
  csm_fail_state

  Description:
  The mac state machines FAIL state logic

  In many ways this is a mini-version of both wait and exec states but to only
  error related commands and logic.

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
 */
int csm_fail_state(struct macops* themacops)
{
    int retval = 0, tmpret = 0;
    unsigned int curr_hst_cmd = 0;
    fail_macops = themacops;

    /* link manager loop - ensure connection maintained */
    tmpret = HOSTIF_IO_CONNERR; /* prime rxret value for loop entry*/
    while(tmpret != HOSTIF_IO_OK)
    {
        /* need to run the host interface link manager out here to ensure
        the link is properly maintained so that the host can still read registers
        and use commands to gather diagnostics and/or clear the error condition.*/
        tmpret = fail_macops->hostif.linkmgr();
        switch(tmpret)
        {
        case HOSTIF_IO_CRITERR:
            /* indicate error to caller - don't touch macerrno! */
            retval = -1;
            goto done_exit;
        }
        /* check for extraneous CANCEL state */
        if(fail_macops->hostif.llif.isCANCEL())
        {
            fail_macops->hostif.llif.clrCANCEL();
        }
        else if(fail_macops->hostif.llif.isABORT())
        {
            fail_macops->hostif.llif.clrABORT();
        }
    }

    /* at this point we know we're connected - ask the host interface module to process host register requests*/
    tmpret = fail_macops->hostif.proc_host_reg_req();
    switch(tmpret)
    {
    case HOSTIF_IO_CANCEL:
        fail_macops->hostif.llif.clrCANCEL();
        break;

    case HOSTIF_IO_ABORT:
        if(fail_macops->hostif.llif.isABORT())
        {
            fail_macops->hostif.llif.clrABORT();
        }
        break;

    case HOSTIF_IO_CRITERR:
        retval = -1;
        goto done_exit;

    case HOSTIF_IO_CONNERR:
        /* this is ok - this function will be called again by the outside scheduling loop
           and link management will take over to restore connection */
        break; //HOSTIF_IO_CRITERR

    case HOSTIF_IO_REGWR:
        /* a register was written - need to check the HST_CMD register and handle certain commands in FAIL state.*/
        tmpret = fail_macops->hostif.loc_rd_reg(HST_CMD, &curr_hst_cmd);
        if(tmpret != HOSTIF_IO_OK)
        {
            /* BAD - return error to caller, don't modify macerrno*/
            retval = -1;
            goto done_exit;
        }
        /* ok - now that we have the command - handle it - here and now */
        if(curr_hst_cmd != last_hst_cmd)
        {
            last_hst_cmd = curr_hst_cmd;
            tmpret = csm_fail_handle_cmd(curr_hst_cmd);
            if(tmpret != 0)
            {
                /* BAD - return error to caller, don't modify macerrno */
                retval = -1;
                goto done_exit;
            }
        }
        break; //HOSTIF_IO_REGWR
    }

    /* note that its OK to get here without transitioning to another state, we
    return to the outer state machine loop ..and will get called again in the
    future */
done_exit:
    return retval;
}

/*
  csm_fail_handle_cmd

  Description:
  Command handler for FAIL state - performs all required packet transactions
  for the commands handled here
*/
static int csm_fail_handle_cmd(unsigned int cmd)
{
    int retval = 0, tmpret = 0;
    int trans2wait = 0;

    tmpret = fail_pre_exec_proc();
    switch(tmpret)
    {
    case -1: /* crit error */
        retval = -1;
        /* don't override macerrno */
        goto done_exit;

    case -2:
    case -3:
        goto done_exit;
    }

    switch(cmd)
    {
    /* yup - CLRERR is the only command we currently handle in FAIL state */
    case CMD_CLRERR:
        macerrno = 0;
        trans2wait = 1;
        break;

    default:
        retval = -1;
        goto done_exit;
    }

done_exit:
    /* REQUIRED - call the common post command execution clearup logic no matter what */
    tmpret = fail_post_exec_proc();
    if(tmpret != 0)
    {
        retval = -1;
    }

    /* note that we transition to wait state if and only if all is successful
       and logic above indicated we should*/
    if(trans2wait && retval == 0)
    {
        fail_macops->csm.state = MACSTATE_WAIT;
    }

    return retval;
}

/*
  fail_pre_exec_proc

  Description:
  Performs PRE command execution processing logic

  - send initial common response packet with more=1

  Returns on success:
  0

  Returns on failure:
  -1 critical error and macerrno set appropriately
  -2 if cancel received from host interface
  -3 if abort received
 */
static int fail_pre_exec_proc(void)
{
    int retval = 0;
    int tmpret = 0;
    unsigned int txlen = 0;
    static struct hostif_txflags txflags;
    static struct hostpkt_cmd_beg cmdbegin;

    /* build and transmit the Command Begin Packet*/
    cmdbegin.cmn.pkt_ver = RFID_PACKET_VER_COMMAND_BEGIN;
    cmdbegin.cmn.flags = 0;
    cmdbegin.cmn.pkt_type = RFID_PACKET_TYPE_COMMAND_BEGIN;
    cmdbegin.cmn.pkt_len = RFID_PACKET_LEN_COMMAND_BEGIN;
    cmdbegin.cmn.res0 = 0;
    fail_macops->hostif.loc_rd_reg(HST_CMD, &cmdbegin.command);
    fail_macops->cpu.get_msctr(&cmdbegin.ms_ctr);

    txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_BEGIN);

    txflags.flags = HOSTTX_NONE;
    tmpret = fail_macops->hostif.tx((unsigned char*)&cmdbegin, &txlen, &txflags);
    switch(tmpret)
    {
    case HOSTIF_IO_OK:
        /* good - nothing to do*/
        break;

    case HOSTIF_IO_CANCEL:
        retval = -2; /* no big deal */
        break;

    case HOSTIF_IO_ABORT:
        retval = -3; /* no big deal */
        break;

    /* none of these are expected at this point in the command execution process */
    case HOSTIF_IO_NOTXBUFFS:
    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_CRITERR:
    default:
        /* this is BAD! */
        retval = -1;
        macerrno = CSM_ERR_PREEXECPROC;
        goto done_exit;
    }

done_exit:
    return retval;
}

/*
  fail_post_exec_proc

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
static int fail_post_exec_proc(void)
{
    int retval = 0;
    int tmpret = 0;
    static struct hostpkt_cmd_end cmdend;
	uint16_t txlen;
	
    /* if there is an abort condition set, we
       skip any TXs - and get out asap*/
    if(fail_macops->hostif.llif.isABORT())
    {
        goto done_proc;
    }

    /* build and transmit the Command End Packet */
    cmdend.cmn.pkt_ver = RFID_PACKET_VER_COMMAND_END;
    cmdend.cmn.flags = 0;
    cmdend.cmn.pkt_type = RFID_PACKET_TYPE_COMMAND_END;
    cmdend.cmn.pkt_len = RFID_PACKET_LEN_COMMAND_END;
    cmdend.cmn.res0 = 0;
    fail_macops->cpu.get_msctr(&cmdend.ms_ctr);
    cmdend.status = macerrno;

	txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_END);
    hostcmd_ctrl_inpacket(PACKET_TYPE_ERROR,FM_DEVDEFINE_FAIL,(uint8_t*)&cmdend, txlen);
	
    tmpret = HOSTIF_IO_OK;

    switch(tmpret)
    {
    case HOSTIF_IO_NOTXBUFFS:
    case HOSTIF_IO_CANCEL:
    case HOSTIF_IO_ABORT:
    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_OK:
        /* these are not considered critical error conditions here
           ...just disturbances in the force Luke.*/
        break;

    case HOSTIF_IO_CRITERR:
    default:
        /* this is BAD! */
        retval = -1;
        macerrno = CSM_ERR_POSTEXECPROC;
        goto done_exit;
    }

done_proc:
    /* reset host command register */
    fail_macops->hostif.loc_wr_reg(HST_CMD, CMD_NONE);

    /* clear the copy - this allows us to handle another of the same command*/
    last_hst_cmd = CMD_NONE;

done_exit:
    /* finally, ask the host interface to flush all buffers to host*/
    tmpret = fail_macops->hostif.flush();
    switch(tmpret)
    {
    case HOSTIF_IO_NOTXBUFFS:
    case HOSTIF_IO_CANCEL:
    case HOSTIF_IO_ABORT:
    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_OK:
        /* these are not considered critical error conditions in this logic */
        break;

    case HOSTIF_IO_CRITERR:
    default:
        /* this is BAD! */
        retval = -1;
        macerrno = CSM_ERR_POSTEXECPROC;
    }
    /* make sure we clear abort - very important! */
    if(fail_macops->hostif.llif.isABORT())
    {
        fail_macops->hostif.llif.clrABORT();
    }
    return retval;
}

