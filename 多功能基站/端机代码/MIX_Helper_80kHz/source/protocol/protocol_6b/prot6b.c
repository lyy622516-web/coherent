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

#define WORST_CASE_SORT_DURATION_MS   20

/* local function prototypes */
int prot6b_init(struct macops* themacops)
{
    int retval = 0;

    themacops->proto6b.inventory = INVENTORY_6b;
    themacops->proto6b.write = WRITE_6b;
    themacops->proto6b.read = READ_6b;
    themacops->proto6b.querylock = QUERYLOCK_6b;
    themacops->proto6b.lock = LOCK_6b;
    themacops->proto6b.sched2proto_notify = sched2proto_notify;

    themacops->proto6b.invTtr=0;
    themacops->proto6b.readTtr=10;
    themacops->proto6b.writeTtr=30;
    themacops->proto6b.querylockTtr=30;
    themacops->proto6b.lockTtr=30;
    return retval;
}

/*
 *  Inventory command handler
 *
 *  This routine does the set up to run an inventory round.
 */
int INVENTORY_6b(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int retval = 0;
    int tmpret;

    /* MAC register copies */
    unsigned int hstCmnDiags;
    unsigned int antInvCnt;
    unsigned int hstInvCfg,sortTime,hstQueryCfg,hstInvAlgParm2;
    //unsigned short algo;
    char restart;

    /* read MAC registers */
    tmpret = macops->hostif.loc_rd_reg(HST_CMNDIAGS, &hstCmnDiags);
    tmpret |= macops->hostif.loc_rd_reg(HST_ANT_DESC_INV_CNT, &antInvCnt);
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    tmpret |= macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    tmpret |= macops->hostif.loc_wr_reg(HST_INV_SEL, HST_INV_CFG_GET_ALGO(hstInvCfg));
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &hstInvAlgParm2);

    if (tmpret != 0)
    {
        retval = -1;
        goto done_exit;
    }

    /* Build and send the select command if enabled. */
    if (hstInvCfg & AUTOSELECT)
    {
        /* Check if there is enough time to send the select command */
        if((ttr-WORST_CASE_SORT_DURATION_MS) <= 0)
        {
            *protStatus=0;
            return 0;
        }
//        if (xmit6bInitCmd(macops, &sortTime))
//        {
//            return -1;
//        }
        ttr = ttr - (sortTime/1000)-1;  /* account for 2+ ms command delay */

        /* This allows multiple select sequences to be run without running an inventory. */
        if (hstInvCfg & DISABLEINVENTORY)
        {
            *protStatus = INVENTORY_CMD_END;
            return 0;
        }
    }
    /*
     * Subtract the minimum time in ms needed to run so that the scheduler does not turn off CW
     * during a USB packet access when TTR just runs down to zero.
     */
    ttr-=macops->proto6b.invTtr;

    /*
     * The protocol scheduler does not make a determination as to whether any remaining time to
     * run is sufficient to do anything useful. It's possible for a previous cycle to end with
     * minimal time still to run, and the protocol scheduler can request inventory again with
     * time to run that's impractical to use. Check for a minimal amount of ttr here. Note this
     * can result in some back and forth activity between protocol scheduler and protocol until
     * ttr = 0 as observed by protocol sceduler, but prevents otherwise problematic short
     * bursts/termination of transceiver activity.
     */
    if (ttr<=1)
    {
        *protStatus=0;
        return 0;
    }

    //algo = hstInvCfg&0x3f;

    restart = algFlags & PROTO_ALG_RESET;
    retval = invDynamicAlgo6b(macops,xmitInvPkt,ttr,restart);

    /* Make sure the status LED's are off  - if available for use at board level*/
    if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
       // macops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1); //LG========

    macops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1);
    *protStatus = getInvCycleStat(TAGREADS) ? TAGS_READ : 0;

    if (retval == TIME_EXPIRED)        /* running out of time is not an error */
    {
        return 0;
    }

    if (retval == TAG_READ_COUNT_MET)  /* tell the scheduler to end the command cycle */
    {
        *protStatus |= INVENTORY_CMD_END;
    }

    if (retval != 0)                   /* any other error code terminates the inventory cycle */
    {
        *protStatus |= INVENTORY_CYCLE_END;
    }

    if (retval < 0)
    {
        return retval;
    }

done_exit:
    return 0;
}


int WRITE_6b(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;
    status = tagWrite6b(macops,ttr);
    return status;
}

int READ_6b(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;
    status = tagRead6b(macops,ttr);
    return status;
}

int QUERYLOCK_6b(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;
    status = tagQueryLock6b(macops,ttr);
    return status;
}

int LOCK_6b(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;
    status = tagLock6b(macops,ttr);
    return status;
}

