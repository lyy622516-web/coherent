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
 * $Id: meas18k6c.c 79863 2019-03-09 17:42:20Z zhangpei $
 *
 * Description:
 *
 *   RFID 18000-6C Measurment command routines
 *
 *****************************************************************************
 */

#include <mac.h>
#include <string.h>
#include <stdlib.h>

int xmitPreMeasCmd(struct macops* macops,unsigned int option,unsigned short handle)//配置寄存器，进入测温模式还是信号测试模式
{
    unsigned char *p, writeRegCmd[16];//
    unsigned short regc012, crc;

    if ((option>>4)&0x7)//0x18
    {
        regc012 = 8; // analog_work_mode = 1.信号测试模式
    }
    else
    {
        regc012 = 0;//测温模式
    }

    p = writeRegCmd;
    *p++ = RFID_18K6C_QT;
    *p++ = 0x08;
    *p++ = 0xC0;
    *p++ = 0x12;
    *p++ = regc012>>8;
    *p++ = regc012&0xFF;
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(writeRegCmd, 64);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(80, writeRegCmd, 0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitMeasCmdStep1(struct macops* macops,unsigned int option,unsigned short handle)//启动测温阶段
{
    unsigned char *p,measCmd[16];
    unsigned short crc;

    p = &measCmd[0];
    *p++ = RFID_18K6C_QT;   /* custom command head */
    *p++ = 0x03;            /* command 0xE003 */
    *p++ = option&0x7F;
    *p++ = option>>8;
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(measCmd,48);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(64, measCmd, 0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitMeasCmdStep2(struct macops* macops,unsigned int option,unsigned short handle)//获取测温结果阶段
{
    unsigned char *p,measCmd[16];
    unsigned short crc;

    p = &measCmd[0];
    *p++ = RFID_18K6C_QT;   /* custom command head  */
    *p++ = 0x03;            /* command 0xE003 */
    option |= 0x80;
    *p++ = option&0xFF;
    *p++ = option>>8;
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(measCmd,48);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(64, measCmd, 0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag meas handler.
************************************************************************/
int measCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,tagMeasOpt,printProtoDbg;
    unsigned char tagReply[8], temperature[2];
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
    macops->hostif.loc_rd_reg(HST_TAGMEASOPT, &tagMeasOpt);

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

    /* 1. write reg 0xc012 */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitPreMeasCmd(macops,tagMeasOpt,handle);

        /* Bad response status here implies no response to retried meas commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = status;
        }
        else /* Tx status OK */
        {
            /* Get response to meas command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged write reg command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply != 0)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode     = resReply;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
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
            if (printProtoDbg)
            {
            }

            /* Enforce final packet error to indicate out of retries */
            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            if (status == 0)
                tagAccParams.tagErrCode = resReply;
            else
                tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = PROT_ACCESS_ERROR_RETRY_COUNT_EXCEEDED;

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

    /* 2. start meas */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitMeasCmdStep1(macops,tagMeasOpt,handle);//0x18

        /* Bad response status here implies no response to retried meas commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = status;
        }
        else /* Tx status OK */
        {
            /* Get response to meas command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged meas command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply == 0xFFF5)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode     = 0xf5;
                        tagAccParams.macErrCode     = PROT_ACCESS_ERROR_POWER_LOW;
                    }
                    else break; /* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */
            else if (status == -10) /* CRC error on response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if (printProtoDbg)
                {
                }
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
            if (printProtoDbg)
            {
            }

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
            if (printProtoDbg)
            {
            }

            return xmitTagAccPkt(macops, &tagAccParams);
        }
    } /* retries */

    macops->cpu.delay_ms(350);
    /* 3. read meas value */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitMeasCmdStep2(macops,tagMeasOpt,handle);

        /* Bad response status here implies no response to retried meas commands. Tag likely lost */
        if (status)
        {
            if (printProtoDbg)
            {
            }

            tagAccParams.finalAccResult = 1;
            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
            tagAccParams.tagErrCode     = 0;
            tagAccParams.macErrCode     = status;
        }
        else /* Tx status OK */
        {
            /* Get response to meas command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;
                temperature[0] = resReply>>8;
                temperature[1] = resReply&0xff;

                if (handle == handleReply)
                {
                    /* Tag acknowledged meas command */
                    if (printProtoDbg)
                    {
                    }
                    break;/* successful */
                }
                else /* Invalid handle returned */
                {
                    if (printProtoDbg)
                    {
                    }

                    tagAccParams.finalAccResult = 0;
                    tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                    tagAccParams.tagErrCode     = 0;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_HANDLE_MISMATCH;
                }
            } /* Good packet reply */
            else if (status == 1) /* No tag response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NO_REPLY;
            }  /* No tag response */
            else if (status == -10) /* CRC error on response */
            {
                if (printProtoDbg)
                {
                }

                /* Send interim diagnostic packet and retry */
                tagAccParams.finalAccResult = 0;
                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                tagAccParams.tagErrCode     = 0;
                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_BAD_CRC;
            } /* CRC error on response */

            else if (status != 0 ) /* Any other error */
            {
                if (printProtoDbg)
                {
                }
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
            if (printProtoDbg)
            {
            }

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
            if (printProtoDbg)
            {
            }

            return xmitTagAccPkt(macops, &tagAccParams);
        }
    } /* retries */

    /* Successfully completed meas command */
    if (printProtoDbg)
    {
    }

    tagRdAccParams.accessCmd = RFID_18K6C_QT;
    tagRdAccParams.tagData   = &temperature[0];
    tagRdAccParams.length    = 2;

    return xmitTagRdAccPkt(macops, &tagRdAccParams);
}

int tagMeas(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,measCallback);
    return 0;
}
