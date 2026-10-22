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

int xmitBlockEraseCmd(struct macops* macops,unsigned int wordCount,unsigned int tagBank,unsigned int tagPtr,unsigned short handle)
{
    unsigned char ebv[5];
    unsigned char *p,eraseCmd[16];
    int ebvLength;
    int i;
    unsigned short crc;

    /* generate EBV version of the 32 bit word pointer */
    for (i=0; i<5; i++)
    {
        ebv[i] = (tagPtr&0x7f)|0x80;
        tagPtr = tagPtr >>7;
        if (tagPtr == 0)
            break;
    }
    ebv[0] = ebv[0] & 0x7f;
    ebvLength = i;

    /* generate first 12 bits of erase command */
    p = &eraseCmd[0];
    *p++ = RFID_18K6C_BLOCKERASE; /* block erase command */
    *p = tagBank<<6;              /* bank select */

    for (i=ebvLength; i>=0; i--)  /* Address pointer */
    {
        *p = *p | (ebv[i]>>2);
        p++;
        *p = ebv[i]<<6;
    }

    *p = *p | wordCount >> 2;
    p++;
    *p++ = (wordCount << 6) | handle >> 10;
    *p++ = handle >> 2;
    *p = handle << 6;

    crc = ~crc16(eraseCmd,42+ebvLength*8);
    *p = *p | crc>>10;
    p++;
    *p++ = (crc>>2)&0xff;
    *p = (crc<<6);

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(58+ebvLength*8,eraseCmd,FLAG_TXBUF_ENABLERX);
    return PROT_ACCESS_ERROR_NONE;
}



/************************************************************************
  Tag block erase handler.
************************************************************************/
int blockEraseCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,printProtoDbg;
    unsigned char tagReply[8];
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_BLOCKERASE;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    wordCount = wordCount &0xff;

    if (wordCount == 0)
    {
        return PROT_ACCESS_ERROR_NONE;
    }

    if (printProtoDbg)
    {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);

    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitBlockEraseCmd(macops,wordCount,bank,ptr,handle);

        if (status)
        {
            if (printProtoDbg) {}

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = status;
        }
        else /* Tx status OK */
        {
            /* Get response to block erase command */
            status = macops->rftc.rfcomm.RxTagResponse(20000,33,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                {
                    /* Successful block erase. Break out of retry loop */
                    break;
                }
                else /* Tag-error reply */
                {
                    /* Extract the backscattered error code */
                    tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                    if (printProtoDbg) {}

                    if ((tagByte == BACKSCATTER_MEM_OVERRUN) || (tagByte == BACKSCATTER_MEM_LOCKED))
                    {
                        /* No recovery for memory overrun or memory locked backscattered
                         * error codes. Send final access result
                         */
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                        tagAccParams.tagErrCode     = tagByte;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                    }
                    else /* Other backscattered errors */
                    {
                        /* Send interim diagnostic packet and retry */
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                        tagAccParams.tagErrCode     = tagByte;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                    }
                }  /* Tag-error reply */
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
            if (status == 0)
                tagAccParams.tagErrCode = tagByte;
            else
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
    } /* retrys */

    /* Successfully completed block erase of all words */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagBlockErase(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,blockEraseCallback);
    return 0;
}
