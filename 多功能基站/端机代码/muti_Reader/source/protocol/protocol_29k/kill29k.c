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

int xmit29kKillCmd(struct macops* macops,unsigned short handle)
{
    unsigned char killCmd[5];
    unsigned short crc;

    killCmd[0] = RFID_29K_KILL; /* kill command */
    killCmd[1] = handle>>8;
    killCmd[2] = handle;
    crc = ~crc16(killCmd, 24);
    killCmd[3] = crc>>8;
    killCmd[4] = crc;

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(40,killCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag kill handler.
************************************************************************/
int killCallback29k(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned char tagReply[8];
    unsigned char tagByte;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_29K_KILL;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;
    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmit29kAccessSequence(macops,0x20,0x0,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmit29kKillCmd(macops,handle);

        /* Bad response status here implies no response to retried ReqRN commands. Tag likely lost */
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
            /* Get response to write command */
            status = macops->rftc.rfcomm29k.RxBuffer(20000,40,&tagReply[0]);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                if (tagReply[0] == 0) /* Tag reply packet */
                {
                    if (printProtoDbg) {}

                    /* Successful write. Break out of retry loop to advance to next write word */
                    break;
                }
                else /* Tag-error reply */
                {
                    /* Extract the backscattered error code */
                    tagByte = tagReply[0];

                    if (printProtoDbg) {}

                    if (tagByte == BACKSCATTER_PWD_ERROR_29K)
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

    /* Successfully completed write of all words */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagKill29k(struct macops* macops,unsigned short ttr)
{
    accessAlgo29k(macops,ttr,killCallback29k);
    return 0;
}
