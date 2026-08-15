/*
 *****************************************************************************
 *                                                                           *
 *           FUDAN MICROELECTRONICS CONFIDENTIAL AND PROPRIETARY             *
 *                                                                           *
 * This source code is the sole property of Fudan Micro. Reproduction or     *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of Fudan Microelectronics .                     *
 *                                                                           *
 * (c) Copyright Shanghai Fudan Microelectronics. 2019. All rights reserved. *
 *                                                                           *
 *****************************************************************************
 */

/*
 *****************************************************************************
 *
 * $Id: auth18k6c.c 79863 2019-03-09 17:42:20Z zhangpei $
 *
 * Description:
 *
 *   RFID 18000-6C auth command routines
 *
 *****************************************************************************
 */

#include <mac.h>
#include <string.h>

int xmitReqRN32(struct macops* themacops,unsigned short handle, unsigned int *rn32)
{
    unsigned short dpcfg2_txfif_val;
    unsigned int timeStamp;
    unsigned char reqRN32[7],tagReply[9];
    unsigned short handleReply;
    int status;
    unsigned short crc;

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

    reqRN32[0] = RFID_18K6C_QT;
    reqRN32[1] = 0x0D;
    reqRN32[2] = 0x00;
    reqRN32[3] = handle>>8;
    reqRN32[4] = handle;
    crc = ~crc16(reqRN32,40);
    reqRN32[5] = crc>>8;
    reqRN32[6] = crc;
    themacops->rftc.rfcomm.TxFrameSync();
    themacops->rftc.rfcomm.TxBuffer(56, reqRN32, 0);

    /* wait for tag response */
    status = themacops->rftc.rfcomm.RxTagResponse(21000,65,&tagReply[0],handle);
    if(status) return PROT_ACCESS_ERROR_NO_REPLY; /* timeout */

    handleReply = tagReply[4]<<9 | tagReply[5]<<1 | tagReply[6]>>7;

    if (handle == handleReply)
    {
        /* rn32 is byte reversed. */
        *rn32 = tagReply[0]<<25 | tagReply[1]<<17 | tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
        return PROT_ACCESS_ERROR_NONE;
    }
    else /* Invalid handle returned */
    {
        return PROT_ACCESS_ERROR_HANDLE_MISMATCH;
    }
}

int getCoverCodeRn32(struct macops* macops,unsigned short maxRetrys, unsigned short handle,unsigned int *rn32,struct xmit_tag_access_s* tagAccParams)
{
    unsigned short retry;
    int status;
    unsigned int printProtoDbg;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* Get rn32 for cover coding */
        macops->rftc.rfcomm.TxFrameSync();
        status = xmitReqRN32(macops,handle,rn32);
        if (status == 0)
        {
            /* Got the rn32 for cover coding */
            if (printProtoDbg)
            {
            }
            return 0;
        }
        else
        {
            tagAccParams->finalAccResult = 0;
            tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams->tagErrCode = 0;
            tagAccParams->macErrCode = status;

            if (maxRetrys == 0)
            {
                /* Retrying is disabled, promote error to a final result */
                tagAccParams->finalAccResult = 1;
            }
            if(tagAccParams->finalAccResult == 0)
            {
                /* Send the interim diagnostic packet */
                if (xmitTagAccPkt(macops, tagAccParams))
                {
                    return -1;
                }
            }
            /* And.. */
            if ((retry == maxRetrys) && (maxRetrys > 0))
            {
                /* Retry error overrides other errors */
                if (printProtoDbg)
                {
                }

                /* Enforce final packet error to indicate out of retries */
                tagAccParams->finalAccResult = 1;
                tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode = 0;
                tagAccParams->macErrCode = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                if (xmitTagAccPkt(macops,tagAccParams))
                {
                    return -1;
                }
                else
                {
                    return 1;
                }
            }
            else if (tagAccParams->finalAccResult == 1)
            {
                /* Send other final error packet */
                if (printProtoDbg)
                {
                }

                if (xmitTagAccPkt(macops,tagAccParams))
                {
                    return -1;
                }
                else
                {
                    return 1;
                }
            }
        }
    } /* retry Req_RN32 */
    return 1;
}

