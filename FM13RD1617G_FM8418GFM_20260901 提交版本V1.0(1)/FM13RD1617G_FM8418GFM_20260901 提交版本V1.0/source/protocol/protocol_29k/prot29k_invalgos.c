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

/*
 * Algorithm state variables. These are used to maintain algorithm state across
 * a frequency hop. Current state (0,1 or 2) is maintained in ops struct.
 */
static unsigned char algoCCN;
static unsigned char algoCIN;
static unsigned short algoCCNMax;
static char currentT = 0;     /* current target (A or B) */
static int currentRetryCnt;   /* current repeat count */
static unsigned int matchRep; /* Maximum number of tags to inventory */

int invDynamicAlgo(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int,char);

static int run29kRound(struct macops* themacops,
                       unsigned char session,
                       unsigned int hstQueryCfg,
                       unsigned int timestamp,
                       unsigned int ttr,
                       int callback(struct macops*,unsigned char*,short,unsigned char,short))
{
    int status;
    unsigned short rn16,flags;
    unsigned short epcLength;
    unsigned short tidLength;
    unsigned short bankLength = 0;
    unsigned char pcEpcCrc[580];
    unsigned int hostInvCfg = 0;
    unsigned short handle;
    unsigned short maxRetrys;
    unsigned int wordCount,bank,ptr,tagAcc_cfg;
    //unsigned char tagData[512];
    struct xmit_tag_access_s tagAccParams;

    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hostInvCfg);

    flags = FLAG_RXRN16_SENDACK;

    do
    {
        /* check the current time.  If we have exceeded our allotment then bail */
        if(themacops->cpu.diff_ms(timestamp) >= ttr) {
            get29kRN16(themacops,&rn16,0,session);  /* wait for possible xmit to finish and rx to timout */
            return TIME_EXPIRED;
        }

        status = get29kRN16(themacops, &rn16, flags, session);
        if(status == -10) { // collision
            themacops->proto29k.cin=0;
            themacops->proto29k.ccn++;
            if(themacops->proto29k.ccn > algoCCNMax) {
                break;
            } else if(themacops->proto29k.ccn < algoCCN) {
                themacops->proto29k.invnum++;
                themacops->proto29k.preisdiv = 1;
                xmit29kDivide(themacops, 0, session);
                continue;
            } else {
                themacops->proto29k.invnum *= 2;
                themacops->proto29k.invnum++;
                themacops->proto29k.preisdiv = 0;
                xmit29kDisperse(themacops, session);
                continue;
            }
        } else if(status == 1) {
            themacops->proto29k.cin++;
            themacops->proto29k.ccn=0;
            incInvStat(RN16TO);
            if(themacops->proto29k.cin < algoCIN) {
                if(themacops->proto29k.preisdiv) {
                    xmit29kDivide(themacops, 1, session);
                } else {
                    themacops->proto29k.invnum--;
                    xmit29kQueryRep(themacops, session);
                }
            } else {
                themacops->proto29k.preisdiv = 0;
                themacops->proto29k.invnum /= 2;
                xmit29kShrink(themacops, session);
            }
            continue;
        }

        themacops->proto29k.cin=0;
        themacops->proto29k.ccn=0;
        themacops->proto29k.preisdiv=0;
        incInvStat(RN16RCV);
        epcLength = 512;

        if ((hostInvCfg & GET_TID_IN_INV) || (hostInvCfg & READ_BANK_IN_INV)|| (hostInvCfg & TID_READ_BANK_IN_INV)) // Get TID in EPC
            status = get29kPcEpcCrc(themacops, &smode, pcEpcCrc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDREQUESTRN,session, &tidLength,rn16);
        else
            status = get29kPcEpcCrc(themacops, &smode, pcEpcCrc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,session, &tidLength,rn16);

        if(status == PROTCRCERR) {
            incInvStat(EPCCRC);
            xmit29kQueryRep(themacops,session);
            continue;
        }

        /* check for epc timeout. */
        if(status) {
            incInvStat(EPCTO);
            xmit29kQueryRep(themacops,session);
            continue;
        }

        /* we got a good read  */
        /* now check for an EPC match if is is enabled */
        if(epcMatch(themacops, &pcEpcCrc[2], epcLength)) continue;

        /* About to open the good tag for access.... */
        /* xmitReqRN was sent by getPcEpcCrc() */
        if  ((hostInvCfg & GET_TID_IN_INV) || (hostInvCfg & READ_BANK_IN_INV) || (hostInvCfg & TID_READ_BANK_IN_INV)) {
            status = xmit29kGetRN(themacops, rn16, &handle, FLAG_SKIP_SENDREQUESTRN);
            if (status)
                continue;

            handle = rn16; // 参考tagRead29k流程
        }

        if ( (hostInvCfg & GET_TID_IN_INV) || (hostInvCfg & TID_READ_BANK_IN_INV)) {
            unsigned short maxRetrys;
            unsigned int wordCount,bank,ptr,tagAcc_cfg;

            wordCount = M4_TID_WORDS; // TID 长度
            bank = 0; // 标签信息区
            ptr = 0;

            themacops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
            maxRetrys = ((tagAcc_cfg>>1)&7);

            if (tagReadCallbackImpl29k(themacops, rn16, bank, ptr, wordCount, pcEpcCrc + (epcLength >> 3), maxRetrys, 0, 0, 0))
                continue;

            bankLength = wordCount * 2;
        }

        if (hostInvCfg & READ_BANK_IN_INV) {
            themacops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
            themacops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
            themacops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
            themacops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

            wordCount = wordCount & 0xff;
            if (wordCount == 0 || wordCount > 253)
                continue;

            /* Send an access password as necessary to move from the open to the secured state. */
            status = xmit29kAccessSequence(themacops,bank,0x6,handle,&tagAccParams, 0);
            if (status)
                continue;

            maxRetrys = ((tagAcc_cfg>>1)&7);

            /* consolidated retry loop into standalone function that can also be used by blockWrite to read TID */
            if (tagReadCallbackImpl29k(themacops, handle, bank, ptr, wordCount, pcEpcCrc + (epcLength >> 3), maxRetrys, 1, 0, 0))
                continue;
            bankLength = wordCount * 2;
        }
        if ( hostInvCfg & TID_READ_BANK_IN_INV) {
            themacops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
            themacops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
            themacops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
            themacops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

            wordCount = wordCount & 0xff;
            if (wordCount == 0 || wordCount > 253)
                continue;

            /* Send an access password as necessary to move from the open to the secured state. */
            status = xmit29kAccessSequence(themacops,bank,0x6,handle,&tagAccParams, 0);
            if (status)
                continue;

            maxRetrys = ((tagAcc_cfg>>1)&7);

            /* consolidated retry loop into standalone function that can also be used by blockWrite to read TID */
            if (tagReadCallbackImpl29k(themacops, handle, bank, ptr, wordCount, pcEpcCrc + (epcLength >> 3) + bankLength, maxRetrys, 1, 0, 0))
                continue;
            bankLength = bankLength + wordCount * 2;
        }
        /* Got a good read */
        incInvStat(TAGREADS);

        if(themacops->cpu.diff_ms(timestamp) >= ttr-1) {
            /* It's likely CW will get ramped down in the process
             * of sending the EPC to the host while a 18000-6C
             * command is also being sent. Wait for command
             * Tx to complete before proceeding and set ttr to
             * zero to prevent further command Tx attempts.
             */
            waitTxDone(themacops);
            ttr = 0;
        }
        status = callback(themacops,pcEpcCrc,epcLength,0,bankLength);

        if(--matchRep == 0) return TAG_READ_COUNT_MET;

        if(status) return status;

        if(ttr == 0) return TIME_EXPIRED;

    } while(themacops->proto29k.invnum > 0);

    return 0;
}

