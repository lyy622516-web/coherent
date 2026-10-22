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

int xmitTestWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short tagData,unsigned short handle,unsigned short rn16)
{
    unsigned char ebv[5];
    unsigned char *p,writeCmd[16];
    int ebvLength;
    int i;
    unsigned short crc;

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

    /* generate first 12 bits of write command */
    p = &writeCmd[0];
    *p++ = RFID_18K6C_TEST;   /* write command   */
		*p++ = 0x01;   /* write command   */
    *p = tagBank<<6;           /* bank select     */

    for (i=ebvLength; i>=0; i--) /* Address pointer */
    {
        *p = *p | (ebv[i]>>2);
        p++;
        *p = ebv[i]<<6;
    }
    *p = *p | tagData>>10;
    p++;
    *p++ = (tagData>>2)&0xff;
    *p = tagData << 6;
		if(tagBank==0x04)
		{
			*p |= 0x01 << 5;                   /* sel */
		}
    else
		{
			*p |= 0x00 << 5;                   /* sel */		
		}

    crc = ~crc16(writeCmd,35+(ebvLength+1)*8);		
	
    *p++ |= crc >> 11;
    *p++ = crc >> 3;
    *p = crc << 5;
		
    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(51+(ebvLength+1)*8,writeCmd,FLAG_TXBUF_ENABLERX);

    return PROT_ACCESS_ERROR_NONE;
}


