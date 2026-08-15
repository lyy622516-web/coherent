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

int xmit29kLockCmd(struct macops* macops,unsigned int tagBank,unsigned char payload,unsigned short handle)
{
    unsigned char lockCmd[7];
    unsigned short crc;

    lockCmd[0] = RFID_29K_LOCK;  /* lock command */
    lockCmd[1] = (tagBank<<2) | ((payload>>2)&0x3); /* cfg=payload bit3:2 */
    lockCmd[2] = payload<<6; /* action=payload bit1:0 */
    lockCmd[2] = lockCmd[2] | (handle>>10);
    lockCmd[3] = handle>>2;
    lockCmd[4] = handle<<6;
    crc = ~crc16(lockCmd,34);
    lockCmd[4] = lockCmd[4] | (crc>>10);
    lockCmd[5] = crc>>2;
    lockCmd[6] = crc<<6;

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(50,lockCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag lock handler.
************************************************************************/
int lockCallback29k(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned char tagReply[8],tagByte,config,action;
    unsigned int bank, payload;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned short maxRetrys,retry,handleReply;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));

    tagAccParams.accessCmd = RFID_29K_LOCK;
    //macops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
    macops->hostif.loc_rd_reg(HST_TAGACC_LOCKCFG, &payload);
    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    bank 	 = payload >> 16;
    config = (payload >> 8) & 0xFF;
    action = payload & 0xFF;
    printProtoDbg = (macops->hst_dbg1) & 2;

    if (printProtoDbg) {}

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmit29kAccessSequence(macops,bank,0x2,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }


    maxRetrys = ((tagAcc_cfg>>1)&7);
    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* send lock command */
        status = xmit29kLockCmd(macops, bank, (config << 2) | action, handle);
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
            /* Get response to lock command */
            status = macops->rftc.rfcomm29k.RxBuffer(20000,40,&tagReply[0]);

            /* For time efficiency, check for good response first */

            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                if (tagReply[0] == 0) /* Tag reply packet */
                {
                    handleReply = tagReply[1]<<8 | tagReply[2];
                    if (handle == handleReply)
                    {
                        /* Successful lock. Break out of retry loop */
                        break;
                    }
                    else
                    {
                        if (printProtoDbg) {}

                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode     = 0;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                    }
                }
                else /* Tag-error reply */
                {
                    /* Extract the backscattered error code */
                    tagByte = tagReply[0];

                    if (printProtoDbg) {}

                    if ((tagByte == BACKSCATTER_MEM_OVERRUN_29K) || (tagByte == BACKSCATTER_MEM_LOCKED_29K))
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
         *  */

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
    } /* retrys */

    /* Successfully completed lock command */
    if (printProtoDbg) {}

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags          = 0;
    tagAccParams.tagErrCode     = 0;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagLock29k(struct macops* macops,unsigned short ttr)
{
    accessAlgo29k(macops,ttr,lockCallback29k);
    return 0;
}