/*******************************************************************************
* Dynamic binary tree algorithm for use with inventory
*******************************************************************************/
int invDynamicAlgo(struct macops* themacops,
                   int callback(struct macops*,unsigned char*,short,unsigned char,short),
                   unsigned int ttr,
                   char restart)
{
    int status,roundStatus;
    unsigned int parm0,parm2;
    unsigned char session;
    unsigned int hstQueryCfg,hstInvCfg;
    unsigned int timestamp,retry;

    ttr--;    /* This will prevent us from running when carrier is off. */
    /* FYI:  This interface should be modified in the future to pass in the
     *       starting timestamp instead of getting it in the next line.
     */
    themacops->cpu.get_lltimer(&timestamp);

    themacops->hostif.loc_wr_reg(HST_INV_SEL, 3);
    themacops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &retry);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;   /* get session number (s0 - s3) */

    algoCCN = parm0 & 0xf;
    algoCIN = (parm0 >> 4) & 0xf;
    algoCCNMax = (parm0 >> 8) & 0xff;

    if(restart) themacops->proto29k.state=0;

    switch (themacops->proto29k.state)
    {
    case 0:
        currentT = themacops->proto29k.target;
        themacops->proto29k.ccn=0;
        themacops->proto29k.cin=0;
        themacops->proto29k.preisdiv=0;
        themacops->proto29k.invnum=2;
        themacops->proto29k.state = 1;
        matchRep = (hstInvCfg>>6)&0xff;   /* Stop after "matchRep" tags */

    case 1:
        currentRetryCnt=retry;
        clrInvStats(1);           /* reset all stats to zero */
        themacops->proto29k.state = 2;
        status = cycleBegin(themacops);
        printf("cycleBegin status %d\r\n", status);
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;
    }

    do {
        status = roundBegin(themacops);
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;

        status = roundBeginDiag(themacops,0,(currentT << 21 | (currentRetryCnt & 0xff) << 22));
        if(status < 0) return status;
        else if(status == TIME_EXPIRED) ttr = 0;

        if(ttr)
        {
            xmit29kQueryCmd(themacops,currentT,hstQueryCfg);
            incInvStat(QUERYS);
        }
        for(;;)
        {
            clrInvStats(0); /* reset per round stats to zero */

            if(ttr)
            {
                roundStatus = run29kRound(themacops,session,hstQueryCfg,timestamp,ttr,callback);
                if(roundStatus < 0 ) {
                    themacops->proto29k.state = 0;
                    return roundStatus;  /* something bad happened */
                }
                else if (roundStatus == TIME_EXPIRED)
                    ttr = 0;
            }
            status = roundEndDiag(themacops,0);
            if(status < 0 ) {
                themacops->proto29k.state = 0;
                return status;  /* something bad happened */
            }
            else if(status == TIME_EXPIRED)
                ttr = 0;
            status = roundEnd(themacops);
            if(status < 0 ) {
                themacops->proto29k.state = 0;
                return status;  /* something bad happened */
            }
            else if (status == TIME_EXPIRED)
                ttr = 0;
            if(roundStatus == TAG_READ_COUNT_MET) { /* check for matchRep expired */
                status = cycleEndDiag(themacops,0);
                if(status < 0) return status;
                else if (status == TIME_EXPIRED) ttr = 0;

                status = cycleEnd(themacops);
                if(status < 0) return status;
                else if (status == TIME_EXPIRED) ttr = 0;

                themacops->proto29k.state = 0;
                return TAG_READ_COUNT_MET;
            }

            if(themacops->proto29k.cin > 10) break;

            if(ttr == 0) return TIME_EXPIRED;       /* we are out of time */
            status = roundBegin(themacops);
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

            status = roundBeginDiag(themacops,0,(currentT << 21 | (currentRetryCnt & 0xff) << 22));
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

        }
        if(ttr == 0) return TIME_EXPIRED;       /* we are out of time */

    } while(currentRetryCnt-- > 0);

    themacops->proto29k.state = 0;

    status = cycleEndDiag(themacops, 0);
    if(status < 0) return status;
    status = cycleEnd(themacops);
    if(status < 0) return status;

    return CYCLE_END;
}