/************************************************************************
  Tag write handler.
************************************************************************/
int testwriteCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry,wcnt,rn16=0;
    int i;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,data[32],printProtoDbg;
    unsigned char tagReply[8];
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_WRITE;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    /* mask and bounds check the wordCount */
    wordCount = wordCount & 0xff;

    if (wordCount > 32)
    {
        if (printProtoDbg) {}

        /* This is not really a protocol error but more of a setup error, so set macerrno
         *  and return with no access packet output
         */
        macerrno = HOSTIF_ERR_INVALID_TAGACC_CNT;
        return -1;
    }

    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }


    /*
     * read the write data from host interface
     */

    macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);

    for (i=0; i<wordCount; i++)
    {
        if (i == 16)
        {
            macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        macops->hostif.loc_rd_reg(HST_TAGWRDAT_0+(i&0xf), &data[i]);
    }


    maxRetrys = ((tagAcc_cfg>>1)&7);

    /* removed adjustment of maxRetrys associated with the removal of the
     * "retry with complement data" per the 2.4 design spec.
     */

    for (wcnt=0; wcnt<wordCount; wcnt++)
    {
        for (retry=0; retry<=maxRetrys; retry++)
        {
            /* removed complement retry logic per v2.4 design spec */
            if (printProtoDbg) {}

            status = getCoverCodeRn16(macops,maxRetrys,handle,&rn16,&tagAccParams, 1);

            if (status)
            {
                return status;
            }

            status = xmitTestWriteCmd(macops,bank,ptr+(data[wcnt]>>16),data[wcnt],handle,rn16);

            /* Bad response status here implies no response to retried ReqRN commands. Tag likely lost */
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
                /* Get response to write command */
                status = macops->rftc.rfcomm.RxTagResponse(21000,33,&tagReply[0],handle);

                /* For time efficiency, check for good response first */
                if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
                {
                    if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                    {
                        /* removed complement retry logic per v2.4 design spec */

                        if (printProtoDbg) {}
                        /* Successful write. Break out of retry loop to advance to next write word */
                        break;
                    }
                    else /* Tag-error reply */
                    {
                        /* Extract the backscattered error code */
                        tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                        if (printProtoDbg) {}

                        /* removed complement retry logic per v2.4 design spec */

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

                    /* removed complement retry logic per v2.4 design spec */

                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
                }  /* No tag response */

                else if (status == -10) /* CRC error on response */
                {
                    if (printProtoDbg) {}

                    /* removed complement retry logic per v2.4 design spec */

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

            tagAccParams.writeCnt = wcnt;

            if (maxRetrys == 0)
            {
                /* Retrying is disabled, promote error to a final result */
                tagAccParams.finalAccResult = 1;
            }
            if(tagAccParams.finalAccResult == 0)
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

            /* removed complement retry logic per v2.4 design spec */

        } /* retries */
    } /* write count */

    /* Successfully completed write of all words */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = wordCount;

    return xmitTagAccPkt(macops, &tagAccParams);
}


/************************************************************************
  Tag write handler.
************************************************************************/
int inv_testwriteCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry,wcnt,rn16=0;
    int i;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,data[32],printProtoDbg;
    unsigned char tagReply[8];
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_WRITE;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    /* mask and bounds check the wordCount */
    wordCount = wordCount & 0xff;

    if (wordCount > 32)
    {
        if (printProtoDbg) {}

        /* This is not really a protocol error but more of a setup error, so set macerrno
         *  and return with no access packet output
         */
        macerrno = HOSTIF_ERR_INVALID_TAGACC_CNT;
        return -1;
    }

    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }


    /*
     * read the write data from host interface
     */

    macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);

    for (i=0; i<wordCount; i++)
    {
        if (i == 16)
        {
            macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        macops->hostif.loc_rd_reg(HST_TAGWRDAT_0+(i&0xf), &data[i]);
    }


    maxRetrys = ((tagAcc_cfg>>1)&7);

    /* removed adjustment of maxRetrys associated with the removal of the
     * "retry with complement data" per the 2.4 design spec.
     */

    for (wcnt=0; wcnt<wordCount; wcnt++)
    {
        for (retry=0; retry<=maxRetrys; retry++)
        {
            /* removed complement retry logic per v2.4 design spec */
            if (printProtoDbg) {}

            status = getCoverCodeRn16(macops,maxRetrys,handle,&rn16,&tagAccParams, 0);

            if (status)
            {
                return status;
            }

            status = xmitTestWriteCmd(macops,bank,ptr+(data[wcnt]>>16),data[wcnt],handle,rn16);

            /* Bad response status here implies no response to retried ReqRN commands. Tag likely lost */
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
                /* Get response to write command */
                status = macops->rftc.rfcomm.RxTagResponse(21000,33,&tagReply[0],handle);

                /* For time efficiency, check for good response first */
                if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
                {
                    if ((tagReply[0] & 0x80) == 0) /* Tag reply packet */
                    {
                        /* removed complement retry logic per v2.4 design spec */

                        if (printProtoDbg) {}
                        /* Successful write. Break out of retry loop to advance to next write word */
                        break;
                    }
                    else /* Tag-error reply */
                    {
                        /* Extract the backscattered error code */
                        tagByte = (tagReply[0]<<1)|tagReply[1]>>7;

                        if (printProtoDbg) {}

                        /* removed complement retry logic per v2.4 design spec */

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

                    /* removed complement retry logic per v2.4 design spec */

                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
                }  /* No tag response */

                else if (status == -10) /* CRC error on response */
                {
                    if (printProtoDbg) {}

                    /* removed complement retry logic per v2.4 design spec */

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

            tagAccParams.writeCnt = wcnt;

            if (maxRetrys == 0)
            {
                /* Retrying is disabled, promote error to a final result */
                tagAccParams.finalAccResult = 1;
            }
            if(tagAccParams.finalAccResult == 0)
            {
							return 1;
//                /* Send the interim diagnostic packet */
//                if (xmitTagAccPkt(macops, &tagAccParams))
//                {
//                    return -1;
//                }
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
                 return 1;
                //return xmitTagAccPkt(macops, &tagAccParams);
            }
            else if (tagAccParams.finalAccResult == 1)
            {
                /* Send other final error packet */
                if (printProtoDbg) {}
                 return 1;
                //return xmitTagAccPkt(macops, &tagAccParams);
            }

            /* removed complement retry logic per v2.4 design spec */

        } /* retries */
    } /* write count */

    /* Successfully completed write of all words */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = wordCount;
    return 0;
    //return xmitTagAccPkt(macops, &tagAccParams);
}

int tagTestWrite(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,testwriteCallback);
    return 0;
}
