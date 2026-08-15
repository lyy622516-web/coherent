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

/* LOCAL functions */

/* EXTERNAL function - but still only part of CSM - and hence not in the header*/
/* implemented in macwait.c */
extern int csm_wait_state(struct macops* themacops);
extern void waitstate_clrsavreg(unsigned short regaddr);
/* implemented in macexec.c */
extern int csm_exec_state(struct macops* themacops, int init_flag);
/* implemented in macfail.c */
extern int csm_fail_state(struct macops* themacops);
/* implemented in protocol_scheduler.c */
extern int protsched_init(struct macops* themacops);

/* this pointer is used by CSM's csm_xxxx fuctions - it is initialized
   by csm_init - again a reasonable amount of flexibility for future*/
struct macops* csm_macops;

/* The main power management routine */
static int  csm_setPwrMgmtMode(unsigned int mode);

/* The Mac Error Diagnostics Code Function */
static int csm_SetMacErrorDiags(unsigned int code0, unsigned int code1, unsigned int code2);

void csm_loop(void)
{
    int tmpret = 0;
    uint32_t loop_cycle = TASK_TIMER_START;

    static int csm_init_flag = 1;

#if WATCH_DOG_EN==1
    if(watch_dog_flag)
        csm_macops->cpu.reset_watchdog();
#endif
    /* now run individual state handlers */
    switch(csm_macops->csm.state) {
    case MACSTATE_WAIT:
        //printf("csm_loop MACSTATE_WAIT\r\n");
        csm_init_flag = 1;
        tmpret = csm_wait_state(csm_macops);
        if(tmpret != 0) {
            /* for now, goto fail state
               - without touching macerrno!*/
            csm_macops->csm.state = MACSTATE_FAIL;

            /* POSSIBLE TODO - this would be a good place for diags */
        }
        break;
    case MACSTATE_EXEC:
        //printf("csm_loop MACSTATE_EXEC\r\n");
        /* clear macerrno just prior to entry into EXEC state
           - this ensures that macerrno and error status reflected
             to the host is a result of current exec state operation
             and not from prior operations*/
        macerrno = MACERR_SUCCESS;
        tmpret = csm_exec_state(csm_macops, csm_init_flag);
        if(tmpret != 0) {
            /* for now, goto fail state
               - without touching macerrno!*/
            csm_macops->csm.state = MACSTATE_FAIL;
            /* POSSIBLE TODO - this would be a good place for diags */
        }
        csm_init_flag = 0;
        loop_cycle = TASK_TIMER_START;
        break;

    case MACSTATE_NONE:
    case MACSTATE_FAIL:
    default:
        //printf("csm_loop default\r\n");
        csm_init_flag = 1;
        tmpret = csm_fail_state(csm_macops);
        if(tmpret != 0)
        {
            /* for now, stay in FAIL state
               - without touching macerrno!*/
            csm_macops->csm.state = MACSTATE_FAIL;

            /* POSSIBLE TODO - this would be a good place for diags */
        }
        break;
    }

    timer_task_add(csm_loop, loop_cycle, TASK_TYPE_MAIN);
}

/*
  csm_entry

  Description:
  Entry point into the Core [state machine]

  Additional self congratulatory description:
  This is higly sophisticated, ultra deep, hand crafted, slow cooked code
  made with only the finest library ingredients and assebled with
  the tools deemed finest in optomizating for speed and size and coolness.

  Warning pertaining to sanity:
  Your mind will be blown! Only those coders most skilled in the arts
  of C should attempt to read futher let alone even consider modification.

  Additional taunting:
  Are you *c0d3r* enough to handle it? Are you - well read on then my
  fellow traveller
  ...read on ..and prepare to dive the into depths of - the C*0*12*3


  Returns on Success / Failure:
   *NEVER RETURNS*
*/
void csm_entry(unsigned int entryflags)
{
    /* based on the entryflags, we determine the initial state
       Currently entryflags indicate initialization errors that occurred
       prior to calling csm_entry - if this changes will add a little
       more logic here to handle new flags*/
    if(entryflags)
    {
        csm_macops->csm.state = MACSTATE_FAIL;

        if(entryflags & CSMENTRYFLG_OEMFAIL)
        {
            csm_macops->criticalInitError = 1;

            if(macerrno == MACERR_SUCCESS)
            {
                macerrno = CSM_ERR_CRITICAL_ERROR_UNKNOWN;
            }
        }
    }
    else
    {
        csm_macops->csm.state = MACSTATE_WAIT;
    }

    // Prior to entering the state machine loop, enter into low power mode.
    if (csm_macops->csm.state == MACSTATE_WAIT)
    {
        if (csm_macops->csm.auto_low_power_config & 1)
        {
            if (csm_macops->csm.setPwrMgmtMode(HST_PWRMGMT_MODE_LOWPOWER_STANDBY) != 0)
            {
                csm_macops->csm.state = MACSTATE_FAIL;
            }
        }
    }

    timer_task_add(csm_loop, TASK_TIMER_START, TASK_TYPE_MAIN);
}