/*******************************************************************************
* algorithm for use with access
*******************************************************************************/
int accessAlgo29k(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short))
{
    unsigned int matchRep;
    int status,status2,retry;
    unsigned int i,j;
    unsigned char target,session,abFlip,runTillNone,tagFlag;
    unsigned int hstQueryCfg,
             hstInvCfg,
             parm0,
             parm1,
             parm2;
    unsigned short handle,rn16,flags;
    unsigned int timestamp,printProtoDbg;

    unsigned char pcEpcCrc[68];
    unsigned short epcLength, tidLength;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_29K_ACCESS;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    macops->cpu.get_lltimer(&timestamp);

    macops->hostif.loc_wr_reg(HST_INV_SEL, 2);
    macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &parm1);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;      /* get sesssion (s0 - s3)  */
    algoCCN = parm0 & 0xf;
    algoCIN = (parm0 >> 4) & 0xf;
    algoCCNMax = (parm0 >> 8) & 0xff;

#ifndef ISO18K6C_INIT_BYPASS
    macops->proto29k.target = (hstQueryCfg>>4)&1;   /* Initial target (A or B) */
#endif

    target = macops->proto29k.target;
    macops->proto29k.ccn=0;
    macops->proto29k.cin=0;
    macops->proto29k.preisdiv=0;
    macops->proto29k.invnum=2;

    abFlip = parm2&1;                    /* get toggle flag. */
    matchRep = (hstInvCfg>>6)&0xff;

    /* get run till no tags read flag.  Causes inventory rounds to be re-run until no tags are read. */
    runTillNone = (parm2>>1)&1;

    for (j=0; j<=abFlip; j++)
    {
        retry = parm1&0xff;
        do
        {
            do
            {
                tagFlag = 0;
                /* Start each inventory round here with a Query command */
                xmit29kQueryCmd(macops,target,hstQueryCfg);

                for (i=0; i<=macops->proto29k.invnum; i++)
                {
                    flags = FLAG_RXRN16_SENDACK | FLAG_RXRN16_SENDQREP;
                    status = get29kRN16(macops,&rn16,flags,session);
                    if(status == -10) { // collision
                        macops->proto29k.cin=0;
                        macops->proto29k.ccn++;
                        if(macops->proto29k.ccn > algoCCNMax) {
                            break;
                        } else if(macops->proto29k.ccn < algoCCN) {
                            macops->proto29k.invnum++;
                            macops->proto29k.preisdiv = 1;
                            xmit29kDivide(macops, 0, session);
                            continue;
                        } else {
                            macops->proto29k.invnum *= 2;
                            macops->proto29k.invnum++;
                            macops->proto29k.preisdiv = 0;
                            xmit29kDisperse(macops, session);
                            continue;
                        }
                    } else if(status == 1) {
                        macops->proto29k.cin++;
                        macops->proto29k.ccn=0;
                        if(macops->proto29k.cin < algoCIN) {
                            if(macops->proto29k.preisdiv) {
                                xmit29kDivide(macops, 1, session);
                            } else {
                                macops->proto29k.invnum--;
                                xmit29kQueryRep(macops, session);
                            }
                        } else {
                            macops->proto29k.preisdiv = 0;
                            macops->proto29k.invnum /= 2;
                            xmit29kShrink(macops, session);
                        }
                        continue;
                    }
                    macops->proto29k.cin=0;
                    macops->proto29k.ccn=0;
                    macops->proto29k.preisdiv=0;
                    epcLength = 512;
                    tidLength = 0;
                    status2 = get29kPcEpcCrc(macops,&smode,pcEpcCrc,&epcLength,FLAG_RXPCEPCCRC16_SENDREQUESTRN,session, &tidLength,rn16);

                    /* Check for any error */
                    if (status2)
                    {
                        /* Check the current time */
                        if (macops->cpu.diff_ms(timestamp)>=ttr)
                        {
                            /* We have exceeded our allotted run time. Ensure Tx is complete,
                             * since CW will be ramped down after exiting from here.
                             */
                            waitTxDone(macops);
                            return 0;
                        }
                        else
                        {
                            if (status2 == PROTCRCERR)
                            {
                                /* NAK will have been sent */
                                xmit29kT4Delay(macops);
                            }
                            /* Continue inventory round */
                            xmit29kQueryRep(macops,session);
                            continue;
                        }
                    }


                    /* Got a good read */
                    tagFlag = 1;            /* We read a tag on this round */

                    /* About to open the good tag for access.... */

                    /* xmit29kGetRN was sent by getPcEpcCrc() */
                    status = xmit29kGetRN(macops,rn16,&handle, FLAG_SKIP_SENDREQUESTRN);

                    /* now check for an EPC match if it is enabled */
                    if (epcMatch(macops, &pcEpcCrc[2], epcLength) == 0)
                    {
                        /* Filter matched. Send good EPC regardless of access status */
                        if(xmitInvPkt(macops,pcEpcCrc,epcLength,1, tidLength))
                        {
                            /* Exceeded our allotted time while sending a packet to the host,
                             * or there was an error sending the packet to the host
                             */
                            return 0;
                        }

                        /* Check access status */
                        if (status)
                        {
                            /* Error opening tag */
                            if (printProtoDbg) {}

                            tagAccParams.finalAccResult = 1;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                            tagAccParams.tagErrCode     = 0;
                            tagAccParams.macErrCode     = status;

                            if (xmitTagAccPkt(macops, &tagAccParams))
                            {
                                /* Exceeded our allotted time while sending a packet to the host,
                                 * or there was an error sending the packet to the host */
                                return 0;
                            }

                            goto nextSlot;
                        }

                        /* In sending the inventory packet up, CW can be switched
                         * off if maximum channel dwell is reached. So...
                         */

                        /* Check the current time before proceeding with specific access command */
                        if (macops->cpu.diff_ms(timestamp)>=ttr)
                        {
                            /* We have exceeded our allotted run time. No Tx is in progress,
                             * so just exit here, allowing CW to be ramped down.
                             */
                            return 0;
                        }

                        handle = rn16;

#if defined(SUPPORT_29K) && GB_SECCOMM
                        // 16通道 及 GB安全通信使能时，进行认证
                        unsigned int ver_flag = 0;
                        //printf("smode = 0x%x\r\n",smode);
                        if(smode == 0x02 || smode == 0x03)
                        {
                            macops->oemcfg.local_read(OEMCFGADDR_OEM_VERSION, &ver_flag);
                            if ((ver_flag & OEMCFG_OEM_VERSION_GB_SECCOM_ENABLE_BIT)) {
                                status = gbAuthProc(macops, handle, 1);
                                if (status)
                                    return 0;
                            }
                        }
#endif

                        /* Callback for specific access routine (read, write, lock, kill, etc)*/
                        status = callback(macops,pcEpcCrc,epcLength,handle);

                        if (status)
                        {
                            /* Exceeded our allotted time during the callback operations,
                             * or there was an error sending a packet to the host */
                            return 0;
                        }
                        else
                        {
                            abFlip = 0; // no need to inventory again
                        }
                    }

nextSlot:
                    if (--matchRep == 0)
                    {
                        return 0;
                    }

                    /* check the current time */
                    if (macops->cpu.diff_ms(timestamp)>=ttr)
                    {
                        /* We have exceeded our allotted run time. No Tx is in progress,
                         * so just exit here, allowing CW to be ramped down.
                         */
                        return 0;
                    }

                    /* Continue inventory round */
                    xmit29kQueryCmd(macops,target,hstQueryCfg);
                }
            } while (runTillNone & tagFlag);
        } while (--retry > 0);

        target = target ^ 1;
    }
    /* Ensure CW doesn't get ramped down before completion of the last Tx */
    waitTxDone(macops);
    return 0;
}
