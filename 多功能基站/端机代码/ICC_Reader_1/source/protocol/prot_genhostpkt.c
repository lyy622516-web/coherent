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
#include <rftc_hopping_algo.h>
#include <string.h>

/******************************************************************************
 * Check CW on/off state

 * Sending a host interface packet allows the protocol scheduler
 * to switch off CW if maximum channel dwell is reached.
 ******************************************************************************/
int getCWState(struct macops* macops)
{
    if (macops->rftc.api.carrierWaveIsOn == 1)
    {
        /* CW is on, protocol can continue */
        return 0;
    }
    else
    {
        /* CW is off, protocol cannot continue */
        return -1;
    }
}

/******************************************************************************
 * Inventory cycle begin packet
 ******************************************************************************/

int cycleBegin(struct macops* macops)
{
    struct hostpkt_inv_cyc_beg packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;

    if (!PACKET_ENABLED(macops, DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    packet.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_CYCLE_BEGIN;
    packet.cmn.flags    = 0;
    packet.cmn.res0     = 0;
    packet.cmn.pkt_type = RFID_PACKET_TYPE_INVENTORY_CYCLE_BEGIN;
    packet.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_CYCLE_BEGIN;
    macops->cpu.get_msctr(&packet.ms_ctr);

    txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

    /* Check return status */
    if (txret)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory cycle end packet
 ******************************************************************************/

int cycleEnd(struct macops* macops)
{
    struct hostpkt_inv_cyc_end packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;

    if (!PACKET_ENABLED(macops, DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    packet.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_CYCLE_END;
    packet.cmn.flags    = 0;
    packet.cmn.res0     = 0;
    packet.cmn.pkt_type = RFID_PACKET_TYPE_INVENTORY_CYCLE_END;
    packet.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_CYCLE_END;
    macops->cpu.get_msctr(&packet.ms_ctr);

    txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

    /* Check return status */
    if (txret)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory round begin packet
 ******************************************************************************/

int roundBegin(struct macops* macops)
{
    struct hostpkt_inv_rnd_beg packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;

    if (!PACKET_ENABLED(macops, DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    packet.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_BEGIN;
    packet.cmn.flags    = 0;
    packet.cmn.res0     = 0;
    packet.cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_BEGIN;
    packet.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_BEGIN;

    txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

    /* Check return status */
    if (txret)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory round end packet
 ******************************************************************************/

int roundEnd(struct macops* macops)
{
    struct hostpkt_inv_rnd_end packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;

    if (!PACKET_ENABLED(macops, DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    packet.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_END;
    packet.cmn.flags    = 0;
    packet.cmn.res0     = 0;
    packet.cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_END;
    packet.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_END;

    txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

    /* Check return status */
    if (txret)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory round begin diagnostics packet
 ******************************************************************************/

int roundBeginDiag(struct macops* macops,char algo,int sing_params)
{
    struct hostpkt_inv_rnd_beg_diag packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;

    if (!PACKET_ENABLED(macops, INV_ROUND_DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    packet.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_BEGIN_DIAGS;
    packet.cmn.flags    = 0;
    packet.cmn.res0     = 0;
    packet.cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_BEGIN_DIAGS;
    packet.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_BEGIN_DIAGS;

    macops->cpu.get_msctr(&packet.ms_ctr);
    packet.sing_params = sing_params & 0x3fffffff;

    txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

    /* Check return status */
    if (txret)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory round end diagnostics packet
 ******************************************************************************/

int roundEndDiag(struct macops* macops,int currentQ)
{
    int txret;
    unsigned int printProtoDbg,txlen;
    struct hostpkt_inv_rnd_end_diag invrndenddiag;
    struct hostif_txflags txflags;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    if (printProtoDbg) {}

    /*
     * send diagnostics end packet if enabled
     */
    if (!PACKET_ENABLED(macops, INV_ROUND_DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    invrndenddiag.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_END_DIAGS;
    invrndenddiag.cmn.flags    = 0;
    invrndenddiag.cmn.res0     = 0;
    invrndenddiag.cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_END_DIAGS;
    invrndenddiag.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_END_DIAGS;
    macops->cpu.get_msctr(&invrndenddiag.ms_ctr);
    invrndenddiag.querys       = getInvRoundStat(QUERYS);
    invrndenddiag.rn16rcv      = getInvRoundStat(RN16RCV);
    invrndenddiag.rn16to       = getInvRoundStat(RN16TO);
    invrndenddiag.epcto        = getInvRoundStat(EPCTO);
    invrndenddiag.good_reads   = getInvRoundStat(TAGREADS);
    invrndenddiag.crc_failures = getInvRoundStat(EPCCRC);

    txlen = RFID_PACKET_FULL_BYTE_LEN(invrndenddiag.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&invrndenddiag, &txlen, &txflags);

    if(txret != HOSTIF_IO_OK && txret != HOSTIF_IO_TXTO)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Inventory cycle end diagnostics packet
 ******************************************************************************/

int cycleEndDiag(struct macops* macops,int currentQ)
{
    int txret;
    unsigned int printProtoDbg,txlen;
    struct hostpkt_inv_cyc_end_diag invCycEnddiag;
    struct hostif_txflags txflags;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    if (printProtoDbg) {}

    /*
     * send diagnostics end packet if enabled
     */
    if (!PACKET_ENABLED(macops, INV_CYCLE_DIAG_PACKETS_ENABLED))
    {
        return 0;
    }

    invCycEnddiag.cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_CYCLE_END_DIAGS;
    invCycEnddiag.cmn.flags    = 0;
    invCycEnddiag.cmn.res0     = 0;
    invCycEnddiag.cmn.pkt_type = RFID_PACKET_TYPE_INVENTORY_CYCLE_END_DIAGS;
    invCycEnddiag.cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_CYCLE_END_DIAGS;
    invCycEnddiag.querys       = getInvCycleStat(QUERYS);
    invCycEnddiag.rn16rcv      = getInvCycleStat(RN16RCV);
    invCycEnddiag.rn16to       = getInvCycleStat(RN16TO);
    invCycEnddiag.epcto        = getInvCycleStat(EPCTO);
    invCycEnddiag.good_reads   = getInvCycleStat(TAGREADS);
    invCycEnddiag.crc_failures = getInvCycleStat(EPCCRC);

    txlen = RFID_PACKET_FULL_BYTE_LEN(invCycEnddiag.cmn.pkt_len);
    txret = macops->hostif.tx((unsigned char*)&invCycEnddiag, &txlen, &txflags);

    if(txret != HOSTIF_IO_OK && txret != HOSTIF_IO_TXTO)
    {
        return -1;
    }

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }

    return 0;
}

/******************************************************************************
 * Tag inventory packet
 ******************************************************************************/
int xmitInvPkt(struct macops* macops,INT8U *pcEpcCrcSerializedTid,short epcLength,unsigned char access, short tidLength)
{
    struct hostpkt_18k6c_inv *tagInvPacket;
    INT8U packetBuf[256];
    unsigned int pad;
//    struct hostif_txflags txflags;
    unsigned int tagInvLength;
//    int txret;
    INT16S rssi=0;
    unsigned short nb_rssi=0;
    unsigned short wb_rssi=0;
    unsigned short ana=0;
    signed short filterTestValue=0;
    short        totalPayloadLength;  /* in bytes */

    /* If the tag inventory precedes access, and inventory packets during access are
     * disabled, then do not send the tag inventory packet.
     * Do not send the tag inventory packet if the serial debug shell is active.
     */
    if (access && (!PACKET_ENABLED(macops, INV_PACKETS_WITH_ACCESS_ENABLED)))
    {
        return 0;
    }
    else
    {
        /* Collect RSSI Information */
#if RFTC_PER_TAG_RSSI
        nb_rssi = macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES;
        wb_rssi = macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES;
        ana = macops->rftc.rfcomm.rssi_stats.lastANA_RX_GAIN_NORM;
        int A, B, C;
        unsigned int temp_rssi = 0U;
        int rssi_cfg_valid =
            (macops->hostif.loc_rd_reg(MAC_RFTC_PROF_RSSIAVECFG,
                                       &temp_rssi) == 0);
        /*******640k           temp_rssi=0x34 *********/
        /*******400K 300k 250K temp_rssi=0x4C *********/
        /*******80k  160k      temp_rssi=0x5D *********/
        if (rssi_cfg_valid) {
            A = (int)(nb_rssi & 0xffU) - 10 - (int)temp_rssi;
            B = (int)((nb_rssi >> 8) & 0xffU) - 10 - (int)temp_rssi;
            C = (B - A + 5) / 10;
            if (C < 1) {
                C = 0;
            }
            C *= 10;
            rssi = (INT16S)(A + C + 10 - 57);
        }
#endif
        /* 记录真实标签回波；主机侧 RSSI 过滤不应被视为读取失败。 */
        {
            unsigned int afh_epc_bits =
                (epcLength < 0) ? (unsigned int)(-epcLength) :
                                  (unsigned int)epcLength;
            if (afh_epc_bits > 2048U) {
                afh_epc_bits = 2048U;
            }
            update_channel_quality(macops->rftc.rfcomm.inv_channel_index,
                                   1,
                                   (float)rssi,
                                   pcEpcCrcSerializedTid,
                                   afh_epc_bits,
                                   (unsigned int)macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES,
                                   macops->rftc.rfcomm.inv_phase_enable == 1);
        }
        /* RSSI Filtering */
        if (macops->rssiFilterConfig.fld.type > 0)
        {
            unsigned int xmitPacket = 0;
            rssiFilterThreshold_t rssiFilterThreshold = macops->rssiFilterThreshold;

            if (macops->rssiFilterConfig.fld.type == 1)
            {
                filterTestValue = (signed short)nb_rssi;
            }
            else if (macops->rssiFilterConfig.fld.type == 2)
            {
                filterTestValue = (signed short)rssi;
            }

            switch (macops->rssiFilterConfig.fld.option)
            {
            case 0:
                if (filterTestValue <= rssiFilterThreshold.fld.threshold_1)
                {
                    xmitPacket = 1;
                }
                break;
            case 1:
                if (filterTestValue >= rssiFilterThreshold.fld.threshold_1)
                {
                    xmitPacket = 1;
                }
                break;
            case 2:
                if (filterTestValue == rssiFilterThreshold.fld.threshold_1)
                {
                    xmitPacket = 1;
                }
                break;
            case 3:
                if ((filterTestValue >= rssiFilterThreshold.fld.threshold_1) && (filterTestValue <= rssiFilterThreshold.fld.threshold_2))
                {
                    xmitPacket = 1;
                }
                break;
            case 4:
                if ((filterTestValue <= rssiFilterThreshold.fld.threshold_1) || (filterTestValue >= rssiFilterThreshold.fld.threshold_2))
                {
                    xmitPacket = 1;
                }
                break;
            default:
                break;
            }

            if (xmitPacket == 0)
            {
                macops->rssiFilterCount++;
                return 0;
            }
        }

        tagInvPacket               = (struct hostpkt_18k6c_inv*)packetBuf;
        tagInvPacket->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_INVENTORY;
        tagInvPacket->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY;
        tagInvPacket->cmn.res0     = 0;

        tagInvPacket->nb_rssi = nb_rssi;
        if (macops->rftc.rfcomm.inv_other_type == 0)
        {
            tagInvPacket->wb_rssi_other = wb_rssi;
        }
        else if (macops->rftc.rfcomm.inv_other_type == 1)
        {
            tagInvPacket->wb_rssi_other = macops->rftc.rfcomm.inv_logical_antenna;
        }
        else
        {
            tagInvPacket->wb_rssi_other = 0xFF;
        }

        tagInvPacket->ana_ctrl1    = ana;
        tagInvPacket->rssi         = rssi;

#if RFTC_PER_TAG_RSSI
        tagInvPacket->phase        = (macops->rftc.rfcomm.inv_phase_enable == 1) ? macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES : 0;
#else
        tagInvPacket->phase     = (macops->rftc.rfcomm.inv_phase_enable == 1) ? macops->rftc.rfcomm.inv_phase_info & 0x7F : 0;
#endif
        //tagInvPacket->chidx_phyant = (macops->rftc.rfcomm.inv_channel_index & 0x3F) | (macops->rftc.rfcomm.inv_physical_antenna & 0x3) << 6 ;
        tagInvPacket->chidx_phyant = macops->rftc.rfcomm.inv_physical_antenna & 0xF;
        tagInvPacket->chidx_phyant = macops->rftc.rfcomm.inv_channel_index | (tagInvPacket->chidx_phyant<<6);
        if (epcLength < 0)
        {
            tagInvPacket->cmn.flags = 1;
            epcLength = -epcLength;
        }
        else
        {
            tagInvPacket->cmn.flags = 0;
        }

        tagInvPacket->cmn.flags |= macops->rftc.rfcomm.inv_phase_enable << 4;

#if RFTC_PER_TAG_RSSI
        tagInvPacket->cmn.flags |= 1 << 1;
#endif
        /* now setup the serialized TID Data flag */
        if (tidLength)  /* tid exist */
        {
            tagInvPacket->cmn.flags |= 1 << 2;   /* bits 3:2, value 1 means M4 TID (12 bytes) */
        }

        /* clamp length to no more than 528 bits */
        if (epcLength > 2048)
        {
            epcLength=2048;
        }
        epcLength = epcLength >> 3; /* length in bytes */
        tagInvPacket->cmn.epc_len = epcLength;

        totalPayloadLength = epcLength + tidLength;
        memcpy(((u8 *)(&tagInvPacket->inv_data)),pcEpcCrcSerializedTid,totalPayloadLength);
        pad = totalPayloadLength & 0x2;   /* pad is 0 or 2 bytes */

        tagInvPacket->cmn.flags |= pad << 6;

        tagInvPacket->cmn.pkt_len = RFID_PACKET_LEN_MIN_18K6C_INVENTORY+((totalPayloadLength+pad)>>2);
        macops->cpu.get_msctr(&tagInvPacket->ms_ctr);

//        txflags.flags = HOSTTX_BLOCK;
        tagInvLength = RFID_PACKET_FULL_BYTE_LEN(tagInvPacket->cmn.pkt_len);

//        printf("\r\nnb rssi %d, wb rssi %d, rssi %d, phase %d\r\n", tagInvPacket->nb_rssi, tagInvPacket->wb_rssi_other, tagInvPacket->rssi, tagInvPacket->phase);
//        printf("EPC ");
//        for (int i = 0; i < totalPayloadLength; i++)
//            printf("%02X", pcEpcCrcSerializedTid[i]);
//        printf("\r\n");

        hostcmd_tag_inpacket(tagInvPacket, tagInvLength, totalPayloadLength);

        /* Check CW state */
        if (getCWState(macops))
        {
            /* CW is off since out of ttr was detected while sending the host packet.
             * Protocol must return control to protocol scheduler as though protocol
             * detected out of ttr itself.
             */
            return TIME_EXPIRED;
        }
    }

    return 0;
}


/******************************************************************************
 * Tag access packet - fixed length packet case
 ******************************************************************************/

int xmitTagAccPkt(struct macops* macops,struct xmit_tag_access_s* tagAccParams)
{
    struct hostpkt_18k6c_acc *tagAccPacket;
    INT8U packetBuf[80];
//    struct hostif_txflags txflags;
    unsigned int xmitHostDbgPkt=0,xmitHostPkt=0,tagAccLength,i;//txret,txlen,

    /* Flag the need to send a debug access packet when debug access packets are enabled,
     * and the serial debug shell is inactive, and  the packet to send is for debug
     */
    if ((PACKET_ENABLED(macops, ACCESS_DIAG_PACKETS_ENABLED)) && !(tagAccParams->finalAccResult))
    {
        xmitHostDbgPkt = 1;
    }
    /* Flag the need to send an access packet when the serial debug shell is inactive,
     * and the access packet to send is not for debug
     */
    if (tagAccParams->finalAccResult)
    {
        xmitHostPkt = 1;
    }

    if (xmitHostDbgPkt || xmitHostPkt)
    {
        for (i=0; i<sizeof(packetBuf); i++)
        {
            packetBuf[i] = 0;
        }

        tagAccPacket                   = (struct hostpkt_18k6c_acc*)packetBuf;
        tagAccPacket->cmn.pkt_ver      = RFID_PACKET_VER_18K6C_TAG_ACCESS;
        tagAccPacket->cmn.pkt_type     = RFID_PACKET_TYPE_18K6C_TAG_ACCESS;
        tagAccPacket->command          = tagAccParams->accessCmd;
        tagAccPacket->cmn.flags        = tagAccParams->flags;
        tagAccPacket->tag_error_code   = tagAccParams->tagErrCode;
        tagAccPacket->prot_error_code  = tagAccParams->macErrCode;
        tagAccPacket->write_word_count = tagAccParams->writeCnt;

        tagAccPacket->cmn.pkt_len  = RFID_PACKET_LEN_MIN_18K6C_TAG_ACCESS;

        macops->cpu.get_msctr(&tagAccPacket->ms_ctr);
		tagAccLength = RFID_PACKET_FULL_BYTE_LEN(tagAccPacket->cmn.pkt_len);
		
        hostcmd_tagacc_inpacket(tagAccPacket, tagAccLength, NULL, 0);		//���˶�ָ���������

        /* Check CW state */
        if (getCWState(macops))
        {
            /* CW is off since out of ttr was detected while sending the host packet.
             * Protocol must return control to protocol scheduler as though protocol
             * detected out of ttr itself.
             */
            return TIME_EXPIRED;
        }
    }

    return 0;
}


/******************************************************************************
 * Tag access packet - variable length packet for case of Read command
 ******************************************************************************/
int xmitTagRdAccPkt(struct macops* macops, struct xmit_tag_read_access_s* tagRdAccParams)
{
    struct hostpkt_18k6c_acc *tagAccPacket;
    unsigned char packetBuf[532];

//    struct hostif_txflags txflags;
    unsigned int packetLen,rdAccLen,i;	//txret = 0,txlen,

    for (i=0; i<sizeof(packetBuf); i++)
    {
        packetBuf[i] = 0;
    }
    if (tagRdAccParams->length > 512)
    {
        /* clamp size to 512 bytes */
        tagRdAccParams->length = 512;
    }
	
	rdAccLen = tagRdAccParams->length;
	
    tagAccPacket = (struct hostpkt_18k6c_acc*)packetBuf;
    tagAccPacket->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_TAG_ACCESS;
    tagAccPacket->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_TAG_ACCESS;
    tagAccPacket->command = tagRdAccParams->accessCmd;
    /* This function is only used to send valid read data to the host, so simply write length to the flags param */
    tagAccPacket->cmn.flags = ((4-(tagRdAccParams->length&3))&3)<<6; /* calculate number of added bytes to next dword */

    for (i=0; i<tagRdAccParams->length; i++)
    {
        packetBuf[i+sizeof(RFID_PACKET_18K6C_TAG_ACCESS)-4] = tagRdAccParams->tagData[i];
    }
	
    tagRdAccParams->length = (tagRdAccParams->length+3)>>2;     /* convert length in bytes to length in dwords */
    tagAccPacket->cmn.pkt_len  = RFID_PACKET_LEN_MIN_18K6C_TAG_ACCESS + tagRdAccParams->length;

    macops->cpu.get_msctr(&tagAccPacket->ms_ctr);
	
	packetLen = RFID_PACKET_FULL_BYTE_LEN(tagAccPacket->cmn.pkt_len);
	
    hostcmd_tagacc_inpacket(tagAccPacket, packetLen, tagRdAccParams->tagData, rdAccLen);

    /* Check CW state */
    if (getCWState(macops))
    {
        /* CW is off since out of ttr was detected while sending the host packet.
         * Protocol must return control to protocol scheduler as though protocol
         * detected out of ttr itself.
         */
        return TIME_EXPIRED;
    }


    return 0;
}
