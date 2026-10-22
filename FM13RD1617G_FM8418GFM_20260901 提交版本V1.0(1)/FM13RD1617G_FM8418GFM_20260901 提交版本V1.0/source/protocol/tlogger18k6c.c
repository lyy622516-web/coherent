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
 * $Id: tlogger18k6c.c 79863 2019-03-09 17:42:20Z zhangpei $
 *
 * Description:
 *
 *   RFID 18000-6C Tlogger command routines
 *
 *****************************************************************************
 */

#include <mac.h>
#include <string.h>

int xmitLoadRegCmd(struct macops* macops, unsigned char cmdcfg, unsigned short handle)
{
    unsigned char *p, loadRegCmd[16];
    unsigned short crc;

    p = loadRegCmd;
    *p++ = RFID_18K6C_QT;//0xE011
    *p++ = 0x11;
    *p++ = 0x00;
    *p++ = handle>>8;
    *p++ = handle&0xff;

    crc  = ~crc16(loadRegCmd, 40);
    *p++ = crc>>8;
    *p   = crc&0xff;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(56,loadRegCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitLedCtrlCmd(struct macops* macops, unsigned char onoff, unsigned short handle)
{
    unsigned char *p, ledCtrlCmd[16];
    unsigned short crc;

    p = ledCtrlCmd;
    *p++ = RFID_18K6C_QT;//0xE00E
    *p++ = 0x0E;
    *p++ = onoff<<1; // 00-off,10-on
    *p++ = handle>>8;
    *p++ = handle&0xff;

    crc  = ~crc16(ledCtrlCmd, 40);
    *p++ = crc>>8;
    *p   = crc&0xff;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(56,ledCtrlCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitReadRegCmd(struct macops* macops, unsigned short reg, unsigned short handle)
{
    unsigned char *p, readRegCmd[16];
    unsigned short crc;

    p = readRegCmd;
    *p++ = RFID_18K6C_QT;//0xE009
    *p++ = 0x09;
    *p++ = reg>>8;
    *p++ = reg&0xff;
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(readRegCmd, 48);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(64,readRegCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitWriteRegCmd(struct macops* macops, unsigned short reg, unsigned short data, unsigned short handle)
{
    unsigned char *p, writeRegCmd[16];
    unsigned short crc;

    p = writeRegCmd;
    *p++ = RFID_18K6C_QT;//0xE008
    *p++ = 0x08;
    *p++ = reg>>8;
    *p++ = reg&0xff;
    *p++ = data>>8;
    *p++ = data&0xFF;
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(writeRegCmd, 64);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(80,writeRegCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitStartMeasCmd(struct macops* macops, unsigned short handle)
{
    unsigned char *p, startCmd[16];
    unsigned short crc;

    p = startCmd;
    *p++ = RFID_18K6C_QT;//0xE006
    *p++ = 0x06;
    *p++ = 0; // arg=0
    *p++ = 0xff; // pass=0xffffffff, not use
    *p++ = 0xff;
    *p++ = 0xff;
    *p++ = 0xff;
    *p++ = handle>>8;
    *p++ = handle&0xff;

    crc  = ~crc16(startCmd, 72);
    *p++ = crc>>8;
    *p   = crc&0xff;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(88,startCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitStopMeasCmd(struct macops* macops,
                    unsigned int pwd,
                    unsigned int rn32,
                    unsigned short handle)
{
    unsigned char *p, stopCmd[16];
    unsigned short crc;
    unsigned int temp_rn32, ar;

    temp_rn32 = ((rn32&0xff)<<16) | ((rn32>>8)&0xff) | (((rn32>>16)&0xff)<<24) | ((rn32>>24)<<8);
    temp_rn32 = (temp_rn32 >> 3) | ((temp_rn32 & 0x7) << 29);
    ar = temp_rn32 ^ pwd;

    p = stopCmd;
    *p++ = RFID_18K6C_QT;//0xE006
    *p++ = 0x06;
    *p++ = 0x80; // arg=0x80
    *p++ = ar&0xff;
    *p++ = ar>>8;
    *p++ = ar>>16;
    *p++ = ar>>24;
    *p++ = handle >> 8;
    *p++ = handle&0xff;

    crc  = ~crc16(stopCmd, 72);
    *p++ = crc>>8;
    *p   = crc&0xff;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(88,stopCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitDpSleepCmd(struct macops* macops, unsigned char cmdcfg,unsigned short handle)
{
    unsigned char *p, DpSleepCmd[16];
    unsigned short crc;

    p = DpSleepCmd;
    *p++ = RFID_18K6C_QT;//0xE00A
    *p++ = 0x0a;
    *p++ = 0;//cmdcfg
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(DpSleepCmd, 40);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(56,DpSleepCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

int xmitWkupCmd(struct macops* macops, unsigned char cmdcfg,unsigned short handle)
{
    unsigned char *p, wakeupCmd[16];
    unsigned short crc;

    p = wakeupCmd;
    *p++ = RFID_18K6C_QT;//0xE00B
    *p++ = 0x0B;
    *p++ = cmdcfg;//cmdcfg
    *p++ = handle>>8;
    *p++ = handle&0xFF;

    crc  = ~crc16(wakeupCmd, 40);
    *p++ = crc>>8;
    *p   = crc&0xFF;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(56,wakeupCmd,0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag start measurement handler.
************************************************************************/
int startMeasurementCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,tloggerOpt0,tloggerOpt1,tloggerOpt2,tloggerOpt3,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_0, &tloggerOpt0);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_1, &tloggerOpt1);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_3, &tloggerOpt3);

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

    /* 1. check flow status */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitReadRegCmd(macops,0xc094,handle); // check current meas state

        /* Bad response status here implies no response to retried read reg commands. Tag likely lost */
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
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged read reg command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply == 0xffff)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = 0xff;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                        return xmitTagAccPkt(macops, &tagAccParams);
                    }
                    else /* successful */
                    {
                        unsigned char flow = (resReply>>4)&3;

                        if(flow == 1)
                        {
                            tagAccParams.finalAccResult = 1;
                            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                            tagAccParams.tagErrCode = 0;
                            tagAccParams.macErrCode = PROT_ACCESS_ERROR_TLOG_IS_WAITING;
                        }
                        else if(flow == 2)
                        {
                            tagAccParams.finalAccResult = 1;
                            tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                            tagAccParams.tagErrCode = 0;
                            tagAccParams.macErrCode = PROT_ACCESS_ERROR_TLOG_IS_RUNNING;
                        }
                        else break;
                    }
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

    /* 2. mode check */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitModeCheckCmd(macops,0,handle);

        /* Bad response status here implies no response to retried mode check commands. Tag likely lost */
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
            /* Get response to mode check command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    unsigned char pwrFlag = (resReply>>8)&1;
                    unsigned char loggingFlag = (resReply>>12)&1;

                    /* Tag acknowledged mode check command */
                    if (printProtoDbg)
                    {
                    }

                    if(pwrFlag == 0)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = 0;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_TLOG_NO_POWER;
                        return xmitTagAccPkt(macops, &tagAccParams);
                    }

                    if(loggingFlag == 1)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = 0;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_TLOG_FLAG;
                        return xmitTagAccPkt(macops, &tagAccParams);
                    }
                    else break;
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

    /* 3. write reg[c084] ≈‰÷√—”≥Ÿ≤‚Œ¬ ±º‰*/
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWriteRegCmd(macops, 0xc084, tloggerOpt0>>16, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write reg command */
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
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 4. write reg[c085] ≈‰÷√rtc≤‚Œ¬º‰∏Ù */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWriteRegCmd(macops, 0xc085, tloggerOpt0&0xffff, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write reg command */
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
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 5. write summary min [c098] for compare[-100C]. */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWriteRegCmd(macops, 0xc098, 0x0270, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write reg command */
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
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 6. write summary max [c099] for compare[100C]. */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWriteRegCmd(macops, 0xc099, 0x0190, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write reg command */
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
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 7. write min_limit0 */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* litter endian format in eeprom. */
        status = xmitWriteMemCmd(macops, 0xb080, 1, (tloggerOpt1&0xff)<<8 | (tloggerOpt1&0xff00)>>8, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write memory command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged write memory command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply != 0)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 8. write max_limit0 */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* litter endian format in eeprom. */
        status = xmitWriteMemCmd(macops, 0xb082, 1, (tloggerOpt1&0xff0000)>>8 | (tloggerOpt1&0xff000000)>>24, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write memory command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged write memory command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply != 0)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 9. write count */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* litter endian format in eeprom. */
        status = xmitWriteMemCmd(macops, 0xb094, 1, (tloggerOpt2&0xff)<<8 | (tloggerOpt2&0xff00)>>8, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write memory command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged write memory command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply != 0)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* 10. start tlogging */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitStartMeasCmd(macops, handle);

        /* Bad response status here implies no response to commands. Tag likely lost */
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
            /* Get response to write memory command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged start logging  command */
                    if (printProtoDbg)
                    {
                    }
                    if (resReply != 0)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    /* Successfully completed tlogger operation */
    if (printProtoDbg)
    {
    }

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}


/************************************************************************
  Tag stop measurement handler.
************************************************************************/
int stopMeasurementCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,xoredPwd,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    unsigned int rn32;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_3, &xoredPwd);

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
        status = getCoverCodeRn32(macops,maxRetrys,handle,&rn32,&tagAccParams);
        if (status) return status;

        status = xmitStopMeasCmd(macops,xoredPwd,rn32,handle);

        /* Bad response status here implies no response to retried stop meas commands. Tag likely lost */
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
            /* Get response to  stop meas command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged stop meas command */
                    if (printProtoDbg)
                    {
                    }
                    if((resReply>>1)&0x1)
                    {
                        tagAccParams.finalAccResult = 1;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = 0;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_INVALID_PASSWORD;
                        return xmitTagAccPkt(macops, &tagAccParams);
                    }
                    else break; /* successful */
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

    macops->cpu.delay_ms(100);
    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

/************************************************************************
  Tag load register handler.
************************************************************************/
int loadRegCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;
    unsigned int tloggerOpt2;
    unsigned char cmdcfg;
    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2);
    cmdcfg = tloggerOpt2;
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

    /* load register */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitLoadRegCmd(macops,cmdcfg,handle);

        /* Bad response status here implies no response to retried load reg commands. Tag likely lost */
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
            /* Get response to load reg command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;
                printf("resReply = 0x%X****\r\n",resReply);
                if (handle == handleReply)
                {
                    /* Tag acknowledged load reg command */
                    if (printProtoDbg)
                    {
                    }
                    if(resReply != 0x0000)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else break; /* successful */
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

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

/************************************************************************
  Tag led ctrl handler.
************************************************************************/
int ledCtrlCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,tloggerOpt2,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2); // bit[19:19]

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

    /* load register */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitLedCtrlCmd(macops,tloggerOpt2>>19,handle);

        /* Bad response status here implies no response to retried led ctrl commands. Tag likely lost */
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
            /* Get response to led ctrl command */
            status = macops->rftc.rfcomm.RxTagResponse(21000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged led ctrl command */
                    if (printProtoDbg)
                    {
                    }
                    if(resReply != 0x0000)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                    }
                    else
                    {
                        if(tloggerOpt2>>19)
                        {
                            led_on_flag = TRUE;
                            STIM4_Int_Init((uint16_t)tloggerOpt2);//10s
                        }
                        else
                        {
                            led_on_flag = FALSE;
                            STIM4_Disable();
                        }
                        break; /* successful */
                    }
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

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

/************************************************************************
  Tag Wake up handler.
************************************************************************/
int WakeupCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;
    unsigned int tloggerOpt2;
    unsigned char cmdcfg;
    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2);
    cmdcfg = tloggerOpt2;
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

    /* wake up register */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitWkupCmd(macops,cmdcfg,handle);

        /* Bad response status here implies no response to retried load reg commands. Tag likely lost */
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
            /* Get response to wake up command */
            status = macops->rftc.rfcomm.RxTagResponse(60000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;
                printf("resReply = 0x%X****\r\n",resReply);
                if (handle == handleReply)
                {
                    /* Tag acknowledged load reg command */
                    if (printProtoDbg)
                    {
                    }
                    if(resReply != 0x0000)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                        break; /* successful */
                    }
                    else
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

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    //tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

/************************************************************************
  Tag deep sleep handler.
************************************************************************/
int DeepSleepCallBack(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle)
{
    unsigned short maxRetrys,retry;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned char tagReply[8];
    unsigned short handleReply, resReply;
    int status;
    struct xmit_tag_access_s tagAccParams;
    unsigned int tloggerOpt2;
    unsigned char cmdcfg;
    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_QT;

    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
    macops->hostif.loc_rd_reg(HST_TAGTLOGOPT_2, &tloggerOpt2);
    cmdcfg = tloggerOpt2;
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
    /* wake up register */
    for (retry=0; retry<=maxRetrys; retry++)
    {
        status = xmitDpSleepCmd(macops,cmdcfg,handle);
        /* Bad response status here implies no response to retried load reg commands. Tag likely lost */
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
            /* Get response to deep sleep command */
            status = macops->rftc.rfcomm.RxTagResponse(60000,49,&tagReply[0],handle);

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                /* Check the returned handle */
                handleReply = tagReply[2]<<9 | tagReply[3]<<1 | tagReply[4]>>7;
                resReply = tagReply[0]<<9 | tagReply[1]<<1 | tagReply[2]>>7;

                if (handle == handleReply)
                {
                    /* Tag acknowledged load reg command */
                    if (printProtoDbg)
                    {
                    }
                    if(resReply != 0x0000)
                    {
                        tagAccParams.finalAccResult = 0;
                        tagAccParams.flags = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                        tagAccParams.tagErrCode = resReply;
                        tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
                        break; /* successful */
                    }
                    else break; /* successful */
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

    tagAccParams.finalAccResult = 1;
    tagAccParams.flags = 0;
    //tagAccParams.tagErrCode = 0;
    tagAccParams.macErrCode = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagStartTlogger(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,startMeasurementCallBack);
    return 0;
}

int tagStopTlogger(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,stopMeasurementCallBack);
    return 0;
}

int tagLoadRegs(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,loadRegCallBack);
    return 0;
}

int tagLedCtrl(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,ledCtrlCallBack);
    return 0;
}

int tagWakeUp(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,WakeupCallBack);
    return 0;
}

int tagDeepSleep(struct macops* macops,unsigned short ttr)
{
    accessFixedQ(macops,ttr,DeepSleepCallBack);
    return 0;
}
