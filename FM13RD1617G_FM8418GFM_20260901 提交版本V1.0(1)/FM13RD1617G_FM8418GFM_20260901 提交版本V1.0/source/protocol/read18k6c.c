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

#define TID_BANK_NO 2


int xmitReadCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short readCnt,unsigned short handle)
{
    unsigned char ebv[5];
    unsigned char *p,readCmd[10];
    int ebvLength;
    int i;
    unsigned short crc = 0xffff;
    unsigned short txlen;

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

    /* Build bits for read command and bank */
    macops->rftc.rfcomm.TxFrameSync();
    txlen = 8*ebvLength+8 + 34 + 16;

    readCmd[0] = RFID_18K6C_READ;       /* read command */
    readCmd[1] = tagBank<<6;            /* bank select */

    /* Build bits for EBV, word count, handle, CRC */
    p = &readCmd[1];
    for (i=ebvLength; i>=0; i--)        /* Address pointer */
    {
        *p++ |= ebv[i] >> 2;
        *p = ebv[i] << 6;
    }
    *p++ |= readCnt >> 2;               /* read wordcount - 8 bits */
    *p = readCnt << 6;

    *p++ |= handle >> 10;               /* handle - 16 bits */
    *p++ = handle >> 2;
    *p = handle << 6;

    crc16_part(readCmd, txlen-16, &crc);
    crc = ~crc;
    *p++ |= crc >> 10;
    *p++ = crc >> 2;
    *p = crc << 6;

    macops->rftc.rfcomm.TxBuffer(txlen, readCmd, 0);
    return PROT_ACCESS_ERROR_NONE;
}



/************************************************************************
  Tag read handler.
************************************************************************/
int readCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,printProtoDbg;
    unsigned char tagData[512];
    int status;
    struct xmit_tag_access_s tagAccParams;
    struct xmit_tag_read_access_s tagRdAccParams;

    /* Zero initialize parameters used to build host interface interim/error packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_READ;
    /* Zero initialize parameters used to build a successful read packet */
    memset(&tagRdAccParams, 0x0, sizeof(xmit_tag_read_access_t));

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    wordCount = wordCount & 0xff;

    if (wordCount == 0 || wordCount > 253)
    {
        if (printProtoDbg) {}

        /* Set params as necessary from zero initialized defaults */
        tagAccParams.finalAccResult = 1;
        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_READ_COUNT_INVALID;

        return xmitTagAccPkt(macops,&tagAccParams);
    }

    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }


    maxRetrys = ((tagAcc_cfg>>1)&7);

    /* consolidated retry loop into standalone function that can also be used by blockWrite to read TID */

    if (tagReadCallbackImpl(macops, handle, bank, ptr, wordCount, &tagData[0], maxRetrys, 1, printProtoDbg, 1))
    {
        return -1;
    }

    /* if we make it here, read was succesful and TagData is populated */
    if (printProtoDbg) {}

    tagRdAccParams.accessCmd = RFID_18K6C_READ;
    tagRdAccParams.tagData   = &tagData[0];
    tagRdAccParams.length    = wordCount*2;

    return xmitTagRdAccPkt(macops, &tagRdAccParams);
}

int tagRead(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,readCallback);
    return 0;
}

int tagReadCallbackImpl(struct macops* macops, unsigned short handle, unsigned int bank,
                        unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                        unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt )
{
    unsigned short retry;
    int i;
    unsigned char tagReply[517];     /* allow up to 256 words to be read in one command */
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface interim/error packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_READ;

    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitReadCmd(macops,bank,ptr,wordCount,handle);

        if (status)
        {
            if ((verbose) && (printProtoDbg)) {}

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = status;
        }
        else /* Tx status OK */
        {
            /* Get response to read command */
            status = macops->rftc.rfcomm.RxTagResponse(20000,(wordCount*16)+33,&tagReply[0],handle);

            /* For time efficiency, check for good response first */

            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                {
                    /* Successful write. Break out of retry loop */
                    macops->dbg.pr_ser("Successful read\r\n");
                    break;
                }
                else /* Tag-error reply */
                {
                    /* Extract the backscattered error code */
                    tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                    if ((verbose) && (printProtoDbg)) {}

                    if ((tagByte == BACKSCATTER_MEM_OVERRUN) || (tagByte == BACKSCATTER_MEM_LOCKED))
                    {
                        /* No recovery for memory overrun or memory locked backscattered
                         * error codes. Send final access result */
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_BACKSCATTER_ERROR(0xff);
                        tagAccParams.tagErrCode     = tagByte;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                        if(tagByte == BACKSCATTER_MEM_OVERRUN)
                            pTagData[0] = tagByte;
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
                if ((verbose) && (printProtoDbg)) {}

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */

            else if (status == -10) /* CRC error on response */
            {
                if ((verbose) && (printProtoDbg)) {}

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if ((verbose) && (printProtoDbg)) {}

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
            if (xmit_pkt) {
                if ((verbose) && xmitTagAccPkt(macops, &tagAccParams))
                {
                    return -1;
                }
            }
        }
        /* And.. */
        if ((retry == maxRetrys) && (maxRetrys > 0))
        {
            /* Retry error overrides other errors */
            if (verbose)
            {
                if(printProtoDbg) {}

                /* Enforce final packet error to indicate out of retries */
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                if (xmit_pkt)
                    xmitTagAccPkt(macops, &tagAccParams);
            }
            return -1;
        }
        else if (tagAccParams.finalAccResult == 1)
        {
            /* Send other final error packet */
            if (verbose)
            {
                if (printProtoDbg) {}
                if (xmit_pkt)
                    xmitTagAccPkt(macops, &tagAccParams);
            }
            return -1;
        }
    } /* retrys */


    /* Successfully completed read of all words */
    for (i=0; i<wordCount*2; i++)
    {
        pTagData[i] = tagReply[i]<<1 | tagReply[i+1]>>7;
    }

    return 0;
}

/************************************************************************
  read TID bank
************************************************************************/
int read_tid_bank(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle, unsigned short *tid_length)
{
    unsigned short maxRetrys;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,printProtoDbg;
//   unsigned char tagData[512];
    int status;
    struct xmit_tag_access_s tagAccParams;
    struct xmit_tag_read_access_s tagRdAccParams;

    /* Zero initialize parameters used to build host interface interim/error packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_READ;
    /* Zero initialize parameters used to build a successful read packet */
    memset(&tagRdAccParams, 0x0, sizeof(xmit_tag_read_access_t));

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);

    wordCount = M4_TID_WORDS; // read all bank
    bank = TID_BANK_NO;
    ptr = 0;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    wordCount = wordCount & 0xff;

    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 0);
    if (status)
    {
        return status;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);

    /* consolidated retry loop into standalone function that can also be used by blockWrite to read TID */
    if (tagReadCallbackImpl(macops, handle, bank, ptr, wordCount, pcEpcCrc + length, maxRetrys, 1, printProtoDbg, 0)) {
        return -1;
    }

    *tid_length = M4_TID_WORDS * 2;

    *tid_length = M4_TID_WORDS * 2;

    return 0;
}


