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

int xmit6bWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned char tagData,unsigned char *Id)
{
    unsigned char writeCmd[13];
    unsigned short crc;

    writeCmd[0] = RFID_6B_WRITE; /* write command */
    memcpy(writeCmd+1,Id,8);
    writeCmd[9] = tagPtr;
    writeCmd[10] = tagData;
    crc = ~crc16(writeCmd, 88);
    writeCmd[11] = crc>>8;
    writeCmd[12] = crc;

    macops->rftc.rfcomm6b.TxPreamble();
    macops->rftc.rfcomm6b.TxBuffer(104, writeCmd, 0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag write handler.
************************************************************************/
int writeCallback6b(struct macops* macops,unsigned char* Id,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry,wcnt;
    int i,j;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,data[32],printProtoDbg;
    unsigned char tagReply[8];
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_6B_WRITE;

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
        /* This is not really a protocol error but more of a setup error, so set macerrno
         *  and return with no access packet output
         */
        macerrno = HOSTIF_ERR_INVALID_TAGACC_CNT;
        return -1;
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

    for (wcnt=0; wcnt<wordCount; wcnt++)
    {
        for (retry=0; retry<=maxRetrys; retry++)
        {
            //ptr = 0;
            status = xmit6bWriteCmd(macops,bank,ptr+wcnt,data[wcnt],Id);
            if (status)
            {
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = status;
            }
            else /* Tx status OK */
            {
                /* Get response to write command */
                status = macops->rftc.rfcomm6b.RxBuffer(1200,24,&tagReply[0]);
                macops->cpu.delay_us(500);
                printf("\033[0;32m\033[7m"); // \033[7m ∑¥œ‘
                for(j = 0; j < 1; j++)
                {
                    printf("%02X", tagReply[j]);
                }
                printf("--");
                for(j = 2; j < 4; j++)
                {
                    printf("%02X", tagReply[j]);
                }
                printf("                                    \033[0m");
                printf("\r\n");
                if (status == 0)
                {
                    printf("\033[0;32m\033[7m"); // \033[7m ∑¥œ‘
                    for(j = 0; j < 1; j++)
                    {
                        printf("%02X", tagReply[j]);
                    }
                    printf("--");
                    for(j = 2; j < 4; j++)
                    {
                        printf("%02X", tagReply[j]);
                    }
                    printf("                                    \033[0m");
                    printf("\r\n");
                    if (tagReply[0] == 0) /* Tag reply packet */
                    {
                        /* Successful write. Break out of retry loop to advance to next write word */
                        break;
                    }
                    else /* Tag-error reply */
                    {
                        /* Extract the backscattered error code */
                        tagByte = tagReply[0];
                        if (printProtoDbg) {}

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
                    /* Send interim diagnostic packet and retry */
                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
                }  /* No tag response */
                else if (status == -10) /* CRC error on response */
                {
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

                if(wcnt < wordCount-1)
                    break;
                /* Enforce final packet error to indicate out of retries */
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                if (status)
                    tagAccParams.tagErrCode     = 0;
                else
                    tagAccParams.tagErrCode     = tagByte;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

                return xmitTagAccPkt(macops, &tagAccParams);
            }
            else if (tagAccParams.finalAccResult == 1)
            {
                /* Send other final error packet */
                if (printProtoDbg) {}

                return xmitTagAccPkt(macops, &tagAccParams);
            }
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

int tagWrite6b(struct macops* macops,unsigned short ttr)
{
    accessAlgo6b(macops,ttr,writeCallback6b);
    return 0;
}