/*
  csm_init

  Description:
  Initializes Core State Machine related functionality

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
int csm_init(struct macops* themacops)
{
    int retval;

    retval = 0;

    /* initialize the CSM's pointer to the global macops */
    csm_macops = themacops;

    /* setup csm_ops structure in here */
    csm_macops->csm.entry = csm_entry;
    csm_macops->csm.waitstate_clrsavreg = waitstate_clrsavreg;
    csm_macops->csm.setPwrMgmtMode = csm_setPwrMgmtMode;
    csm_macops->csm.SetMacErrorDiags = csm_SetMacErrorDiags;

    /* initialize protocol scheduler */
    if(protsched_init(csm_macops) != 0)
    {
        return -1;
    }

    return retval;
}

/*
  csm_setPwrMgmtMode

  Description:
  Set the devices power management mode

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int csm_setPwrMgmtMode(unsigned int mode)
{
    int retval = 0;
    unsigned int loc_pwr_mode_reg = 0;

    if(csm_macops->hostif.loc_rd_reg(HST_PWRMGMT_STATUS, &loc_pwr_mode_reg) != 0)
    {
        /* BAD */
        retval = -1;
        goto done_exit;
    }
#ifdef CSMDBG_PWRMGMT_DBG
    csm_macops->dbg.pr_ser("+%s curr mode=%d, new mode=%d\r\n",
                           __FUNCTION__,loc_pwr_mode_reg,mode);
#endif //CSMDBG_PWRMGMT_DBG
    /* sanity check */
    if(mode > HST_PWRMGMT_MODE_MAXVALID)
    {
        /* BAD */
        retval = -1;
        macerrno = CSM_ERR_INVAL_PWRMODE;
        goto done_exit;
    }

    /* we operated based on the current mode */
    switch(loc_pwr_mode_reg)
    {
    case HST_PWRMGMT_MODE_NORMAL:
        /* now handle where the caller wants to go */
        switch(mode)
        {
        case HST_PWRMGMT_MODE_LOWPOWER_STANDBY:

            /* power down the FM13RD interface */
            if(csm_macops->FM13RDif.power_off() != 0)
            {
                /* bad - don't override macerrno */
                retval = -1;
                goto done_exit;
            }
            LL_CMU_SetMCGMainClkSrc(LL_CMU_MCGMAINCLK_IRC16M);
            LL_CMU_SetBusClkPrescaler(LL_CMU_REUSEDIV3_DIV1);
            __DSB();
            MODIFY_REG(FLASH->RDT, FLASH_RDT_TACCN, 1 << FLASH_RDT_TACCN_Pos);
            MODIFY_REG(FLASH->RDT, FLASH_RDT_TCKH, 0 << FLASH_RDT_TCKH_Pos);
            DELAY_Init();
            csm_macops->dbg.pr_ser("LL_CMU_GetSysClock():%d\r\n",LL_CMU_GetSysClock());
            /* if all has gone well, set the new state */
            if(csm_macops->hostif.loc_wr_reg(HST_PWRMGMT_STATUS, HST_PWRMGMT_MODE_LOWPOWER_STANDBY) != 0)
            {
                /* BAD - don't override macerrno */
                retval = -1;
                goto done_exit;
            }
            break;

        default:
            /* nothing to do...*/
            break;
        }
        break;

    case HST_PWRMGMT_MODE_LOWPOWER_STANDBY:
        /* now handle where the caller wants to go */
        switch(mode)
        {
        case HST_PWRMGMT_MODE_NORMAL:
            system_clk = 180000000;
            LL_CMU_SetMCGMainClkSrc(LL_CMU_MCGMAINCLK_IRC16M);
            SystemClock_Config();
            DELAY_Init();
            STIM4_Disable();

            /* power up the FM13RD interface */
            if(csm_macops->FM13RDif.power_on() != 0)
            {
                /* bad - don't override macerrno */
                retval = -1;
                goto done_exit;
            }

            /* reload the current link profile */
            if(csm_macops->rftc.api.UpdateLinkProfile(csm_macops) != 0)
            {
                retval = -1;
                goto done_exit;
            }

            csm_macops->dbg.pr_ser("LL_CMU_GetSysClock():%d\r\n",LL_CMU_GetSysClock());
            /* if all has gone well, set the new state */
            if(csm_macops->hostif.loc_wr_reg(HST_PWRMGMT_STATUS, HST_PWRMGMT_MODE_NORMAL) != 0)
            {
                /* BAD - don't override macerrno */
                retval = -1;
                goto done_exit;
            }
            break;

        default:
            /* nothing to do...*/
            break;
        }
        break;

    default:
        /* BAD */
        retval = -1;
        macerrno = CSM_ERR_PWRMODE_CORRUPT;
        goto done_exit;
    }

done_exit:
#ifdef CSMDBG_PWRMGMT_DBG
    csm_macops->dbg.pr_ser("-%s\r\n",__FUNCTION__);
#endif //CSMDBG_OUTERLOOP		
    return retval;
}

/*
  csm_SetMacErrorDiags

  Description:
  Set the Mac Error Diagnostic Codes

  Returns on Success:
  0
*/
static int csm_SetMacErrorDiags(unsigned int code0, unsigned int code1, unsigned int code2)
{
    macerrdiag[0] = code0;
    macerrdiag[1] = code1;
    macerrdiag[2] = code2;

    return 0;
}
