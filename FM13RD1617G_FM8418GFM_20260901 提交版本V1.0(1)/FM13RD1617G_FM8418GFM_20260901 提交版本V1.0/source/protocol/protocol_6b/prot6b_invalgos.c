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

static char currentT = 0;     /* current target (A or B) */
static int currentRetryCnt;   /* current repeat count */
static unsigned int matchRep; /* Maximum number of tags to inventory */

int invDynamicAlgo6b(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int,char);

static int run6bRound(struct macops* themacops,
                      unsigned char session,
                      unsigned int hstQueryCfg,
                      unsigned int timestamp,
                      unsigned int ttr,
                      int callback(struct macops*,unsigned char*,short,unsigned char,short))
{
    int status;
    unsigned short epcLength;
    unsigned short tidLength;
    unsigned char pcEpcCrc[68];
    unsigned int hostInvCfg = 0;
    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hostInvCfg);
    do
    {
        /* check the current time.  If we have exceeded our allotment then bail */
        if(themacops->cpu.diff_ms(timestamp) >= ttr) {
            status = get6bPcEpcCrc(themacops, &smode, pcEpcCrc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,session, &tidLength,NULL);  /* wait for possible xmit to finish and rx to timout */
            return TIME_EXPIRED;
        }
        status = get6bPcEpcCrc(themacops, &smode, pcEpcCrc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,session, &tidLength,NULL);
        if(status == -10) { // collision
            themacops->proto6b.ContinuousNoResponseCnt=0;
            if(themacops->proto6b.ReSendCnt>2)
            {
                xmit6bFailCmd(themacops);
                continue;
            }
            xmit6bResendCmd(themacops);
            themacops->proto6b.ReSendCnt++;
            continue;
        }
        else if(status == 1) //tag no response
        {
            themacops->proto6b.ContinuousNoResponseCnt++;
            themacops->proto6b.NoResponseCnt++;
            if(themacops->proto6b.ContinuousNoResponseCnt>=3)
            {
                themacops->proto6b.ContinuousNoResponseCnt=0;
                break;
            }
            else
            {
                xmit6bSuccessCmd(themacops);
            }
            continue;
        }
        themacops->proto6b.ContinuousNoResponseCnt=0;
        themacops->proto6b.ReSendCnt = 0;
        xmit6bDataReadCmd(themacops,pcEpcCrc,0x00);

        status = get6bPcEpcCrc(themacops, &smode, pcEpcCrc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,session, &tidLength,NULL);
        if(status==0) {
            xmit6bSuccessCmd(themacops);
        }
        /* we got a good read  */
        /* now check for an EPC match if is is enabled */
        if(epcMatch(themacops, &pcEpcCrc[2], epcLength)) continue;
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
        if(status==0)
        {
            status = callback(themacops,pcEpcCrc,epcLength,0,tidLength);
        }

        printf("pcEpcCrc:");
        for(uint8_t i = 0; i < 10; i++)
        {
            printf("%02X",pcEpcCrc[i]);
        }
        printf("\r\n");
        if(--matchRep == 0) return TAG_READ_COUNT_MET;

        if(status) return status;

        if(ttr == 0) return TIME_EXPIRED;

    } while(1);

    return 0;
}
/*******************************************************************************
* Dynamic binary tree algorithm for use with inventory
*******************************************************************************/
int invDynamicAlgo6b(struct macops* themacops,
                     int callback(struct macops*,unsigned char*,short,unsigned char,short),
                     unsigned int ttr,
                     char restart)
{
    int status,roundStatus;
    unsigned int parm0,parm2;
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

    if(restart) themacops->proto6b.state=0;
    switch (themacops->proto6b.state)
    {
    case 0:
        currentT = themacops->proto6b.target;
        themacops->proto6b.state = 1;
        matchRep = (hstInvCfg>>6)&0xff;   /* Stop after "matchRep" tags */
    case 1:
        currentRetryCnt=retry;
        clrInvStats(1);           /* reset all stats to zero */
        themacops->proto6b.state = 2;
        status = cycleBegin(themacops);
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
            xmit6bInitCmd(themacops);
            themacops->cpu.delay_us(500);
            incInvStat(QUERYS);
        }
        for(;;)
        {
            clrInvStats(0); /* reset per round stats to zero */
            xmit6bSelsetEQCmd(themacops, 0);
            if(ttr)
            {
                roundStatus = run6bRound(themacops,0,hstQueryCfg,timestamp,ttr,callback);
                if(roundStatus < 0 ) {
                    themacops->proto6b.state = 0;
                    return roundStatus;  /* something bad happened */
                }
                else if (roundStatus == TIME_EXPIRED)
                    ttr = 0;
            }
            status = roundEndDiag(themacops,0);
            if(status < 0 ) {
                themacops->proto6b.state = 0;
                return status;  /* something bad happened */
            }
            else if(status == TIME_EXPIRED)
                ttr = 0;
            status = roundEnd(themacops);
            if(status < 0 ) {
                themacops->proto6b.state = 0;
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

                themacops->proto6b.state = 0;
                return TAG_READ_COUNT_MET;
            }
            if(themacops->proto6b.ContinuousNoResponseCnt > 3) break;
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

    themacops->proto6b.state = 0;

    status = cycleEndDiag(themacops, 0);
    if(status < 0) return status;
    status = cycleEnd(themacops);
    if(status < 0) return status;

    return CYCLE_END;
}

/*******************************************************************************
* algorithm for use with access
*******************************************************************************/
int accessAlgo6b(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short))
{
    int status,retry;
    unsigned int hstQueryCfg,
             hstInvCfg,
             parm0,
             parm1,
             parm2;
    unsigned int timestamp,printProtoDbg;
    unsigned char pcEpcCrc[68];
    unsigned short epcLength;
    struct xmit_tag_access_s tagAccParams;
    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_29K_ACCESS;
    printProtoDbg = (macops->hst_dbg1) & 2;
    if (printProtoDbg) {}
    macops->cpu.get_lltimer(&timestamp);
    macops->hostif.loc_wr_reg(HST_INV_SEL, 2);
    macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &parm1);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    /* get run till no tags read flag.  Causes inventory rounds to be re-run until no tags are read. */
    retry = parm1&0xff;
    do
    {
        for (uint8_t i=0; i<2; i++)
        {
            macops->hostif.loc_rd_reg(HST_TAGMSK_0_3+i, (unsigned int*)&pcEpcCrc[i*4]);
        }
        /* Check the current time before proceeding with specific access command */
        if (macops->cpu.diff_ms(timestamp)>=ttr)
        {
            /* We have exceeded our allotted run time. No Tx is in progress,
             * so just exit here, allowing CW to be ramped down.
             */
            return 0;
        }
        /* Callback for specific access routine (read, write, lock, kill, etc)*/
        status = callback(macops,pcEpcCrc,epcLength,0);
        if (status)
        {
            /* Exceeded our allotted time during the callback operations,
             * or there was an error sending a packet to the host */
            return 0;
        }
        else
        {
            break;
        }
//        /* check the current time */
//        if (macops->cpu.diff_ms(timestamp)>=ttr)
//        {
//            /* We have exceeded our allotted run time. No Tx is in progress,
//             * so just exit here, allowing CW to be ramped down.
//             */
//            return 0;
//        }
    } while (--retry > 0);
    return 0;
}
