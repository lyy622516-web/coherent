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
int prot29k_init(struct macops* themacops)
{
    int retval = 0;

    themacops->proto29k.inventory = INVENTORY_29k;
    themacops->proto29k.write = WRITE_29k;
    themacops->proto29k.read = READ_29k;
    themacops->proto29k.kill = KILL_29k;
    themacops->proto29k.lock = LOCK_29k;
    themacops->proto29k.erase = ERASE_29k;
    themacops->proto29k.ledCtrl = LED_CTRL_29k;
    themacops->proto29k.sched2proto_notify = sched2proto_notify;

    themacops->proto29k.invTtr=0;
    themacops->proto29k.readTtr=10;
    themacops->proto29k.writeTtr=30;
    themacops->proto29k.killTtr=30;
    themacops->proto29k.lockTtr=30;
    themacops->proto29k.eraseTtr=30;
    themacops->proto29k.eraseTtr=30;
    themacops->proto29k.ledCtrlTtr=10;

    return retval;
}

/*
 *  Sort command handler
 *
 *  This routine processes any configured sort commands.
 *  NOTE: This function is used with Access commands. Inventory manages sort commands itself.
 */
int manage29kSortCmd(struct macops* macops, int *ttr, unsigned int *protStatus)
{
    unsigned int hstInvCfg,sortTime;
    unsigned int hstQueryCfg,hstInvAlgParm2;
    int tmpret;

    tmpret = macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    tmpret |= macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    tmpret |= macops->hostif.loc_wr_reg(HST_INV_SEL, HST_INV_CFG_GET_ALGO(hstInvCfg));
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &hstInvAlgParm2);

    if (tmpret != 0)
    {
        return -1;
    }

    if(hstInvCfg & AUTOSELECT)
    {
        /* Check if there is enough time to send the select command */
        if((*ttr-WORST_CASE_SORT_DURATION_MS) <= 0)
        {
            *protStatus=0;
            return -1;
        }

        if (xmit29kSortCmd(macops, &sortTime))
        {
            return -1;
        }

        *ttr = *ttr - (sortTime/1000)-1; /* account for 2+ ms command delay */
    }

    /* Make sure we still have enough time to run */
    if (macops->proto29k.invTtr > *ttr)
    {
        *protStatus=0;
        return -1;
    }

    return 0;
}

/*
 *  Inventory command handler
 *
 *  This routine does the set up to run an inventory round.
 */
int INVENTORY_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus, int init_flag)
{
    int retval = 0;
    int tmpret;

    /* MAC register copies */
    unsigned int hstCmnDiags;
    unsigned int antInvCnt;
    unsigned int hstInvCfg,hstQueryCfg,hstInvAlgParm2;
    //unsigned short algo;
    char restart;
    static unsigned int sortTime = 0;
    static int inventory_29k_step = 0;

    if (init_flag == 1) {
        inventory_29k_step = 0;
    }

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

    //printf("INVENTORY_29k %d\r\n", inventory_29k_step);

    switch (inventory_29k_step) {
    case 0:
        /* Build and send the select command if enabled. */
        if (hstInvCfg & AUTOSELECT)
        {
            /* Check if there is enough time to send the select command */
            if((ttr-WORST_CASE_SORT_DURATION_MS) <= 0)
            {
                *protStatus=0;
                return 0;
            }

            if (xmit29kSortCmd(macops, &sortTime))
            {
                return -1;
            }

            /* This allows multiple select sequences to be run without running an inventory. */
            if (hstInvCfg & DISABLEINVENTORY)
            {
                *protStatus = INVENTORY_CMD_END;
                return 0;
            }
        }
        inventory_29k_step = 1;
        //break;
    case 1:
        if (hstInvCfg & AUTOSELECT) {
            ttr = ttr - (sortTime/1000)-1;  /* account for 2+ ms command delay */
        }
        /*
         * Subtract the minimum time in ms needed to run so that the scheduler does not turn off CW
         * during a USB packet access when TTR just runs down to zero.
         */
        ttr-=macops->proto29k.invTtr;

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
            inventory_29k_step = 0;
            return 0;
        }

        //algo = hstInvCfg&0x3f;

        restart = algFlags & PROTO_ALG_RESET;
        retval = invDynamicAlgo(macops,xmitInvPkt,ttr,restart);

        /* Make sure the status LED's are off  - if available for use at board level*/
		if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
			//macops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1);  //LG==========
		
		macops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1);
		
        *protStatus = getInvCycleStat(TAGREADS) ? TAGS_READ : 0;

        if (retval == TIME_EXPIRED)        /* running out of time is not an error */
        {
            //printf("TIME EXPIRED\r\n");
            inventory_29k_step = 0;
            return 0;
        }

        if (retval == TAG_READ_COUNT_MET)  /* tell the scheduler to end the command cycle */
        {
            //printf("TAG_READ_COUNT_MET\r\n");
            inventory_29k_step = 0;
            *protStatus |= INVENTORY_CMD_END;
        }

        if (retval != 0)                   /* any other error code terminates the inventory cycle */
        {
            //printf("reval %d\r\n", retval);
            inventory_29k_step = 0;
            *protStatus |= INVENTORY_CYCLE_END;
        }
        break;
    default:
        inventory_29k_step = 0;
        break;
    }


    if (retval < 0)
    {
        return retval;
    }

done_exit:
    return 0;

}


int WRITE_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagWrite29k(macops,ttr);

    return status;
}

int READ_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagRead29k(macops,ttr);

    return status;
}

int KILL_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagKill29k(macops,ttr);

    return status;
}

int LOCK_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagLock29k(macops,ttr);

    return status;
}


int ERASE_29k(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagErase29k(macops,ttr);

    return status;
}

int LED_CTRL_29k(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manage29kSortCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagLedCtrl29k(macops,ttr);

    return status;
}
