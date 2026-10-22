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
 * $Id: readReg18k6c.c 79863 2019-03-09 17:42:20Z zhangpei $
 *
 * Description:
 *
 *   RFID 18000-6C read register command routines
 *
 *****************************************************************************
 */

#include <mac.h>
#include <string.h>

/************************************************************************
  Tag read register handler.
************************************************************************/
int readRegCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,ptr,printProtoDbg;
    unsigned char tagReply[8], regData[2];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;
    struct xmit_tag_read_access_s tagRdAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;
    /* Zero initialize parameters used to build a successful read packet */
    memset(&tagRdAccParams, 0x0, sizeof(xmit_tag_read_access_t));

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active */
    printProtoDbg = (macops->hst_dbg1)&2;

    if (printProtoDbg)
    {
    }

    /* Send an access password as necessary to move from the open to the secured state. */
    status = xmitAccessSequence(macops,handle,&tagAccParams, 1);
    if (status)
    {
        return status;
    }

    maxRetrys = ((tagAcc_cfg>>1)&7);

    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWkupCmd(macops,0x00,handle);

        /* Bad response status here implies no response to retried get random commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }
            tagAccParams.finalAccResult = 1;
            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode = 0;
            tagAccParams.macErrCode = status;
        }
        else /* Tx status OK */
        {
            /* Get response to read reg command */
            status = macops->rftc.rfcomm.RxTagResponse(60000, 49, &tagReply[0], handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                if (handle == handleReply)
                {
                    /* Tag acknowledged read reg command */
                    if (printProtoDbg)
                    {
                    }
                    break; /* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode = 0;
                    tagAccParams.macErrCode = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */
            else if (status == -10) /* CRC error on response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if (printProtoDbg)
                {
                }
                /* Send final access result */
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_FAIL;
            } /* Any other error */
        } /* Tx status OK */

        /* Check what needs to be reported.
         * 1. Recoverable (interim) errors are reported according to debug config.
         * 2. Additionally, if out of retries, then send this error as the final error,
         *	  overriding a coincident non-recoverable error. Otherwise, if not out of retries
         *	  and another non-recoverable error occurred, send that error as the final error.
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
            if (printProtoDbg)
            {
            }

            /* Enforce final packet error to indicate out of retries */
            tagAccParams.finalAccResult = 1;
            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            if (status == 0)
                tagAccParams.tagErrCode = resReply;
            else
                tagAccParams.tagErrCode = 0;
            tagAccParams.macErrCode = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

            return xmitTagAccPkt(macops, &tagAccParams);
        }
        else if (tagAccParams.finalAccResult == 1)
        {
            /* Send other final error packet */
            if (printProtoDbg)
            {
            }

            return xmitTagAccPkt(macops, &tagAccParams);
        }
    }



    /* load register */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitReadRegCmd(macops,ptr&0xffff,handle);

        /* Bad response status here implies no response to retried get random commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode = 0;
            tagAccParams.macErrCode = status;
        }
        else /* Tx status OK */
        {
            /* Get response to read reg command */
            status = macops->rftc.rfcomm.RxTagResponse(60000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;
                regData[0] = resReply>>8;
                regData[1] = resReply&0xff;

                if (handle == handleReply)
                {
                    /* Tag acknowledged read reg command */
                    if (printProtoDbg)
                    {
                    }
                    break; /* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode = 0;
                    tagAccParams.macErrCode = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */
            else if (status == -10) /* CRC error on response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if (printProtoDbg)
                {
                }
                /* Send final access result */
                tagAccParams.finalAccResult = 1;
                tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode = 0;
                tagAccParams.macErrCode = PROT_ACCESS_ERROR_FAIL;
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
            if (printProtoDbg)
            {
            }

            /* Enforce final packet error to indicate out of retries */
            tagAccParams.finalAccResult = 1;
            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            if (status == 0)
                tagAccParams.tagErrCode = resReply;
            else
                tagAccParams.tagErrCode = 0;
            tagAccParams.macErrCode = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

            return xmitTagAccPkt(macops, &tagAccParams);
        }
        else if (tagAccParams.finalAccResult == 1)
        {
            /* Send other final error packet */
            if (printProtoDbg)
            {
            }

            return xmitTagAccPkt(macops, &tagAccParams);
        }
    } /* retries */

    tagRdAccParams.accessCmd = RFID_18K6C_READ;
    tagRdAccParams.tagData = &regData[0];
    tagRdAccParams.length = 2;

    return xmitTagRdAccPkt(macops, &tagRdAccParams);
}

int tagReadReg(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,readRegCallBack);
    return 0;
}
