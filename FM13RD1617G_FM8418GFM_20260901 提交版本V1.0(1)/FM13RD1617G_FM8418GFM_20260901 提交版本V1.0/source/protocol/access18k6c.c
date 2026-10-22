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

#define NUM_ACCESS_PWD_WORDS 2

int xmitReqRN(struct macops* themacops,unsigned short handle, unsigned short *rn16, int flags)
{
    unsigned short dpcfg2_txfif_val;
    unsigned int timeStamp;
    unsigned char reqRN[5],tagReply[4];
    int status;
    unsigned int crc;

    /* Make an initial check of the TX FIFO fill level as quickly
     * as possible to prevent delay of the RequestRN command.
     */
    themacops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_TXFIF, &dpcfg2_txfif_val);
    if ((dpcfg2_txfif_val & 0x0F) > 9)
    {
        /* wait while there are more than 9 entries filled in the TX FIFO
         * we don't want to overflow the FIFO with the RequestRN command.
         * However, we can't hang here forever. So if we've been
         * here way too long then just proceed.
         */
        themacops->cpu.get_lltimer(&timeStamp);
        do
        {
            themacops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_TXFIF, &dpcfg2_txfif_val);
        } while (((dpcfg2_txfif_val & 0x0F) > 9) && (themacops->cpu.diff_ms(timeStamp) < MAX_TIME_TO_WAIT));
    }

    if (!(flags & FLAG_SKIP_SENDREQUESTRN))
    {
        reqRN[0] = RFID_18K6C_REQRN;    /* get pc/epc/crc routine now outputs this byte */
        reqRN[1] = handle>>8;
        reqRN[2] = handle;
        crc = ~crc16(reqRN,24);
        reqRN[3] = crc>>8;
        reqRN[4] = crc;

        themacops->rftc.rfcomm.TxFrameSync();
        themacops->rftc.rfcomm.TxBuffer(40, reqRN, 0);
    }

    /* wait for tag response */
    status = themacops->rftc.rfcomm.RxBuffer(20000, 32, &tagReply[0]);

    if(status == -10) return PROT_ACCESS_ERROR_BAD_CRC;
    if(status) return PROT_ACCESS_ERROR_NO_REPLY; /* timeout */

    *rn16 = tagReply[0]<<8 | tagReply[1];
    return PROT_ACCESS_ERROR_NONE;
}


/*
 * This function sends Req_RN(s) to get an RN16 for cover coding
 */
int getCoverCodeRn16(struct macops* macops,unsigned short maxRetrys, unsigned short handle,unsigned short *rn16,struct xmit_tag_access_s* tagAccParams, int xmit_pkt)
{
    unsigned short retry;
    int status;
    unsigned int printProtoDbg;

    printProtoDbg = (macops->hst_dbg1) & 2;

    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* Get rn16 for cover coding */
        status = xmitReqRN(macops,handle,rn16, 0);
        if (status == 0)
        {
            /* Got the rn16 for cover coding */
            if (printProtoDbg) {}

            return 0;
        }
        else
        {
            tagAccParams->finalAccResult = 0;
            tagAccParams->flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams->tagErrCode     = 0;
            tagAccParams->macErrCode     = status;

            if (maxRetrys == 0)
            {
                /* Retrying is disabled, promote error to a final result */
                tagAccParams->finalAccResult = 1;
            }
            if(tagAccParams->finalAccResult == 0)
            {
                if (xmit_pkt) {
                    /* Send the interim diagnostic packet */
                    if (xmitTagAccPkt(macops, tagAccParams))
                    {
                        return -1;
                    }
                }
            }
            /* And.. */
            if ((retry == maxRetrys) && (maxRetrys > 0))
            {
                /* Retry error overrides other errors */
                if (printProtoDbg) {}

                /* Enforce final packet error to indicate out of retries */
                tagAccParams->finalAccResult = 1;
                tagAccParams->flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode     = 0;
                tagAccParams->macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                if (xmit_pkt) {
                    if (xmitTagAccPkt(macops,tagAccParams))
                    {
                        return -1;
                    }
                }

                return 1;
            }
            else if (tagAccParams->finalAccResult == 1)
            {
                /* Send other final error packet */
                if (printProtoDbg) {}

                if (xmit_pkt) {
                    if (xmitTagAccPkt(macops,tagAccParams))
                    {
                        return -1;
                    }
                }

                return 1;
            }
        }
    } /* retry Req_RN */
    return 1;
}