int xmitAuthCmd(struct macops* macops,
                unsigned char keyType,
                unsigned int pwd,
                unsigned int rn32,
                unsigned short handle)
{
    unsigned char *p, authCmd[16];
    unsigned short crc;
    unsigned int temp_rn32, ar;

    // rn32 is byte reversed from caller.
    temp_rn32 = ((rn32&0xff)<<16) | ((rn32>>8)&0xff) | (((rn32>>16)&0xff)<<24) | ((rn32>>24)<<8);
    temp_rn32 = (temp_rn32 >> 3) | ((temp_rn32 & 0x7) << 29);
    ar = temp_rn32 ^ pwd;

    p = authCmd;
    *p++ = RFID_18K6C_QT;
    *p++ = 0x02;
    *p++ = keyType&0x7;
    *p++ = ar&0xff;
    *p++ = ar>>8;
    *p++ = ar>>16;
    *p++ = ar>>24;
    *p++ = handle>>8;
    *p++ = handle&0xff;

    crc  = ~crc16(authCmd, 72);
    *p++ = crc>>8;
    *p   = crc&0xff;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(88,authCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

/*
   This function will send an Auth command sequence to the tag if the password is non-zero.
   Commands ReqRN32 and Auth will both be retried if retries are enabled, which is appropriate assuming
   the tag is not lost.
*/
int xmitAuthSequence(struct macops* macops,unsigned short handle,struct xmit_tag_access_s* tagAccParams)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,xoredPwd,tloggerOpt2,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    unsigned int rn32;
    int status;

    tagAccParams->accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2); // bit[18:16]
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_3, &xoredPwd);

    if (xoredPwd == 0)
    {
        return PROT_ACCESS_ERROR_NONE;
    }

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,tagAccParams, 1);
    if (status)
    {
        return status;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);

    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = getCoverCodeRn32(macops,maxRetrys,handle,&rn32,tagAccParams);
        if (status) return status;

        status = xmitAuthCmd(macops,(tloggerOpt2>>16)&0x7,xoredPwd,rn32,handle);
        /* Bad response status here implies no response to retried auth commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }

            tagAccParams->finalAccResult = 1;
            tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams->tagErrCode = 0;
            tagAccParams->macErrCode = status;
        }
        else /* Tx status OK */
        {
            /* Get response to auth command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged auth command */
                    if (printProtoDbg)
                    {
                    }
                    if((resReply&0x80) != 0x80)
                    {
                        tagAccParams->finalAccResult = 0;
                        tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams->tagErrCode = resReply;
                        tagAccParams->macErrCode = PROT_ACCESS_ERROR_INVALID_PASSWORD;
                    }
                    else break; /* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams->finalAccResult = 0;
                    tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams->tagErrCode = 0;
                    tagAccParams->macErrCode = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams->finalAccResult = 0;
                tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode = 0;
                tagAccParams->macErrCode = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */
            else if (status == -10) /* CRC error on response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams->finalAccResult = 0;
                tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode = 0;
                tagAccParams->macErrCode = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if (printProtoDbg)
                {
                }
                /* Send final access result */
                tagAccParams->finalAccResult = 1;
                tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams->tagErrCode = 0;
                tagAccParams->macErrCode = PROT_ACCESS_ERROR_FAIL;
            } /* Any other error */
        } /* Tx status OK */

        /* Check what needs to be reported.
         * 1. Recoverable (interim) errors are reported according to debug config.
         * 2. Additionally, if out of retries, then send this error as the final error,
         *    overriding a coincident non-recoverable error. Otherwise, if not out of retries
         *    and another non-recoverable error occurred, send that error as the final error.
         */

        if (maxRetrys == 0)
        {
            /* Retrying is disabled, promote error to a final result */
            tagAccParams->finalAccResult = 1;
        }
        if(tagAccParams->finalAccResult == 0)
        {
            /* Send the interim diagnostic packet */
            if (xmitTagAccPkt(macops, tagAccParams))
            {
                return -1;
            }
        }
        /* And.. */
        if ((retry == maxRetrys) && (maxRetrys > 0))
        {
            /* Retry error overrides other errors */
            if (printProtoDbg)
            {
            }

            /* Enforce final packet error to indicate out of retries */
            tagAccParams->finalAccResult = 1;
            tagAccParams->flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            if (status == 0)
                tagAccParams->tagErrCode = resReply;
            else
                tagAccParams->tagErrCode = 0;
            tagAccParams->macErrCode = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

            if (xmitTagAccPkt(macops,tagAccParams))
            {
                return -1;
            }
            else
            {
                return 1;
            }
        }
    }

    return 0;
}
