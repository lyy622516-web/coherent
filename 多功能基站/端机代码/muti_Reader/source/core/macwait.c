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

/* the state transition table for WAIT state
  Note that the entries must be organized in priority order
  highest priority at the start. The state transition will occur
  on the first diff of regprevval */
static struct state_trans_ent waitstate_trans_table[] =
{
    /* regaddr   regprevval         nextstate */
    {HST_CMD,    CMD_INVALIDVAL,    MACSTATE_EXEC}
};
/* transition table length */
const unsigned int waitstate_trans_table_len = sizeof(waitstate_trans_table) / sizeof(struct state_trans_ent);

/*
  csm_wait_state

  Description:
  The mac state machines WAIT state logic

  This function performs appropriate actions while the MAC
  is in the WAIT state.
  This generally means the MAC FW is waiting for a command or related data I/O
  from the host

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
 */
int csm_wait_state(struct macops* themacops)
{
    int retval;
    int rxret;
    int x;
    unsigned int tmp;
    int rdret;
#ifdef HOSTIF_REG_TIMING
    unsigned int reg_start = 0, reg_end = 0;
#endif /* HOSTIF_REG_TIMING */

    retval = 0;
    rxret = 0;
    x = 0;
    tmp = 0;
    rdret = 0;

    /* link manager loop - ensure connection maintained */
    rxret = HOSTIF_IO_CONNERR; /* prime rxret value for loop entry*/
    while(rxret != HOSTIF_IO_OK)
    {
        /* need to run the host interface link manager out here to ensure
        the link is properly maintained before waiting for a host transactions to come in.*/
        rxret = themacops->hostif.linkmgr();
        switch(rxret)
        {
        case HOSTIF_IO_CRITERR:
            /* indicate error to caller - don't touch macerrno! */
            retval = -1;
            goto done_exit;
        }
        /* check for extraneous CANCEL state */
        if(themacops->hostif.llif.isCANCEL())
        {
            /* weird - we don't generally expect to get these here */
            themacops->hostif.llif.clrCANCEL();
        }
        else if(themacops->hostif.llif.isABORT())
        {
            /* weird - we don't generally expect to get these here */
            themacops->hostif.llif.clrABORT();
        }
    }

    /* Now, we know we're connected - ask the host interface module
    to process host register requests*/
#ifdef HOSTIF_REG_TIMING
    themacops->cpu.get_lltimer(&reg_start);
#endif // HOSTIF_REG_TIMING
    rxret = themacops->hostif.proc_host_reg_req();
#ifdef HOSTIF_REG_TIMING
    themacops->cpu.get_lltimer(&reg_end);
#endif // HOSTIF_REG_TIMING
    switch(rxret)
    {
    case HOSTIF_IO_CANCEL:
        /* Bug 10423 - Do not clear cancel state until host command is checked further down execution path  */
        themacops->hostif.llif.clrCANCEL();
        break;

    case HOSTIF_IO_ABORT:
        if(themacops->hostif.llif.isABORT()) {
            themacops->hostif.llif.clrABORT();
        }
        break;

    case HOSTIF_IO_CRITERR:
        /* error occurred, return error indicator to caller
        * but don't modify macerrno - it has been set below*/
        retval = -1;
        goto done_exit;

    case HOSTIF_IO_CONNERR:
        /* this is ok - this function will be called again by the outside scheduling loop
        and link management will take over to restore connection*/
        /* TODO - add diagnostics here */
        break; //HOSTIF_IO_CRITERR

    case HOSTIF_IO_REGWR:
        /* now - check the registers that cause a state transition from
        WAIT -> something_else against previous state of these registers
        Transition on first diff as the table is organized in priority order */
        for ( x = 0; x < waitstate_trans_table_len; x++)
        {
            rdret = themacops->hostif.loc_rd_reg(waitstate_trans_table[x].regaddr, &tmp);
            if(rdret != 0)
            {
                /* BAD - return error to caller, don't modify macerrno*/
                retval = -1;
                goto done_exit;
            }
            if (tmp != waitstate_trans_table[x].regprevval)
            {
                /* a change occurred - update the regprevval to the current value
                and transition states */
                waitstate_trans_table[x].regprevval = tmp;
                themacops->csm.state = waitstate_trans_table[x].nextstate;
                /* break out of loop */
                break;
            }
        }
        break; //HOSTIF_IO_REGWR
    }

    /* note that its OK to get here without transitioning to another state, we
    return to the outer state machine loop ..and will get called again in the future */
done_exit:
    return retval;
}

/*
  waitstate_clrsavreg
  Description:
  Clears the saved value for the specified register in the internal
  wait state handler data structures
  This avoids falsly detecting a register change

  Returns : nothing
*/
void waitstate_clrsavreg(unsigned short regaddr)
{
    unsigned int x = 0;
    for ( x = 0; x < waitstate_trans_table_len; x++)
    {
        if (regaddr == waitstate_trans_table[x].regaddr)
        {
            waitstate_trans_table[x].regprevval = CMD_INVALIDVAL;
            break;
        }
    }
}
