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

#define NUM_KILL_PWD_WORDS 2

int xmitKillCmd(struct macops* macops,unsigned short password,unsigned short handle,unsigned short rn16)
{
    unsigned char *p,killCmd[16];
    unsigned short crc;

    p = &killCmd[0];
    *p++ = RFID_18K6C_KILL;

    /* Copy 16 bit data */

    *p++ = (password^rn16)>>8;
    *p++ = password^rn16;
    *p++ = handle>>11;
    *p++ = handle>>3;
    *p = handle<<5;

    crc = ~crc16(killCmd,43);
    *p = *p | crc>>11;
    p++;
    *p++ = crc>>3;
    *p = (crc<<5);

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(59,killCmd,FLAG_TXBUF_ENABLERX);

    return PROT_ACCESS_ERROR_NONE;
}


/************************************************************************
  Tag kill handler.
************************************************************************/
int killCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    int i;
    unsigned char tagReply[8],tagByte;
    unsigned int tagAcc_cfg,printProtoDbg,j;
    unsigned short password[2],maxRetrys,retry,handleReply,rn16;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_KILL;

    macops->hostif.loc_rd_reg(HST_TAGACC_KILLPWD,(unsigned int*)&password[0]);
    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    if (printProtoDbg) {}

    maxRetrys = ((tagAcc_cfg>>1)&7);

    for (i=0; i<NUM_KILL_PWD_WORDS; i++)
    {
        status = getCoverCodeRn16(macops,maxRetrys,handle,&rn16,&tagAccParams, 1);

        if (status)
        {
            return status;
        }

        for (retry=0; retry<=maxRetrys; retry++)
        {
            /* Password word index; MS word sent first */
            j = (~i) & 1;
            /* TEMP */
            if (printProtoDbg) {}

            /* Send kill command with first half of the password */
            status = xmitKillCmd(macops,password[j],handle,rn16);
            if (status)
            {
                if (printProtoDbg) {}

                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = status;
            }
            else /* Tx status OK */
            {
                /* Get response to kill command.
                 * Note: 18k6c tag replies will differ between the first and second reply */
                if (i == 0)
                {
                    /* Receive first reply */
                    status = macops->rftc.rfcomm.RxBuffer(5000,32,&tagReply[0]);
                }
                else
                {
                    /* Receive second reply */
                    status = macops->rftc.rfcomm.RxTagResponse(20000,33,&tagReply[0],handle);
                }

                /* For time efficiency, check for good response first */

                if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
                {
                    if (i == 0) /* Reply to first kill command */
                    {
                        /* Tag reply, check the returned handle.
                        * First kill reply contains no header before the handle */
                        handleReply = tagReply[0]<<8 | tagReply[1];
                        if (handle == handleReply)
                        {
                            /* Tag acknowledged first kill command */
                            if (printProtoDbg) {}

                            break;
                        }
                        else /* Invalid handle returned */
                        {
                            if (printProtoDbg) {}

                            tagAccParams.finalAccResult = 0;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                            tagAccParams.tagErrCode     = 0;
                            tagAccParams.macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                        }
                    }
                    else /* Reply to second kill command */
                    {
                        /* Tag reply, check the reply type */
                        if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                        {
                            /* Successful kill. Break out of retry loop */
                            break;
                        }
                        else /* Tag-error reply */
                        {
                            /* Extract the backscattered error code.
                             * Second kill reply contains a header before the handle */
                            tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                            if (printProtoDbg) {}

                            /* Send interim diagnostic packet and retry */
                            tagAccParams.finalAccResult = 0;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                            tagAccParams.tagErrCode     = tagByte;
                            tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                        }  /* Tag-error reply */
                    }
                } /* Good packet reply */

                else if (status == 1) /* No tag response */
                {
                    if (printProtoDbg) {}

                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
                }  /* No tag response */

                else if (status == -10) /* CRC error on response */
                {
                    if (printProtoDbg) {}

                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_BAD_CRC;
                } /* CRC error on response */

                else if (status != 0 ) /* Any other error */
                {
                    if (printProtoDbg) {}

                    /* Send final access result */
                    tagAccParams.finalAccResult = 1;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_FAIL;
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
                tagAccParams.finalAccResult = 1;
            }

            if (tagAccParams.finalAccResult == 0)
            {
                /* Send the interim diagnostic packet */
                if (xmitTagAccPkt(macops, &tagAccParams))
                {
                    return -1;
                }
            }
            /* And.. */
            if ((retry == maxRetrys) && (maxRetrys > 0))
            {
                /* Retry error overrides other errors */
                if (printProtoDbg) {}

                /* Enforce final packet error to indicate out of retries */
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                return xmitTagAccPkt(macops, &tagAccParams);
            }
            else if (tagAccParams.finalAccResult == 1)
            {
                /* Send other final error packet */
                if (printProtoDbg) {}

                return xmitTagAccPkt(macops, &tagAccParams);
            }
        } /* Retry kill command */
    }  /* Number of password words */

    /* Successfully completed kill command */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagKill(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,killCallback);
    return 0;
}

