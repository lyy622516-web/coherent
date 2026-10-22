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

#define MONZA4_TID_MASK    0x000E2801
#define TID_SHIFT          12

#define VERBOSE_TID   0

int xmitBlockWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned int wordCount,unsigned char *writeBuf,unsigned short handle)
{
    unsigned char ebv[5];
    unsigned char *p,blockWriteCmd[32];
    int ebvLength;
    int i;
    unsigned short crc,txlen;

    if(wordCount > 8) return PROT_ACCESS_ERROR_CMD_FORMAT_ERROR;

    /* generate EBV version of the 32 bit word pointer */
    for (i=0; i<5; i++)
    {
        ebv[i] = (tagPtr&0x7f)|0x80;
        tagPtr = tagPtr >>7;
        if (tagPtr == 0)
        {
            break;
        }
    }
    ebv[0] = ebv[0] & 0x7f;
    ebvLength = i;

    txlen = 8*ebvLength+8 + 18 + 16*wordCount + 32;

    /* generate first 12 bits of block write command */
    p = blockWriteCmd;
    *p++ = RFID_18K6C_BLOCKWRITE; /* block write command */
    *p = tagBank<<6;              /* bank select */

    for (i=ebvLength; i>=0; i--)          /* Address pointer */
    {
        *p++ |= ebv[i] >> 2;
        *p = ebv[i] << 6;
    }
    *p++ |= wordCount >> 2;
    *p = wordCount << 6;

    for(i = 0; i < wordCount*2; i++)
    {
        *p++ |= writeBuf[i] >> 2;
        *p = writeBuf[i] << 6;
    }

    *p++ |= handle >> 10;
    *p++ = handle >> 2;
    *p = handle << 6;
    crc = ~crc16(blockWriteCmd,txlen-16);
    *p++ |= crc >> 10;
    *p++ = crc >> 2;
    *p = crc << 6;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(txlen,blockWriteCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}



/************************************************************************
  Tag block write handler.
************************************************************************/
int blockWriteCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry,wcnt=0;
    int i;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,wData, printProtoDbg;
    unsigned int blockwriteMode, wordsPerBlockWrite, wordsToWrite;
    unsigned char tagReply[517],writeBuf[512], tidData[4];
    unsigned char tagByte,*wp;
    int status;
    struct xmit_tag_access_s tagAccParams;
    unsigned long decodedTid;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_BLOCKWRITE;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    /* mask the wordCount */
    wordCount = wordCount & 0xff;

    /* Removed following 0 check on wordCount.  Either should return error on 0, or let it fall
     * through and output an access packet with write count of 0.  Since the Write let's it
     * fall through, we are opting for the same behavior here
            if (wordCount == 0)
            {
                return PROT_ACCESS_ERROR_NONE;
            }
    */

    if (printProtoDbg) {}


    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }

    /*
     * read the block write data from host interface.  Data is set up as 32 dwords per bank.
    */
    wp = &writeBuf[0];
    for (i=0; i<(wordCount+1)>>1; i++)
    {
        if ((i & 16) == 0)
        {
            macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, wordCount>>4);
        }
        macops->hostif.loc_rd_reg(HST_TAGWRDAT_0+(i&0xf), &wData);
        *wp++ = wData >> 24;
        *wp++ = wData >>16;
        *wp++ = wData >> 8;
        *wp++ = wData &0xff;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);

    /* default to 1 word BlockWrites, then update based on settings */
    wordsPerBlockWrite = 1;
    blockwriteMode = BLOCKWRITE_MODE_FORCE_TWO_WORD;

    if (blockwriteMode == BLOCKWRITE_MODE_FORCE_TWO_WORD)
    {
        wordsPerBlockWrite = 2;
    }
    else if (blockwriteMode == BLOCKWRITE_MODE_AUTO_DETECT)
    {
        /* only need to auto detect if wordCount is greater than 1 */
        if (wordCount > 1)
        {
            /* read TID and validate for 2 word support */
            status = tagReadCallbackImpl(macops, handle, 2, 0, 2, &tidData[0], maxRetrys, VERBOSE_TID, printProtoDbg, 1);
            if (status==0)
            {
                decodedTid = (unsigned long)tidData[0]<<24 |
                             (unsigned long)tidData[1]<<16 |
                             (unsigned long)tidData[2]<<8  |
                             (unsigned long)tidData[3];

                /* succesfully read and decoded TID, now compare to determine if
                 * two word block write is supported
                */
                if ((decodedTid >> TID_SHIFT) == MONZA4_TID_MASK)
                {
                    wordsPerBlockWrite = 2;
                }
            }
        }
    }

    wcnt = 0;
    while (wcnt<wordCount)
    {
        for (retry=0; retry<=maxRetrys; retry++)
        {
            /* removed complement logic per v2.4 design spec, and moved trace of
             * data written inside next logic block since there may be multiple words
             * at a time now
            */

            /* if we have more data left than our block write size, write wordsPerBlockWrite words */
            if ((wordCount - wcnt) >= wordsPerBlockWrite)
            {
                wordsToWrite = wordsPerBlockWrite;
            }
            else /* need to finish up one word at a time */
            {
                wordsToWrite = 1;
            }

            status = xmitBlockWriteCmd(macops,bank,ptr+wcnt,wordsToWrite,&writeBuf[wcnt<<1],handle);

            if (status)
            {
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = status;
            }
            else /* Tx status OK */
            {
                /* Get response to block write command */
                status = macops->rftc.rfcomm.RxTagResponse(21000,33,&tagReply[0],handle);

                /* For time efficiency, check for good response first */

                if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
                {
                    if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                    {
                        /* removed complement logic per v2.4 design spec */

                        if (printProtoDbg) {}

                        /* Successful block write. Break out of retry loop to advance to next write word */
                        break;
                    }
                    else /* Tag-error reply */
                    {
                        /* Extract the backscattered error code */
                        tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                        if (printProtoDbg) {}

                        /* removed complement logic per v2.4 design spec */

                        if (tagByte == BACKSCATTER_INSUFFICIENT_POWER)
                        {

                            /* Send interim diagnostic packet and retry */
                            tagAccParams.finalAccResult = 0;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                            tagAccParams.tagErrCode     = tagByte;
                            tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                        }
                        else /* Other backscattered errors */
                        {
                            /* No recovery for other backscattered error codes. Send final access result */
                            tagAccParams.finalAccResult = 1;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                            tagAccParams.tagErrCode     = tagByte;
                            tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                        }
                    }  /* Tag-error reply */
                } /* Good packet reply */

                else if (status == 1) /* No tag response */
                {
                    if (printProtoDbg) {}

                    /* removed complement logic per v2.4 design spec */

                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
                }  /* No tag response */

                else if (status == -10) /* CRC error on response */
                {
                    if (printProtoDbg) {}

                    /* removed complement logic per v2.4 design spec */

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
             *
            */

            tagAccParams.writeCnt = wcnt;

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

            /* removed complement logic per v2.4 design spec */

        } /* retries */

        /* if we made it here, we broke out of retry loop due to success, otherwise we would
         * have short-circuit returned, so here is where we increment wcnt, by the number of
         * words we wrote on this pass
        */
        wcnt = wcnt + wordsToWrite;
    } /* wordCount */

    /* Successfully completed block write of all words */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = wordCount;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagBlockWrite(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,blockWriteCallback);
    return 0;
}
