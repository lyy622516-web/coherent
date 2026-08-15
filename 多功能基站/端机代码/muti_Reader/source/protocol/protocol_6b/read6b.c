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

int xmit6bReadCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short readCnt,unsigned char *WORD_DATA)
{
    unsigned char readCmd[12];
    unsigned short crc;
    tagBank = 0;
    readCnt = 4;//4 word 8byte
    (void)tagBank;
    (void)readCnt;
    readCmd[0] = RFID_6B_READ; /* read command */
    memcpy(readCmd+1,WORD_DATA,8);
    readCmd[9] = tagPtr;
    crc = ~crc16(readCmd,80);
    readCmd[10] = crc>>8;
    readCmd[11] = crc;
    macops->rftc.rfcomm6b.TxPreamble();
    macops->rftc.rfcomm6b.TxBuffer(96, readCmd, 0);
    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag read handler.
************************************************************************/
int readCallback6b(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys;
    unsigned int wordCount,bank,ptr,tagAcc_cfg,printProtoDbg;
    unsigned char tagData[512];
    //int status;
    struct xmit_tag_access_s tagAccParams;
    struct xmit_tag_read_access_s tagRdAccParams;

    /* Zero initialize parameters used to build host interface interim/error packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_6B_READ;
    /* Zero initialize parameters used to build a successful read packet */
    memset(&tagRdAccParams, 0x0, sizeof(xmit_tag_read_access_t));

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
    macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);
    wordCount = 4;
    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1) & 2;

    wordCount = wordCount & 0xff;

    if (wordCount == 0 || wordCount > 253)
    {
        /* Set params as necessary from zero initialized defaults */
        tagAccParams.finalAccResult = 1;
        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_READ_COUNT_INVALID;

        return xmitTagAccPkt(macops,&tagAccParams);
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);
    if (tagReadCallbackImpl6b(macops, pcEpcCrc, bank, ptr, wordCount, &tagData[0], maxRetrys, 1, printProtoDbg ))
    {
        return -1;
    }

    tagRdAccParams.accessCmd = RFID_6B_READ;
    tagRdAccParams.tagData   = &tagData[0];
    tagRdAccParams.length    = wordCount*2;

    return xmitTagRdAccPkt(macops, &tagRdAccParams);
}

int tagRead6b(struct macops* macops,unsigned short ttr)
{
    accessAlgo6b(macops,ttr,readCallback6b);
    return 0;
}

int tagReadCallbackImpl6b(struct macops* macops, unsigned char* pcEpcCrc, unsigned int bank,
                          unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                          unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg )
{
    unsigned short retry;
    int i,j;
    unsigned char tagReply[517];     /* allow up to 256 words to be read in one command */
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;
    /* Zero initialize parameters used to build host interface interim/error packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_6B_READ;
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmit6bReadCmd(macops,bank,ptr,wordCount,pcEpcCrc);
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
            status = macops->rftc.rfcomm6b.RxTagResponse(20000,wordCount*16,&tagReply[0],NULL);
            macops->cpu.delay_us(500);
            if(status==0)
            {
                printf("\033[0;32m\033[7m"); // \033[7m ∑¥œ‘
                for(j = 0; j < 8; j++)
                {
                    printf("%02X", tagReply[j]);
                }
                printf("--");
                for(j = 8; j < 10; j++)
                {
                    printf("%02X", tagReply[j]);
                }
                printf("                                    \033[0m");
                printf("\r\n");
                break;
            }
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
        if (maxRetrys == 0)
        {
            /* Retrying is disabled, promote error to a final result */
            tagAccParams.finalAccResult = 1;
        }
        if (tagAccParams.finalAccResult == 0)
        {
            /* Send the interim diagnostic packet */
            if ((verbose) && xmitTagAccPkt(macops, &tagAccParams))
            {
                return -1;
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
                if (status)
                    tagAccParams.tagErrCode     = 0;
                else
                    tagAccParams.tagErrCode     = tagByte;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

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

                xmitTagAccPkt(macops, &tagAccParams);
            }
            return -1;
        }
    } /* retrys */
    /* Successfully completed read of all words */
    for (i=0; i<wordCount*2; i++)
    {
        pTagData[i] = tagReply[i];
    }
    return 0;
}
