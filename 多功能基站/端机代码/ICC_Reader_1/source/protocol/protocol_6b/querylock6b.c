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

int xmit6bQueryLockCmd(struct macops* macops,unsigned int tagBank,unsigned char adress,unsigned char *Id)
{
    unsigned char querylockCmd[12];
    unsigned short crc;

    querylockCmd[0] = RFID_6B_QUERYLOCK;  /* lock command */
    memcpy(querylockCmd+1,Id,8);
    querylockCmd[9] = adress;
    crc = ~crc16(querylockCmd,80);
    querylockCmd[10] = crc>>8;
    querylockCmd[11] = crc;
    macops->rftc.rfcomm6b.TxPreamble();
    macops->rftc.rfcomm6b.TxBuffer(96, querylockCmd, 0);

    return PROT_ACCESS_ERROR_NONE;
}

/************************************************************************
  Tag lock handler.
************************************************************************/
int querylockCallback6b(struct macops* macops,unsigned char* Id,short length,unsigned short handle)
{
    unsigned char tagReply[8],tagByte;
    unsigned int bank, payload;
    unsigned int tagAcc_cfg,printProtoDbg;
    unsigned short maxRetrys,retry;
    int status;
    int j;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));

    tagAccParams.accessCmd = RFID_6B_QUERYLOCK;
    macops->hostif.loc_rd_reg(HST_TAGACC_LOCKCFG, &payload);
    macops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);

    printProtoDbg = (macops->hst_dbg1) & 2;
    //payload = 9;
    maxRetrys = ((tagAcc_cfg>>1)&7);
    for (retry=0; retry<=maxRetrys; retry++)
    {
        /* send lock command */
        status = xmit6bQueryLockCmd(macops, bank,payload,Id);
        if (status==1)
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
            status = macops->rftc.rfcomm6b.RxBuffer(1200,24,&tagReply[0]);
            macops->cpu.delay_us(500);
            printf("status = %d\r\n",status); // \033[7m 反显

            /* For time efficiency, check for good response first */
            if (status == 0) /* Good packet of reply type: tag reply or tag-error reply */
            {
                printf("crc = 0x%x\r\n", crc16(tagReply,8)); // \033[7m 反显
                printf("\033[0;32m\033[7m"); // \033[7m 反显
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
                tagByte = tagReply[0];
                if (tagReply[0] == 0 || tagReply[0] == 0xFF) /* Tag reply packet */
                {
                    break;
                }
                else /* Tag-error reply */
                {
                    /* Extract the backscattered error code */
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

                printf("crc = 0x%x\r\n", crc16(tagReply,8)); // \033[7m 反显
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

                if (printProtoDbg) {}
                /* Send interim diagnostic packet and retry */
//                tagAccParams.finalAccResult = 0;
//                tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
//                tagAccParams.tagErrCode     = tagByte;
//                tagAccParams.macErrCode     = PROT_ACCESS_ERROR_BAD_CRC;
                if(tagReply[1] == 0x1E || tagReply[2] == 0x0F )//有些标签会发错误造成
                {
                    tagByte = 0;
                    break;
                }

                if (tagReply[1] == 0x10 || tagReply[2] == 0xDE ) /* Tag reply packet *///有些标签会发错误造成
                {
                    tagAccParams.finalAccResult = 1;
                    tagAccParams.flags          = 0;

                    tagAccParams.tagErrCode     = 0xFF;
                    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
                    tagAccParams.writeCnt       = 0;
                    return xmitTagAccPkt(macops, &tagAccParams);
                }

            } /* CRC error on response */

        } /* Tx status OK */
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

    tagAccParams.tagErrCode     = tagByte;
    tagAccParams.macErrCode     = PROT_ACCESS_ERROR_NONE;
    tagAccParams.writeCnt       = 0;

    return xmitTagAccPkt(macops, &tagAccParams);
}

int tagQueryLock6b(struct macops* macops,unsigned short ttr)
{
    accessAlgo6b(macops,ttr,querylockCallback6b);
    return 0;
}