/*
 * This function will send an access command sequence to the tag if the access password is non-zero.
 * Commands Req_RN and Access will both be retried if retries are enabled, which is appropriate assuming
 * the tag is not lost.
 */
int xmitAccessSequence(struct macops* macops,unsigned short handle,struct xmit_tag_access_s* tagAccParams, int xmit_pkt)
{
    unsigned char accessCmd[8],tagReply[8];
    unsigned short password[2],maxRetrys,retry;
    unsigned int tagAcc_cfg,i,j,printProtoDbg;
    unsigned short crc,rn16,handleReply;
    int status;

    macops->hostif.loc_rd_reg(HST_TAGACC_ACCPWD, (unsigned int*)&password[0]);

    if (password[0] == 0 && password[1] == 0)
    {
        return PROT_ACCESS_ERROR_NONE;
    }

    printProtoDbg = (macops->hst_dbg1) & 2;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    maxRetrys = ((tagAcc_cfg>>1)&7);


    /* Build common parts of both the first and second access command */
    accessCmd[0] = RFID_18K6C_ACCESS;
    accessCmd[3] = handle>>8;
    accessCmd[4] = handle;

    for (i=0; i<NUM_ACCESS_PWD_WORDS; i++)
    {
        status = getCoverCodeRn16(macops,maxRetrys,handle,&rn16,tagAccParams, xmit_pkt);

        if (status)
        {
            return status;
        }

        /* Password word index; MS word sent first */
        j = (~i) & 1;

        /* Build remainder of access command with appropriate half of password */
        password[j] = password[j]^rn16;
        accessCmd[1] = (password[j])>>8;
        accessCmd[2] = password[j];
        crc = ~crc16(accessCmd,40);
        accessCmd[5] = crc>>8;
        accessCmd[6] = crc;


        for (retry=0; retry<=maxRetrys; retry++)
        {
            /* Send half of the password */
            macops->rftc.rfcomm.TxFrameSync();
            macops->rftc.rfcomm.TxBuffer(56,accessCmd, FLAG_TXBUF_ENABLERX);

            /* Wait for tag to respond */
            if (macops->rftc.rfcomm.RxBuffer(5000,32,&tagReply[0]))
            {
                /* No tag reply */
                if (printProtoDbg) {}

                tagAccParams->finalAccResult = 0;
                tagAccParams->flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode     = 0;
                tagAccParams->macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
            }
            else
            {
                /* Tag reply, check the returned handle */
                handleReply = tagReply[0]<<8 | tagReply[1];
                if (handle == handleReply)
                {
                    /* Tag acknowledged half of the password */
                    if (printProtoDbg) {}

                    break;
                }
                else
                {
                    if (printProtoDbg) {}

                    tagAccParams->finalAccResult = 0;
                    tagAccParams->flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams->tagErrCode     = tagReply[0];
                    tagAccParams->macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            }

            /* Check what needs to be reported.
             * 1. Recoverable (interim) errors are reported according to debug config.
             * 2. Additionally, if out of retries, then send this error as the final error,
             *    overriding a coincident non-recoverable error. Otherwise, if not out of retries
             *    and another non-recoverable error occurred, send that error as the final error.
             */

            tagAccParams->writeCnt = 0;

            if (maxRetrys == 0)
            {
                /* Retrying is disabled, promote error to a final result */
                tagAccParams->finalAccResult = 1;
            }
            if(tagAccParams->finalAccResult == 0)
            {
                /* Send the interim diagnostic packet */
                if (xmit_pkt) {
                    if (xmitTagAccPkt(macops,tagAccParams))
                    {
                        return -1;
                    }
                }
            }
            /* And.. */
            if ((retry == maxRetrys) && (maxRetrys > 0))
            {
                /* Retry error overrides other errors */
                if (printProtoDbg) {}

                /* Enforce final packet error to indicate out of retries */
                tagAccParams->finalAccResult = 1;
                tagAccParams->flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode     = tagReply[0];
                tagAccParams->macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                if (xmit_pkt) {
                    if (xmitTagAccPkt(macops,tagAccParams))
                    {
                        return -1;
                    }
                }

                return 1;
            }
        } /* retrys */

    } /* Number of password words */

    if (printProtoDbg) {}

    return 0;
}
