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
//-----------------------------------------------------------------------------
// Routines to support rftc communcation.
//-----------------------------------------------------------------------------

#include <mac.h>
#include "rftc_comm.h"


static uint32_t  MAX_PC_EPC_LEN = 290;//290
static uint32_t  MAX_READ_LEN   = 568;// 64 bytes

#define RX_RESP_ERROR          41
#define RX_RESP_ERRCODE        40

#define MAX_TIME_TO_WAIT_US		50000

uint8_t led_on_flag = 0;
uint8_t led_flash_flag = 0;
uint16_t led_ctrl_handle = 0;
//-----------------------------------------------------------------------------
// EXTERNAL SYMBOLS
//-----------------------------------------------------------------------------
int rftc_tx_buffer_preproc_7k(unsigned short * bitlen, unsigned char *pBuf);

//-----------------------------------------------------------------------------
// GLOBAL SYMBOLS
//-----------------------------------------------------------------------------
static struct macops* rftc_comm_macops;

int rftc_wait_t2(unsigned short usTimeout)
{
    int retval = 0;

    retval = rftc_comm_macops->cpu.delay_us(usTimeout);

    return retval;
}

int rftc_tx_preamble(void)
{
    int retval = 0;
    unsigned short regTxcfg, regFlag2;
    unsigned short prelen;

    if ((retval = rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg)) != 0) {
        return retval;
    }

    if(regTxcfg & 0x0080)
        prelen = 4;
    else
        prelen = 7;

    /* wait tx complete */
    if(regTxcfg & 0x2) {
        do {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regFlag2);
        } while ((regFlag2 & 0x4000) == 0);
        regTxcfg &= 0xFFFD; // autosendpreamble时fir_en有时不能自动清零
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg)) != 0) {
            return retval;
        }
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8377);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_TXFIF, 0x8000);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0377);
    
    /* calibrate tx filter */
    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0)) != 0) {
        return retval;
    }

    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, prelen)) != 0) {
        return retval;
    }

    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x22)) != 0) {
        return retval;
    }

    regTxcfg &= 0xF4FF;
    regTxcfg |= 0x080B;
    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg)) != 0) {
        return retval;
    }

    return retval;
}

int rftc_tx_framesync(void)
{
    int retval = 0;
    unsigned short regTxcfg, regFlag2;
    unsigned short framelen;

    if ((retval = rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg)) != 0) {
        return retval;
    }

    if(regTxcfg & 0x0080)
        framelen = 3;
    else
        framelen = 5;

    /* wait tx complete */
    if(regTxcfg & 0x2) {
        do {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regFlag2);
        } while ((regFlag2 & 0x4000) == 0);
        regTxcfg &= 0xFFFD; // autosendpreamble时fir_en有时不能自动清零
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg)) != 0) {
            return retval;
        }
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8377);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_TXFIF, 0x8000);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0377);
    
    /* calibrate tx filter */
    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0)) != 0) {
        return retval;
    }

    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, framelen)) != 0) {
        return retval;
    }

    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x22)) != 0) {
        return retval;
    }

    regTxcfg &= 0xF4FF;
    regTxcfg |= 0x080B;
    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg)) != 0) {
        return retval;
    }

    return retval;
}


int rftc_tx_buffer(unsigned short bitlen, unsigned char *pBuf, unsigned short flags)
{
    int retval = 0;
    int fifoAvailCount;
    unsigned short fifoUsedCount;
    unsigned short data, intFlag2;
    unsigned int startTickCnt;
    unsigned short wholeWordsToSend;
    unsigned char singleBitsToSend;
    unsigned int timeStamp = 0;
    unsigned short regTxcfg;

    wholeWordsToSend = bitlen >> 4;
    singleBitsToSend = bitlen & 0xF;
    if(singleBitsToSend > 0) wholeWordsToSend++;

    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, bitlen)) != 0) {
        return retval;
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);

    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);

    fifoAvailCount = 0;
    while((wholeWordsToSend > 0) && (rftc_comm_macops->cpu.diff_us(startTickCnt) < 20000))
    {
        if(fifoAvailCount < 4) {
            rftc_comm_macops->cpu.get_lltimer(&timeStamp);
            do {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_TXFIF, &fifoUsedCount);
                fifoUsedCount &= 0xf;
            } while((fifoUsedCount >= 8) && (rftc_comm_macops->cpu.diff_ms(timeStamp) < MAX_TIME_TO_WAIT));
            fifoAvailCount = 15 - fifoUsedCount;
        }
        data = (pBuf[0] << 8) | pBuf[1];
        pBuf += 2;
        rftc_comm_macops->FM13RDif.wr_reg(0x0800, data);
        wholeWordsToSend--;
        fifoAvailCount--;
    }

    if(wholeWordsToSend > 0)
    {
        retval = RFTC_ERR_TXRF_BYTE_FAILED;
        goto exit;
    }

    rftc_comm_macops->cpu.get_lltimer(&timeStamp);
    do {
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &intFlag2);
    } while(((regTxcfg & 0x2) && (intFlag2 & 0x4000) == 0) && (rftc_comm_macops->cpu.diff_us(timeStamp) < MAX_TIME_TO_WAIT_US));

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 4); //default queryrep

    if (rftc_comm_macops->cpu.diff_us(timeStamp) >= MAX_TIME_TO_WAIT_US)
    {
        retval = RFTC_ERR_WAIT_ISR_TIMEOUT;
        goto exit;
    }

exit:
    if ((retval = rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg)) != 0) {
        return retval;
    }
    regTxcfg &= 0xFFF9; // or 0xFFFD
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, intFlag2 & 0xE000);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24);
    return retval;
}



int rftc_tx_random(void)
{
    int retval = 0;

    // TODO:
    return retval;
}

int rftc_initialize_query_params(void)
{
    int retval = 0;
    unsigned int nProfileConfig;
    unsigned int nVarTc;
    unsigned int nVarT2Delay;
    unsigned int nMinTotalT2Delay;
    unsigned int nRXDelay;
    unsigned int nMillerNum;
    unsigned int nDR;
    unsigned int nRTCal;
    unsigned int nT2RLinkFreq;
    unsigned int nVarT4Delay;
    unsigned int T1delay,Trext;

#if RFTC_PER_TAG_RSSI
    unsigned int nRssiAveCfg;
#endif /* #if RFTC_PER_TAG_RSSI */

    unsigned int nInventoryPacketControl;
    unsigned int nControl;

    if ((retval = rftc_comm_macops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, rftc_comm_macops->rftc.activeLinkProfile)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_CFG, &nProfileConfig)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TARI, &nVarTc)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_VART2DELAY, &nVarT2Delay)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_MINTOTT2DELAY, &nMinTotalT2Delay)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_RXDELAY, &nRXDelay)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_MILLERNUM, &nMillerNum)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_DIVIDERATIO, &nDR)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }

    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_RTCAL, &nRTCal)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }

    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_T2RLINKFREQ, &nT2RLinkFreq)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }

    // Min T4 Delay = 2 * RTcal (Add 1 for margin).
    nVarT4Delay = ((nRTCal * 2) / 1000) + 1;

#if RFTC_PER_TAG_RSSI
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_RSSIAVECFG, &nRssiAveCfg)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }
#endif /* #if RFTC_PER_TAG_RSSI */

    nProfileConfig = nProfileConfig & RFTC_LINKPROF_CFG_FLAG_ALL;
    rftc_comm_macops->rftc.rfcomm.profile_config = (unsigned short)nProfileConfig;
    rftc_comm_macops->rftc.rfcomm.VarT2_delay = (unsigned short)nVarT2Delay;
    rftc_comm_macops->rftc.rfcomm.MinTotalT2_delay = (unsigned short)nMinTotalT2Delay;
    rftc_comm_macops->rftc.rfcomm.RX_delay = (unsigned short)nRXDelay;
    rftc_comm_macops->rftc.rfcomm.Miller_Num = (unsigned short)nMillerNum;
    rftc_comm_macops->rftc.rfcomm.DR = (unsigned short)nDR;
    rftc_comm_macops->rftc.rfcomm.RTCal = nRTCal;
    rftc_comm_macops->rftc.rfcomm.VarT4_delay = nVarT4Delay;
    rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay = ( (1 << nMillerNum)* 1000 * 1000) / nT2RLinkFreq;

    //(BLF = 1/Tpri = DR/TRcal) 滤波器 + 3个字符
    //MAX(RTcal,10Tpri × (1 + |FT|) + 2μs )
    T1delay = MAX( rftc_comm_macops->rftc.rfcomm.RTCal,(10*rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay/(1<<rftc_comm_macops->rftc.rfcomm.Miller_Num)) * (1220) + 2);
    Trext = (rftc_comm_macops->rftc.rfcomm.DR >> 1) & 1;

    if(rftc_comm_macops->rftc.rfcomm.Miller_Num > 0)
    {
        if(Trext == 1)
        {
            rftc_comm_macops->rftc.rfcomm.usPreambleTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(16 + 6 + 3 ) + T1delay/1000 ;
            rftc_comm_macops->rftc.rfcomm.usPNTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(16 + 3) + T1delay/1000 ;
        }

        if(Trext == 0)
        {
            rftc_comm_macops->rftc.rfcomm.usPreambleTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(4 + 6 + 3) + T1delay/1000 ;
            rftc_comm_macops->rftc.rfcomm.usPNTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(4 + 3) + T1delay/1000 ;
        }
    }
    else if(rftc_comm_macops->rftc.rfcomm.Miller_Num == 0)
    {
        if(Trext == 1)
        {
            rftc_comm_macops->rftc.rfcomm.usPreambleTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(12 + 6 + 3 ) + T1delay/1000 + 20;
            rftc_comm_macops->rftc.rfcomm.usPNTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(12 + 3) + T1delay/1000 + 20;
        }

        if(Trext == 0)
        {
            rftc_comm_macops->rftc.rfcomm.usPreambleTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(4 + 6 + 3) + T1delay/1000 ;
            rftc_comm_macops->rftc.rfcomm.usPNTimeout = rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay*(4 + 3) + T1delay/1000 ;
        }
    }
    rftc_comm_macops->dbg.pr_ser("calc usPreambleTimeout = %d\r\n",rftc_comm_macops->rftc.rfcomm.usPreambleTimeout);
    rftc_comm_macops->dbg.pr_ser("calc usPNTimeout = %d\r\n",rftc_comm_macops->rftc.rfcomm.usPNTimeout);

    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &rftc_comm_macops->rftc.rfcomm.usPreambleTimeout);
    rftc_comm_macops->rftc.rfcomm.usPreambleTimeout >>= 16;
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &rftc_comm_macops->rftc.rfcomm.usPNTimeout);
    rftc_comm_macops->rftc.rfcomm.usPNTimeout >>= 4;
    rftc_comm_macops->rftc.rfcomm.usPNTimeout &= 0xFFF;

    rftc_comm_macops->dbg.pr_ser("profile usPreambleTimeout_reg = %d\r\n",rftc_comm_macops->rftc.rfcomm.usPreambleTimeout);
    rftc_comm_macops->dbg.pr_ser("profile usPNTimeout_reg = %d\r\n",rftc_comm_macops->rftc.rfcomm.usPNTimeout);
#ifdef SUPPORT_29K
    rftc_comm_macops->rftc.rfcomm29k.profile_config   = (unsigned short)nProfileConfig;
    rftc_comm_macops->rftc.rfcomm29k.VarT2_delay      = (unsigned short)nVarT2Delay;
    rftc_comm_macops->rftc.rfcomm29k.MinTotalT2_delay = (unsigned short)nMinTotalT2Delay;
    rftc_comm_macops->rftc.rfcomm29k.RX_delay         = (unsigned short)nRXDelay;
    rftc_comm_macops->rftc.rfcomm29k.Miller_Num       = (unsigned short)nMillerNum;
    rftc_comm_macops->rftc.rfcomm29k.DR               = (unsigned short)nDR;
    rftc_comm_macops->rftc.rfcomm29k.RTCal            = nRTCal;
    rftc_comm_macops->rftc.rfcomm29k.VarT4_delay      = 3*nVarTc / 1000;
#endif
#if RFTC_PER_TAG_RSSI
    rftc_comm_macops->rftc.rfcomm.RssiAveCfg = (unsigned short)nRssiAveCfg;
#ifdef SUPPORT_29K
    rftc_comm_macops->rftc.rfcomm29k.RssiAveCfg       = (unsigned short)nRssiAveCfg;
#endif
#ifdef SUPPORT_6B
    rftc_comm_macops->rftc.rfcomm6b.RssiAveCfg        = (unsigned short)nRssiAveCfg;
#endif
#endif /* #if RFTC_PER_TAG_RSSI */

    // Inventory Packet Control
    if ((retval = rftc_comm_macops->hostif.loc_rd_reg(HST_INVENTORY_PACKET_CONTROL, &nInventoryPacketControl)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }

    // Inventory Packet Control - Info Option
    nControl = nInventoryPacketControl & 0xFFFF;

    if ( nControl == 1 )
    {
        rftc_comm_macops->rftc.rfcomm.inv_other_type = 1;
#ifdef SUPPORT_29K
        rftc_comm_macops->rftc.rfcomm29k.inv_other_type = 1;
#endif
#ifdef SUPPORT_6B
        rftc_comm_macops->rftc.rfcomm6b.inv_other_type  = 1;
#endif
    }
    else
    {
        rftc_comm_macops->rftc.rfcomm.inv_other_type = 0;
#ifdef SUPPORT_29K
        rftc_comm_macops->rftc.rfcomm29k.inv_other_type = 0;
#endif
#ifdef SUPPORT_6B
        rftc_comm_macops->rftc.rfcomm6b.inv_other_type  = 0;
#endif
    }

    // Inventory Packet Control - Phase Enable
    nControl = nInventoryPacketControl >> 16 & 0x3;

    if (nControl == 1)
    {
        rftc_comm_macops->rftc.rfcomm.inv_phase_enable = 0;
#ifdef SUPPORT_29K
        rftc_comm_macops->rftc.rfcomm29k.inv_phase_enable = 0;
#endif
    }
    else
    {
        rftc_comm_macops->rftc.rfcomm.inv_phase_enable = 1;
#ifdef SUPPORT_29K
        rftc_comm_macops->rftc.rfcomm29k.inv_phase_enable = 1;
#endif
#ifdef SUPPORT_6B
        rftc_comm_macops->rftc.rfcomm6b.inv_phase_enable  = 1;
#endif
    }

    rftc_comm_macops->rftc.rfcomm.inv_phase_info = 0xFF;
    rftc_comm_macops->rftc.rfcomm.inv_channel_index = 0x3F;
    rftc_comm_macops->rftc.rfcomm.inv_logical_antenna = 0xFF;
    rftc_comm_macops->rftc.rfcomm.inv_physical_antenna = 0x3;
#ifdef SUPPORT_29K
    rftc_comm_macops->rftc.rfcomm29k.inv_phase_info       = 0xFF;
    rftc_comm_macops->rftc.rfcomm29k.inv_channel_index    = 0x3F;
    rftc_comm_macops->rftc.rfcomm29k.inv_logical_antenna  = 0xFF;
    rftc_comm_macops->rftc.rfcomm29k.inv_physical_antenna = 0x3;
#endif
#ifdef SUPPORT_6B
    rftc_comm_macops->rftc.rfcomm6b.inv_phase_info        = 0xFF;
    rftc_comm_macops->rftc.rfcomm6b.inv_channel_index     = 0x3F;
    rftc_comm_macops->rftc.rfcomm6b.inv_logical_antenna   = 0xFF;
    rftc_comm_macops->rftc.rfcomm6b.inv_physical_antenna  = 0x3;
#endif
#if RFTC_PER_TAG_RSSI
    retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, rftc_comm_macops->rftc.rfcomm.RssiAveCfg);
#endif /* #if RFTC_PER_TAG_RSSI */

    return retval;
}
#ifdef SUPPORT_29K
// hardware crc5, reg D20->bit1:0 = 00
int rftc_rx_rn11_hcrc5(unsigned short usTimeout, unsigned short *pRN16, unsigned short flags, unsigned char session)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short bitsReceived = 0;
    unsigned short miState1, miState2;
    unsigned short selRxFifo, fifoCnt;
    unsigned short regIntflag2;
    unsigned short skipAckSendQrep = 0;
    unsigned short rxTimeoutOccured = 0;

    unsigned int autoTxPreamble = 0;
    unsigned int patternTimeout;

    /* Check auto tx preamble */
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &autoTxPreamble);
    autoTxPreamble &= 0x2;

    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0002);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, 0x10);

    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80 | autoTxPreamble);

    bitsReceived = 0;
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &patternTimeout);
    patternTimeout >>= 16;

    /* Skip ACK Flag not set, proceed with RN16 receive */
    if ((flags & FLAG_RXRN16_SENDACK) && (skipAckSendQrep == 0))
    {
        /* Continue Rx until bits received, Rx Timeout or failsafe timer expires */
        while ((rxTimeoutOccured == 0) && (rftc_comm_macops->cpu.diff_us(startTickCnt) < usTimeout))
        {
            //rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);
            if((miState1 & 0x2A00) == 0x2200) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, pRN16);
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState1 & 0x2A) == 0x22) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, pRN16);
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x2A00) == 0x2200) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, pRN16);
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x2A) == 0x22) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, pRN16);
                    bitsReceived += 16;
                    break;
                }
            }

            //if(regIntflag2 & 0x1000) rxTimeoutOccured = 1;
//            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > patternTimeout)
//            {
//                if(((miState1 & 0x0404) == 0) && ((miState2 & 0x0404) == 0))
//                {
//                    rxTimeoutOccured = 1;
//                }
//            }
        }

        if(bitsReceived >= 16)
        {
            /* send preamble */
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm29k.VarT2_delay);
            if(autoTxPreamble == 0) {
                rftc_tx_framesync();
            }
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 18);
            /* send ack */
            rftc_comm_macops->FM13RDif.wr_reg(0x0800, 0x4000 | *pRN16>>2);
            rftc_comm_macops->FM13RDif.wr_reg(0x0800, *pRN16 << 14);

            unsigned int timeStamp = 0;
            rftc_comm_macops->cpu.get_lltimer(&timeStamp);
            do {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
            } while(((regIntflag2 & 0x4000) == 0) && (rftc_comm_macops->cpu.diff_us(timeStamp) < MAX_TIME_TO_WAIT_US));

            return retval;
        }
    }

    if(((miState1 & 0x2600) == 0x2400) || ((miState1 & 0x26) == 0x24) || ((miState2 & 0x2600) == 0x2400) || ((miState2 & 0x26) == 0x24))
    {
        retval = -10;
    }
    else
    {
        retval = 1;
    }

    if (flags & FLAG_RXRN16_SENDQREP) {
        unsigned char qrep[1];
        //rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
        //rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);
        rftc_wait_t2(rftc_comm_macops->rftc.rfcomm29k.VarT2_delay);
        rftc_tx_framesync();
        if(session < 4) {
            qrep[0] = session << 4;
            rftc_tx_buffer(4, qrep, 0);
        } else {
            qrep[0] = 0;
            rftc_tx_buffer(2, qrep, 0);
        }
        rftc_wait_t2(10);
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);
    return retval; // timeout
}
#endif




#define DEC_SEL 0xF0  //0xF0=4ch, 0x80=489, 0x70=446
// reg D20->bit1:0 = 01
int rftc_rx_rn16(unsigned short usTimeout, unsigned short *pRN16, unsigned short flags, unsigned char session)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short bitsReceived = 0;
    unsigned short miState1, miState2;
    unsigned short selRxFifo, fifoCnt;
    unsigned short data;

    unsigned short regIntflag2;
    unsigned short skipAckSendQrep = 0;
    unsigned short rxTimeoutOccured = 0;
    unsigned int autoSendPreamble = 0;
    unsigned short regTxcfg;

    /* Check for RX Timeout.
     * This is an indication of Host If Tx Saturation delay or other delay.
     * If the receive window was missing, send query rep instead and continue.
     */
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
    if ((regIntflag2 & 0x1000) && (flags & FLAG_RXRN16_SENDACK))
    {
        skipAckSendQrep = 1;
        flags |= FLAG_RXRN16_SENDQREP;
    }
    
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &autoSendPreamble);
    autoSendPreamble &= 0x2;
    
    //if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    //{
    //    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
    //        return retval;
    //    }
    //}
    //if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    //{
    //    if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
    //        return retval;
    //    }
    //}
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    //rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);
    
    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, DEC_SEL | autoSendPreamble); //0xF0 640K
    
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, 0x10);

    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(regTxcfg & 0x0080)
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, 3);
    else
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, 5);
    
    bitsReceived = 0;
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    usTimeout = rftc_comm_macops->rftc.rfcomm.usPreambleTimeout + rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay *(16 + 1);
    /* Skip ACK Flag not set, proceed with RN16 receive */
    if ((flags & FLAG_RXRN16_SENDACK) && (skipAckSendQrep == 0))
    {
        /* Continue Rx until bits received, Rx Timeout or failsafe timer expires */
        while ((rxTimeoutOccured == 0) && (rftc_comm_macops->cpu.diff_us(startTickCnt) < usTimeout))
        {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);// fm0只有489一路
            //rftc_comm_macops->dbg.pr_ser("!!!!!!!\n miState = 0x%X, 0x%X\r\n",miState1, miState2);
          
            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPreambleTimeout)
            {
                if(((miState1 & 0x0404) == 0) && ((miState2 & 0x0404) == 0))
                {
                    retval = 1;  // timeout
                    rxTimeoutOccured = 1;
                }
            }
            
            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPNTimeout)
            {
                if(((miState1 & 0x4040) == 0) && ((miState2 & 0x4040) == 0))
                {
                    retval = 1;  // timeout
                    rxTimeoutOccured = 1;
                }
            }
            
            if((miState1 & 0x6C00) == 0x6400) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    *pRN16 = data;
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState1 & 0x6C) == 0x64) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    *pRN16 = data;
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x6C00) == 0x6400) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    *pRN16 = data;
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x6C) == 0x64) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    *pRN16 = data;
                    bitsReceived += 16;
                    break;
                }
            }

            if(regIntflag2 & 0x1000) rxTimeoutOccured = 1;
        }

        if(bitsReceived >= 16)
        {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
            /* send preamble */
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
            if(autoSendPreamble == 0) {
                rftc_tx_framesync();
            } else {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                //rftc_comm_macops->tildenif.wr_reg(FM489_REG_DCOC_CTL1, 0x22);
            }
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 18);
            /* send ack */
            rftc_comm_macops->FM13RDif.wr_reg(0x0800, 0x4000 | *pRN16>>2);
            rftc_comm_macops->FM13RDif.wr_reg(0x0800, *pRN16 << 14);
            unsigned int timeStamp = 0;
            rftc_comm_macops->cpu.get_lltimer(&timeStamp);
            do {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
            } while ((regTxcfg & 0x2) && ((regIntflag2 & 0x4000) == 0) && (rftc_comm_macops->cpu.diff_us(timeStamp) < MAX_TIME_TO_WAIT_US));
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, regIntflag2 & 0xE000);
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 4);
            //rftc_comm_macops->dbg.pr_ser("!!!!!!!\RN16 = 0x%X, %d\r\n",*pRN16, retval);
            return retval;
        }
    }

    if (flags & FLAG_RXRN16_SENDQREP ) {
        unsigned char qrep[1];
        qrep[0] = session << 4;
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
        rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
        if(autoSendPreamble == 0) {
            rftc_tx_framesync();
        } else {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
            //rftc_comm_macops->tildenif.wr_reg(FM489_REG_DCOC_CTL1, 0x22);
        }
        rftc_tx_buffer(4, qrep, 0);
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);
    return 1; // timeout
}
#ifdef SUPPORT_29K
// software crc5, reg D20->bit1:0 = 01
int rftc_rx_rn11_scrc5(unsigned short usTimeout, unsigned short *pRN16, unsigned short flags, unsigned char session)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short bitsReceived = 0;
    unsigned short miState1, miState2;
    unsigned short selRxFifo, fifoCnt;
    unsigned short data;
    int crcOk = 0;

    unsigned short regIntflag2;
    unsigned short skipAckSendQrep = 0;
    unsigned short rxTimeoutOccured = 0;
    unsigned int autoTxPreamble = 0;
    unsigned short regTxcfg;

     /* Check for RX Timeout.
     * This is an indication of Host If Tx Saturation delay or other delay.
     * If the receive window was missing, send query rep instead and continue.
     */
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
    if ((regIntflag2 & 0x1000) && (flags & FLAG_RXRN16_SENDACK))
    {
       skipAckSendQrep = 1;
       flags |= FLAG_RXRN16_SENDQREP;
    }
    
    /* Check auto tx preamble */
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &autoTxPreamble);
    autoTxPreamble &= 0x2;

//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
//            return retval;
//        }
//    }
//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
//            return retval;
//        }
//    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
//    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);

    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0xF0 | autoTxPreamble);
    
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, 0x10);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 0); // next error length

    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);

    bitsReceived = 0;
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);

    usTimeout = rftc_comm_macops->rftc.rfcomm.usPreambleTimeout + rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay *(16 + 1);
    /* Skip ACK Flag not set, proceed with RN16 receive */
    if ((flags & FLAG_RXRN16_SENDACK) && (skipAckSendQrep == 0))
    {
        /* Continue Rx until bits received, Rx Timeout or failsafe timer expires */
        while ((rxTimeoutOccured == 0) && (rftc_comm_macops->cpu.diff_us(startTickCnt) < usTimeout))
        {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);

            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPreambleTimeout)
            {
                if( ((miState1 & 0x0400) != 0x0400) && ((miState1 & 0x0004) != 0x0004) && ((miState2 & 0x0400) != 0x0400) && ((miState2 & 0x0004) != 0x0004) )
                {
                    //rftc_comm_macops->dbg.pr_ser("PreambleTimeout = %d\r\n",rftc_comm_macops->cpu.diff_us(startTickCnt));
                    retval = 1;  // timeout
                    rxTimeoutOccured = 1;
                }
            }

            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPNTimeout)
            {
                if( ((miState1 & 0x4000) != 0x4000) && ((miState1 & 0x0040) != 0x0040) && ((miState2 & 0x4000) != 0x4000) && ((miState2 & 0x0040) != 0x0040) )
                {
                    //rftc_comm_macops->dbg.pr_ser("usPNTimeout = %d\r\n",rftc_comm_macops->cpu.diff_us(startTickCnt));
                    retval = 1;  // timeout
                    rxTimeoutOccured = 1;
                }
            }

            if((miState1 & 0x6C00) == 0x6400) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    if(crc5_table[data>>5] == (data&0x1f))
                    {
                        *pRN16 = data;
                        crcOk = 1;
                    }
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState1 & 0x6C) == 0x64) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    if(crc5_table[data>>5] == (data&0x1f))
                    {
                        *pRN16 = data;
                        crcOk = 1;
                    }
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x6C00) == 0x6400) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    if(crc5_table[data>>5] == (data&0x1f))
                    {
                        *pRN16 = data;
                        crcOk = 1;
                    }
                    bitsReceived += 16;
                    break;
                }
            }
            if((miState2 & 0x6C) == 0x64) {
                rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &selRxFifo);
                fifoCnt = selRxFifo & 0xF;
                if(fifoCnt > 0)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    if(crc5_table[data>>5] == (data&0x1f))
                    {
                        *pRN16 = data;
                        crcOk = 1;
                    }
                    bitsReceived += 16;
                    break;
                }
            }

            if(regIntflag2 & 0x1000) rxTimeoutOccured = 1;
//            if(rftc_comm_macops->cpu.diff_us(startTickCnt) > patternTimeout)
//            {
//                if(((miState1 & 0x0404) == 0) && ((miState2 & 0x0404) == 0))
//                {
//                    rxTimeoutOccured = 1;
//                }
//            }
        }

        if(bitsReceived >= 16)
        {
            if(crcOk)
            {
                if (flags & FLAG_RXRN16_SENDACK)
                {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                    /* send preamble */
                    rftc_wait_t2(rftc_comm_macops->rftc.rfcomm29k.VarT2_delay);
                    if(autoTxPreamble == 0) {
                        rftc_tx_framesync();
                    } else {
                        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                    }
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 18);
                    /* send ack */
                    rftc_comm_macops->FM13RDif.wr_reg(0x0800, 0x4000 | *pRN16>>2);
                    rftc_comm_macops->FM13RDif.wr_reg(0x0800, *pRN16 << 14);

                    unsigned int timeStamp = 0;
                    rftc_comm_macops->cpu.get_lltimer(&timeStamp);
                    do {
                        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
                        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
                    } while ((regTxcfg & 0x2) && ((regIntflag2 & 0x4000) == 0) && (rftc_comm_macops->cpu.diff_us(timeStamp) < MAX_TIME_TO_WAIT_US));
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, regIntflag2 & 0xE000);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_TXLEN, 0);
                }
                return retval;
            }
            else
            {
                retval = -10; // crc5 error
            }
        }
        else
        {
            retval = 1;  // timeout
            if(((miState1 & 0x0808) != 0) || ((miState2 & 0x0808) != 0))
            {
                retval = -10; // crc5 error
            }

        }

    }

    autoTxPreamble = 0; // timeout need to disable auto tx
    if (flags & FLAG_RXRN16_SENDQREP) {
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
        rftc_wait_t2(rftc_comm_macops->rftc.rfcomm29k.VarT2_delay);
        if(autoTxPreamble == 0) {
            rftc_tx_framesync();
        } else {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
        }
        unsigned char qrep[1];
        if(session < 4) {
            qrep[0] = session << 4;
            rftc_tx_buffer(4, qrep, 0);
        } else {
            qrep[0] = 0;
            rftc_tx_buffer(2, qrep, 0);
        }
        rftc_wait_t2(10);
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);
    //rftc_comm_macops->dbg.pr_ser("miState1= 0x%x miState2= 0x%x retval = %d\r\n",miState1,miState2,retval);
    return retval;
}
#endif

int rftc_rx_pcepccrc16(unsigned short usTimeout, unsigned char *pBuf, unsigned short *bitlen, int flags, unsigned char session, unsigned short rn16)
{
    int retval = 0;
    unsigned int startTickCnt, elapsedTime;
    unsigned short rxTimeoutOccured = 0;
    unsigned short maxRxBits;
    unsigned short bitsReceived = 0;
    unsigned short rxfifo1, rxfifo2, rxfifo3, rxfifo4;
    unsigned char fifoCnt;
    unsigned short miState1, miState2;
    unsigned short data;
    unsigned char rxbuf1[66], rxbuf2[66], rxbuf3[66], rxbuf4[66];
    int index1, index2, index3, index4;
    unsigned char qrep[2], nak[2];
    unsigned char reqRN[5];
    unsigned short crc;
    int i;
    unsigned int autoSendPreamble = 0;
    unsigned short regTxcfg;
    unsigned int rssiBegin = 0;
    uint8_t ack[3] = {0x40, 0x00, 0x00};

    rftc_comm_macops->hostif.loc_rd_reg(HST_MAX_PC_EPC_LEN,&MAX_PC_EPC_LEN);
    maxRxBits = MAX_PC_EPC_LEN;
    usTimeout = rftc_comm_macops->rftc.rfcomm.usPreambleTimeout + rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay *(MAX_PC_EPC_LEN + 1);
    //rftc_comm_macops->dbg.pr_ser("usTimeout = %d\r\n",usTimeout);
//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
//            return retval;
//        }
//    }
//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
//            return retval;
//        }
//    }
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &autoSendPreamble);
    autoSendPreamble &= 0x2;
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    //rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0002);
    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, DEC_SEL | autoSendPreamble); //0xF0
    
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, MAX_PC_EPC_LEN);

    index1 = 0;
    index2 = 0;
    index3 = 0;
    index4 = 0;

#if RFTC_PER_TAG_RSSI
    rssiBegin = 0;
    rftc_comm_macops->FM13RDif.wr_reg(0x0E73, 0x0000);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x04F0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x000F);
    rftc_comm_macops->FM13RDif.wr_reg(0x0E73, 0x1400);
#endif /* #if RFTC_PER_TAG_RSSI */
    
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(regTxcfg & 0x0080)
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, 3);
    else
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_TX_PRE_SYNC_LEN, 5);
    
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    elapsedTime = 0;
    qrep[0] = session << 4;
    while((rxTimeoutOccured == 0)&&(bitsReceived < maxRxBits) && (elapsedTime < usTimeout))
    {
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
        if(rxfifo1 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
            rxbuf1[index1++] = data>>8;
            rxbuf1[index1++] = data;
            if(index1 == 2) {
                //maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                maxRxBits = (data>>11)*16 + 32;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo2 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
            rxbuf2[index2++] = data>>8;
            rxbuf2[index2++] = data;
            if(index2 == 2) {
                //maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                maxRxBits = (data>>11)*16 + 32;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo3 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
            rxbuf3[index3++] = data>>8;
            rxbuf3[index3++] = data;
            if(index3 == 2) {
                //maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                maxRxBits = (data>>11)*16 + 32;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo4 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
            rxbuf4[index4++] = data>>8;
            rxbuf4[index4++] = data;
            if(index4 == 2) {
                //maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                maxRxBits = (data>>11)*16 + 32;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        
        //if((index1 > 64) || (index2 > 64) || (index3 > 64) || (index4 > 64))
        //{
        //    bitsReceived = 512;
        //    retval = 2; // overflow
        //    break;
        //}

        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);

        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPreambleTimeout)
        {
            if(((miState1 & 0x0404) == 0) && ((miState2 & 0x0404) == 0))
            {
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }
        
        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPNTimeout)
        {
            if(((miState1 & 0x4040) == 0) && ((miState2 & 0x4040) == 0))
            {
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }

        if(miState1 & 0x1000) {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
            if(autoSendPreamble == 0) {
                rftc_tx_framesync();
            } else {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_tx_buffer(4, qrep, 0);
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                reqRN[0] = RFID_18K6C_REQRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }


            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
            fifoCnt = rxfifo1 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    rxbuf1[index1++] = data>>8;
                    rxbuf1[index1++] = data;
                }
            }

            for(i = 0; i < index1; i++)
            {
                *pBuf++ = rxbuf1[i];
                bitsReceived += 8;
            }
            *bitlen = bitsReceived;
            if(((rxbuf1[0]>>3)*16+32) !=bitsReceived)
            {
                retval = -10;
                goto exit;
            }
            break;
        }
        if(miState1 & 0x10) {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
            if(autoSendPreamble == 0) {
                rftc_tx_framesync();
            } else {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_tx_buffer(4, qrep, 0);
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                reqRN[0] = RFID_18K6C_REQRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
            fifoCnt = rxfifo2 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    rxbuf2[index2++] = data>>8;
                    rxbuf2[index2++] = data;
                }
            }

            for(i = 0; i < index2; i++)
            {
                *pBuf++ = rxbuf2[i];
                bitsReceived += 8;
            }
            *bitlen = bitsReceived;
            if(((rxbuf2[0]>>3)*16+32) !=bitsReceived)
            {
                retval = -10;
                goto exit;
            }
            break;
        }
        if(miState2 & 0x1000) {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
            if(autoSendPreamble == 0) {
                rftc_tx_framesync();
            } else {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_tx_buffer(4, qrep, 0);
            }
            
            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                reqRN[0] = RFID_18K6C_REQRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
            fifoCnt = rxfifo3 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    rxbuf3[index3++] = data>>8;
                    rxbuf3[index3++] = data;
                }
            }
            
            for(i = 0; i < index3; i++)
            {
                *pBuf++ = rxbuf3[i];
                bitsReceived += 8;
            }
            *bitlen = bitsReceived;
            if(((rxbuf3[0]>>3)*16+32) !=bitsReceived)
            {
                retval = -10;
                goto exit;
            }
            break;
        }
        if(miState2 & 0x10) {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoSendPreamble & 0x2);
            rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
            if(autoSendPreamble == 0) {
                rftc_tx_framesync();
            } else {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                //rftc_comm_macops->tildenif.wr_reg(FM489_REG_DCOC_CTL1, 0x22);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_tx_buffer(4, qrep, 0);
            }
            
            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                reqRN[0] = RFID_18K6C_REQRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
            fifoCnt = rxfifo4 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    rxbuf4[index4++] = data>>8;
                    rxbuf4[index4++] = data;
                }
            }
            
            for(i = 0; i < index4; i++)
            {
                *pBuf++ = rxbuf4[i];
                bitsReceived += 8;
            }
            *bitlen = bitsReceived;
            if(((rxbuf4[0]>>3)*16+32) !=bitsReceived)
            {
                retval = -10;
                goto exit;
            }
            break;
        }
        elapsedTime = rftc_comm_macops->cpu.diff_us(startTickCnt);
    }

    if(((miState1 & 0x7D00) == 0x7500) || ((miState1 & 0x7D) == 0x75) || ((miState2 & 0x7D00) == 0x7500) || ((miState2 & 0x7D) == 0x75))
    {
        retval = 0;/*ok*/
        goto exit;
    }
    if(((miState1 & 0x2500) == 0x2400) || ((miState1 & 0x25) == 0x24) || ((miState2 & 0x2500) == 0x2400) || ((miState2 & 0x25) == 0x24))
    {
        xmitNak(rftc_comm_macops);
        xmitT4Delay(rftc_comm_macops);
        retval = -10;  /*crc16 error*/
    }
    else
    {
        retval = 1; /* No Tag Responded, return with 1 */
    }
        
exit:

    if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
    {
        return retval;
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);

#if RFTC_PER_TAG_RSSI
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_WBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI_STATE,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
    
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_RPT,&data);
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_WBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_PHASE_RPT,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
    rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES &= 0xFF00;
    rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES |= data >> 8;
#endif

    return retval;
}
#ifdef SUPPORT_29K
int rftc_rx_spcepccrc16(unsigned short usTimeout, unsigned char *psmode, unsigned char *pBuf, unsigned short *bitlen, int flags, unsigned char session, unsigned short rn16)
{
    int retval = 0;
    unsigned int startTickCnt, elapsedTime;
    unsigned short maxRxBits;
    unsigned short bitsReceived = 0;
    unsigned short rxfifo1, rxfifo2, rxfifo3, rxfifo4;
    unsigned char fifoCnt;
    unsigned short miState1, miState2;
    unsigned short data;
    unsigned char rxbuf1[260], rxbuf2[260], rxbuf3[260], rxbuf4[260];
    int index1, index2, index3, index4;
    unsigned char qrep[2];
    unsigned char reqRN[5];
    unsigned short crc;
    unsigned short rxTimeoutOccured = 0;
    unsigned short regIntflag2;
    int i;
    unsigned int autoTxPreamble = 0;
    unsigned int rssiBegin = 0;
    uint8_t ack[3] = {0x40, 0x00, 0x00};

    /* Check auto tx preamble */
    rftc_comm_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &autoTxPreamble);
    autoTxPreamble &= 0x2;
    rftc_comm_macops->hostif.loc_rd_reg(HST_MAX_PC_EPC_LEN, &MAX_PC_EPC_LEN);
    maxRxBits = MAX_PC_EPC_LEN;

//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
//            return retval;
//        }
//    }
//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
//            return retval;
//        }
//    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
//    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);
    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0xF0 | autoTxPreamble);
    
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, MAX_PC_EPC_LEN);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, MAX_PC_EPC_LEN);

    index1 = 0;
    index2 = 0;
    index3 = 0;
    index4 = 0;

    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    elapsedTime = 0;

#if RFTC_PER_TAG_RSSI
    rssiBegin = 0;
    rftc_comm_macops->FM13RDif.wr_reg(0x0E73, 0x0000);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x04F0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x000F);
    rftc_comm_macops->FM13RDif.wr_reg(0x0E73, 0x1400); 
#endif /* #if RFTC_PER_TAG_RSSI */
    while((rxTimeoutOccured == 0) && (bitsReceived < maxRxBits) && (elapsedTime < usTimeout))
    {
        //rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG2, &regIntflag2);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
        if (rxfifo1 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
            rxbuf1[index1++] = data>>8;
            rxbuf1[index1++] = data;
            if(index1 == 2) {
                maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2; // GB29768
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo2 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
            rxbuf2[index2++] = data>>8;
            rxbuf2[index2++] = data;
            if(index2 == 2) {
                maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo3 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
            rxbuf3[index3++] = data>>8;
            rxbuf3[index3++] = data;
            if(index3 == 2) {
                maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }
        if(rxfifo4 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
            rxbuf4[index4++] = data>>8;
            rxbuf4[index4++] = data;
            if(index4 == 2) {
                maxRxBits = ((data>>6) & 0xff)*16 + 32 + 2;
                if(maxRxBits > MAX_PC_EPC_LEN) {
                    maxRxBits = MAX_PC_EPC_LEN;
                }
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, maxRxBits);
                if(rssiBegin == 0)
                {
#if RFTC_PER_TAG_RSSI
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x800F);
#endif
                    rssiBegin = 1;
                }
            }
        }

        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);

        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPreambleTimeout)
        {
            if( ((miState1 & 0x0400) != 0x0400) && ((miState1 & 0x0004) != 0x0004) && ((miState2 & 0x0400) != 0x0400) && ((miState2 & 0x0004) != 0x0004) )
            {
                //rftc_comm_macops->dbg.pr_ser("PreambleTimeout = %d\r\n",rftc_comm_macops->cpu.diff_us(startTickCnt));
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }

        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPNTimeout)
        {
            if( ((miState1 & 0x4000) != 0x4000) && ((miState1 & 0x0040) != 0x0040) && ((miState2 & 0x4000) != 0x4000) && ((miState2 & 0x0040) != 0x0040) )
            {
                //rftc_comm_macops->dbg.pr_ser("usPNTimeout = %d\r\n",rftc_comm_macops->cpu.diff_us(startTickCnt));
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }

        if(miState1 & 0x1000) {
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                if(session < 4) {
                    qrep[0] = session << 4;
                    rftc_tx_buffer(4, qrep, 0);
                } else {
                    qrep[0] = 0;
                    rftc_tx_buffer(2, qrep, 0);
                }
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                reqRN[0] = RFID_29K_GETRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
            fifoCnt = rxfifo1 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    rxbuf1[index1++] = data>>8;
                    rxbuf1[index1++] = data;
                }
            }
            *psmode = rxbuf1[0]>>6;
            for(i = 0; i < index1-2; i++)
            {
                *pBuf++ = (rxbuf1[i]<<2) | (rxbuf1[i+1]>>6);
                bitsReceived += 8;
            }
            pBuf -= 2;
            *pBuf++ = rxbuf1[index1-2];
            *pBuf = rxbuf1[index1-1];
            *bitlen = bitsReceived;
            break;
        }
        
        if(miState1 & 0x10) {
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                if(session < 4) {
                    qrep[0] = session << 4;
                    rftc_tx_buffer(4, qrep, 0);
                } else {
                    qrep[0] = 0;
                    rftc_tx_buffer(2, qrep, 0);
                }
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                reqRN[0] = RFID_29K_GETRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
            fifoCnt = rxfifo2 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    rxbuf2[index2++] = data>>8;
                    rxbuf2[index2++] = data;
                }
            }
            *psmode = rxbuf2[0]>>6;
            for(i = 0; i < index2-2; i++)
            {
                *pBuf++ = (rxbuf2[i]<<2) | (rxbuf2[i+1]>>6);
                bitsReceived += 8;
            }
            pBuf -= 2;
            *pBuf++ = rxbuf2[index2-2];
            *pBuf = rxbuf2[index2-1];
            *bitlen = bitsReceived;
            break;
        }
        
        if(miState2 & 0x1000) {
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                if(session < 4) {
                    qrep[0] = session << 4;
                    rftc_tx_buffer(4, qrep, 0);
                } else {
                    qrep[0] = 0;
                    rftc_tx_buffer(2, qrep, 0);
                }
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                reqRN[0] = RFID_29K_GETRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
            fifoCnt = rxfifo3 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    rxbuf3[index3++] = data>>8;
                    rxbuf3[index3++] = data;
                }
            }
            *psmode = rxbuf3[0]>>6;
            for(i = 0; i < index3-2; i++)
            {
                *pBuf++ = (rxbuf3[i]<<2) | (rxbuf3[i+1]>>6);
                bitsReceived += 8;
            }
            pBuf -= 2;
            *pBuf++ = rxbuf3[index3-2];
            *pBuf = rxbuf3[index3-1];
            *bitlen = bitsReceived;
            break;
        }

        if(miState2 & 0x10) {     
            if(flags & FLAG_RXPCEPCCRC16_SENDQUERYREP)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                if(session < 4) {
                    qrep[0] = session << 4;
                    rftc_tx_buffer(4, qrep, 0);
                } else {
                    qrep[0] = 0;
                    rftc_tx_buffer(2, qrep, 0);
                }
            }

            if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                reqRN[0] = RFID_29K_GETRN;
                reqRN[1] = rn16 >> 8;
                reqRN[2] = rn16;
                crc = ~crc16(reqRN, 24);
                reqRN[3] = crc >> 8;
                reqRN[4] = crc;
                rftc_tx_buffer(40, reqRN, 0);
            }
            if(flags & FLAG_RXPCEPCCRC16_SENDACK)
            {
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
                rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
                if(autoTxPreamble == 0) {
                    rftc_tx_framesync();
                } else {
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
                }
                /* send ack */
                ack[0] |= rn16>>10;
                ack[1] = rn16>>2;
                ack[2] = (rn16&0x3)<<6;
                retval = rftc_tx_buffer(18, ack, 0);
                if(retval != 0) return retval;
            }
            
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
            fifoCnt = rxfifo4 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    rxbuf4[index4++] = data>>8;
                    rxbuf4[index4++] = data;
                }
            }
            *psmode = rxbuf4[0]>>6;
            for(i = 0; i < index4-2; i++)
            {
                *pBuf++ = (rxbuf4[i]<<2) | (rxbuf4[i+1]>>6);
                bitsReceived += 8;
            }
            pBuf -= 2;
            *pBuf++ = rxbuf4[index4-2];
            *pBuf = rxbuf4[index4-1];
            *bitlen = bitsReceived;
            break;
        }

        //if(regIntflag2 & 0x1000) rxTimeoutOccured = 1;
        if(((miState1 & 0x2600) == 0x2400) || ((miState1 & 0x26) == 0x24) || ((miState2 & 0x2600) == 0x2400) || ((miState2 & 0x26) == 0x24))
        {
            rftc_comm_macops->cpu.delay_us(50);
            rxTimeoutOccured = 1;
        }
        elapsedTime = rftc_comm_macops->cpu.diff_us(startTickCnt);
    }

    if((rxTimeoutOccured) || (elapsedTime >= usTimeout))
    {
        rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, autoTxPreamble & 0x2);
        rftc_wait_t2(rftc_comm_macops->rftc.rfcomm.VarT2_delay);
        if(autoTxPreamble == 0) {
            rftc_tx_framesync();
        } else {
            rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0);
        }
        if(session < 4) {
            qrep[0] = session << 4;
            rftc_tx_buffer(4, qrep, 0);
        } else {
            qrep[0] = 0;
            rftc_tx_buffer(2, qrep, 0);
        }
        rftc_wait_t2(10);

        if(((miState1 & 0x2500) == 0x2400) || ((miState1 & 0x25) == 0x24) || ((miState2 & 0x2500) == 0x2400) || ((miState2 & 0x25) == 0x24))
        {
            retval = -10;  // crc16 error
            xmit29kNak(rftc_comm_macops);
            xmit29kT4Delay(rftc_comm_macops);
        }
        else
        {
            retval = 1; /* No Tag Responded, return with 1 */
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);

#if RFTC_PER_TAG_RSSI
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_WBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI_STATE,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
    
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_RPT,&data);
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_WBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_PHASE_RPT,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
    rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES &= 0xFF00;
    rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES |= data >> 8;
#endif

    if(flags & FLAG_RXPCEPCCRC16_SENDREQUESTRN)
    {
        return retval;
    }

    return retval;
}
#endif

#ifdef SUPPORT_6B
int rftc_rx_6b_uid(unsigned short usTimeout, unsigned char *psmode, unsigned char *pBuf, unsigned short *bitlen, int flags, unsigned char session, unsigned short rn16)
{
    int retval = 0;
    *bitlen =  80;
    retval = rftc_comm_macops->rftc.rfcomm6b.RxBuffer(1000, 80, pBuf);
    return retval;
}
#endif

// used for No T2 command, such as reqRN/access sequence....
int rftc_rx_buffer(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short bitsReceived = 0;
    unsigned short rxTimeoutOccured = 0;
    unsigned short miState1, miState2;
    unsigned short selRxFifo, fifoCnt;
    unsigned short data;
    int index;

    rftc_comm_macops->hostif.loc_rd_reg(HST_MAX_READ_LEN, &MAX_READ_LEN);

    if(bitlen > MAX_READ_LEN) return -1;

    usTimeout = rftc_comm_macops->rftc.rfcomm.usPreambleTimeout + rftc_comm_macops->rftc.rfcomm.RXBitTimeDelay *(bitlen + 1);

    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
            return retval;
        }
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
//    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, bitlen);

    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0xF0);

    bitsReceived = 0;
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);

    /* continue receive until bits received or timer expires */
    while((rxTimeoutOccured == 0)&&(rftc_comm_macops->cpu.diff_us(startTickCnt) < usTimeout))
    {
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);

        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPreambleTimeout)
        {
            if(((miState1 & 0x0404) == 0) && ((miState2 & 0x0404) == 0))
            {
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }

        if(rftc_comm_macops->cpu.diff_us(startTickCnt) > rftc_comm_macops->rftc.rfcomm.usPNTimeout)
        {
            if(((miState1 & 0x4040) == 0) && ((miState2 & 0x4040) == 0))
            {
                retval = 1;  // timeout
                rxTimeoutOccured = 1;
            }
        }

        if(miState1 & 0x1000) { // I
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            break;
        }
        if(miState1 & 0x10) { // Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            break;
        }
        if(miState2 & 0x1000) { // I+Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            break;
        }
        if(miState2 & 0x10) { // I-Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            break;
        }
    }

    if(bitsReceived < bitlen)
    {
        if(((miState1 & 0x2500) == 0x2400) || ((miState1 & 0x25) == 0x24) || ((miState2 & 0x2500) == 0x2400) || ((miState2 & 0x25) == 0x24))
        {
            retval = -10;  // crc16 error
        }
        else
        {
            retval = 1;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);

    return retval;
}

// used for No T2 command, such as reqRN/access sequence....

#ifdef SUPPORT_6B
// used for No T2 command, such as reqRN/access sequence....
int rftc_rx_buffer_6b(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short bitsReceived = 0;
    unsigned short miState1, miState2;
    unsigned short selRxFifo, fifoCnt;
    unsigned short data;
    int index;
    unsigned int rssiBegin = 0;

    if(bitlen > 128) return -7;

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24);  //没有这句会吞波形
    /* disable tx */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->cpu.delay_us(5);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0002);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, bitlen);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);

    bitsReceived = 0;
    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
#if RFTC_PER_TAG_RSSI
    rssiBegin = 0;
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x04F0); // WB_RSSI
    //rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, rftc_comm_macops->rftc.rfcomm.RssiAveCfg); // NB_RSSI
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0x003F);
#endif /* #if RFTC_PER_TAG_RSSI */
    /* continue receive until bits received or timer expires */
    while(rftc_comm_macops->cpu.diff_us(startTickCnt) < usTimeout)
    {
        rftc_comm_macops->FM13RDif.rd_reg(0x0E81, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(0x0E82, &miState2);
        if(miState1 & 0x2000) { // I
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            if(rssiBegin == 0)
            {
#if RFTC_PER_TAG_RSSI
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_STATE, 0x61FF);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0xD83F);
#endif
                rssiBegin = 1;
            }
            break;
        }
        if(miState1 & 0x20) { // Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            if(rssiBegin == 0)
            {
#if RFTC_PER_TAG_RSSI
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_STATE, 0x61FF);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0xD83F);
#endif
                rssiBegin = 1;
            }
            break;
        }
        if(miState2 & 0x2000) { // I+Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            if(rssiBegin == 0)
            {
#if RFTC_PER_TAG_RSSI
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_STATE, 0x61FF);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0xD83F);
#endif
                rssiBegin = 1;
            }
            break;
        }
        if(miState2 & 0x20) { // I-Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &selRxFifo);
            fifoCnt = selRxFifo & 0xF;
            for(index = 0; index < fifoCnt; index++)
            {
                rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                *pBuf++ = data>>8;
                *pBuf++ = data & 0xFF;
                bitsReceived += 16;
            }
            if(rssiBegin == 0)
            {
#if RFTC_PER_TAG_RSSI
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_STATE, 0x61FF);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_AGC_CTL, 0x44F0);
                rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_NBRSSI_CTL, 0xD83F);
#endif
                rssiBegin = 1;
            }
            break;
        }
    }
    if(((miState1 & 0x7D00) == 0x7500) || ((miState1 & 0x7D) == 0x75) || ((miState2 & 0x7D00) == 0x7500) || ((miState2 & 0x7D) == 0x75))
    {
        retval = 0;
        goto exit;
    }
    if(((miState1 & 0x2600) == 0x2400) || ((miState1 & 0x26) == 0x24) || ((miState2 & 0x2600) == 0x2400) || ((miState2 & 0x26) == 0x24))
    {
        retval = -10;
    }
    else
    {
        retval = 1;
    }

exit:
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);
#if RFTC_PER_TAG_RSSI
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_WBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastWBRSSI_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI_STATE,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastPHASE_VALUES));
    rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_NBRSSI,&(rftc_comm_macops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES));
#endif
    return retval;
}
#endif

int rftc_rx_tag_response(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle)
{
    int retval = 0;
    unsigned int startTickCnt, elapsedTime;
    unsigned short bitsReceived = 0;
    unsigned short bitsExpected = bitlen;
    unsigned short rxfifo1, rxfifo2, rxfifo3, rxfifo4;
    unsigned char fifoCnt;
    unsigned short miState1, miState2;
    unsigned short data;
    unsigned char rxbuf1[70], rxbuf2[70], rxbuf3[70], rxbuf4[70];
    int index1, index2, index3, index4;
    int i;

    rftc_comm_macops->hostif.loc_rd_reg(HST_MAX_READ_LEN,&MAX_READ_LEN);
    if(bitlen > MAX_READ_LEN) return -1;

//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
//            return retval;
//        }
//    }
//    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
//    {
//        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
//            return retval;
//        }
//    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
//    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, bitlen);

    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0xF0);

    index1 = 0;
    index2 = 0;
    index3 = 0;
    index4 = 0;

    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    elapsedTime = 0;

    while(elapsedTime < usTimeout)
    {
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
        if (rxfifo1 & 0xF) { // I channel
            rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
            rxbuf1[index1++] = data>>8;
            rxbuf1[index1++] = data;
            if(index1 == 2) {
                if(data>>15) {
                    bitsExpected = RX_RESP_ERROR;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, RX_RESP_ERROR);
                }
            }
        }
        if(rxfifo2 & 0xF) { // Q Channel
            rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
            rxbuf2[index2++] = data>>8;
            rxbuf2[index2++] = data;
            if(index2 == 2) {
                if(data>>15) {
                    bitsExpected = RX_RESP_ERROR;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, RX_RESP_ERROR);
                }
            }
        }
        if(rxfifo3 & 0xF) { // I+Q Channel
            rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
            rxbuf3[index3++] = data>>8;
            rxbuf3[index3++] = data;
            if(index3 == 2) {
                if(data>>15) {
                    bitsExpected = RX_RESP_ERROR;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, RX_RESP_ERROR);
                }
            }
        }
        if(rxfifo4 & 0xF) { // I-Q Channel
            rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
            rxbuf4[index4++] = data>>8;
            rxbuf4[index4++] = data;
            if(index4 == 2) {
                if(data>>15) {
                    bitsExpected = RX_RESP_ERROR;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, RX_RESP_ERROR);
                }
            }
        }

        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);
        if(miState1 & 0x1000) { // I
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
            fifoCnt = rxfifo1 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    rxbuf1[index1++] = data>>8;
                    rxbuf1[index1++] = data;
                }
            }
            for(i = 0; i < index1-2; i++)
            {
                *pBuf++ = rxbuf1[i];
                bitsReceived += 8;
            }
            break;
        }
        if(miState1 & 0x10) { // Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
            fifoCnt = rxfifo2 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    rxbuf2[index2++] = data>>8;
                    rxbuf2[index2++] = data;
                }
            }
            for(i = 0; i < index2-2; i++)
            {
                *pBuf++ = rxbuf2[i];
                bitsReceived += 8;
            }
            break;
        }
        if(miState2 & 0x1000) { // I+Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
            fifoCnt = rxfifo3 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    rxbuf3[index3++] = data>>8;
                    rxbuf3[index3++] = data;
                }
            }
            for(i = 0; i < index3-2; i++)
            {
                *pBuf++ = rxbuf3[i];
                bitsReceived += 8;
            }
            break;
        }
        if(miState2 & 0x10) { // I-Q
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
            fifoCnt = rxfifo4 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    rxbuf4[index4++] = data>>8;
                    rxbuf4[index4++] = data;
                }
            }
            for(i = 0; i < index4-2; i++)
            {
                *pBuf++ = rxbuf4[i];
                bitsReceived += 8;
            }
            break;
        }

        elapsedTime = rftc_comm_macops->cpu.diff_us(startTickCnt);
    }

    if(bitsReceived)
    {
        retval = 0;
    }
    else if(((miState1 & 0x2500) == 0x2400) || ((miState1 & 0x25) == 0x24) || ((miState2 & 0x2500) == 0x2400) || ((miState2 & 0x25) == 0x24))
    {
        retval = -10;
    } else if (elapsedTime >= usTimeout) {
        retval = -1; // outtime
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0x1000);
    return retval;
}

#ifdef SUPPORT_29K
int rftc_rx_tag_response29k(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle)
{
    int retval = 0;
    unsigned int startTickCnt, elapsedTime;
    unsigned short bitsReceived = 0;
    //unsigned short bitsExpected = bitlen;
    unsigned short rxfifo1, rxfifo2, rxfifo3, rxfifo4;
    unsigned char fifoCnt;
    unsigned short miState1, miState2;
    unsigned short data;
    unsigned char rxbuf1[256], rxbuf2[256], rxbuf3[256], rxbuf4[256];
    int index1, index2, index3, index4;
    int i;

    rftc_comm_macops->hostif.loc_rd_reg(HST_MAX_READ_LEN,&MAX_READ_LEN);
    if(bitlen > MAX_READ_LEN) return -1;

    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x24|0x18)) != 0) {
            return retval;
        }
    }
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    rftc_comm_macops->cpu.delay_us(5);
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 0)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26)) != 0) {
            return retval;
        }
    }
    if(rftc_comm_macops->rftc.api.EnableDrmFilter == 1)
    {
        if ((retval = rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18)) != 0) {
            return retval;
        }
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x0002);

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, bitlen);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, bitlen);

    /* rx en */
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);

    index1 = 0;
    index2 = 0;
    index3 = 0;
    index4 = 0;

    rftc_comm_macops->cpu.get_lltimer(&startTickCnt);
    elapsedTime = 0;

    while(elapsedTime < usTimeout)
    {
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
        if (rxfifo3 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
            rxbuf3[index3++] = data>>8;
            rxbuf3[index3++] = data;
            if(index3 == 2) {
                if((data>>8)) {
                    //bitsExpected = RX_RESP_ERRCODE;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_I_RXLEN, RX_RESP_ERRCODE);
                }
            }
        }
        if(rxfifo4 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
            rxbuf4[index4++] = data>>8;
            rxbuf4[index4++] = data;
            if(index4 == 2) {
                if((data>>8)) {
                    //bitsExpected = RX_RESP_ERRCODE;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_Q_RXLEN, RX_RESP_ERRCODE);
                }
            }
        }
        if(rxfifo1 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
            rxbuf1[index1++] = data>>8;
            rxbuf1[index1++] = data;
            if(index1 == 2) {
                if((data>>8)) {
                    //bitsExpected = RX_RESP_ERRCODE;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_IAQ_RXLEN, RX_RESP_ERRCODE);
                }
            }
        }
        if(rxfifo2 & 0xF) {
            rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
            rxbuf2[index2++] = data>>8;
            rxbuf2[index2++] = data;
            if(index2 == 2) {
                if((data>>8)) {
                    //bitsExpected = RX_RESP_ERRCODE;
                    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_ISQ_RXLEN, RX_RESP_ERRCODE);
                }
            }
        }

        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT1, &miState1);
        rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DEC_MILLER_STAT2, &miState2);
        if(miState1 & 0x1000) {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF3, &rxfifo3);
            fifoCnt = rxfifo3 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0600, &data);
                    rxbuf3[index3++] = data>>8;
                    rxbuf3[index3++] = data;
                }
            }
            for(i = 0; i < index3-1; i++)
            {
                *pBuf++ = rxbuf3[i];
                bitsReceived += 8;
            }
            pBuf--;
            *pBuf = rxbuf3[index3-1];
            break;
        }
        if(miState1 & 0x10) {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF4, &rxfifo4);
            fifoCnt = rxfifo4 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0700, &data);
                    rxbuf4[index4++] = data>>8;
                    rxbuf4[index4++] = data;
                }
            }
            for(i = 0; i < index4-1; i++)
            {
                *pBuf++ = rxbuf4[i];
                bitsReceived += 8;
            }
            pBuf--;
            *pBuf = rxbuf4[index4-1];
            break;
        }
        if(miState2 & 0x1000) {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF1, &rxfifo1);
            fifoCnt = rxfifo1 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0400, &data);
                    rxbuf1[index1++] = data>>8;
                    rxbuf1[index1++] = data;
                }
            }
            for(i = 0; i < index1-1; i++)
            {
                *pBuf++ = rxbuf1[i];
                bitsReceived += 8;
            }
            pBuf--;
            *pBuf = rxbuf1[index1-1];
            break;
        }
        if(miState2 & 0x10) {
            rftc_comm_macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_RXFIF2, &rxfifo2);
            fifoCnt = rxfifo2 & 0xF;
            if(fifoCnt > 0) {
                for(i = 0; i < fifoCnt; i++)
                {
                    rftc_comm_macops->FM13RDif.rd_reg(0x0500, &data);
                    rxbuf2[index2++] = data>>8;
                    rxbuf2[index2++] = data;
                }
            }
            for(i = 0; i < index2-1; i++)
            {
                *pBuf++ = rxbuf2[i];
                bitsReceived += 8;
            }
            pBuf--;
            *pBuf = rxbuf2[index2-1];
            break;
        }

        elapsedTime = rftc_comm_macops->cpu.diff_us(startTickCnt);
    }

    if(bitsReceived)
    {
        retval = 0;
    }
    else if(((miState1 & 0x2500) == 0x2400) || ((miState1 & 0x25) == 0x24) || ((miState2 & 0x2500) == 0x2400) || ((miState2 & 0x25) == 0x24))
    {
        retval = -10;
    } else if (elapsedTime >= usTimeout) {
        retval = -1; // outtime
    }

    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);
    rftc_comm_macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);

    return retval;
}
#endif


#ifdef SUPPORT_6B
int rftc_rx_tag_response6b(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle)
{
    int retval = 0;
    retval = rftc_comm_macops->rftc.rfcomm6b.RxBuffer(1200, 80, pBuf);
    return retval;
}
#endif
/*********************************************************************************************************
** 函数名称:	STIMER4_Handler
** 函数功能:	定时器4中断服务函数
** 输入参数:  	无
** 输出参数: 	无
** 返回值:		无
*********************************************************************************************************/
void STIMER4_Handler(void)
{
    if(LL_STIM_IsActiveFlag(ST4)==SET) //溢出中断
    {
        if(led_on_flag)
        {
            led_on_flag = 0;
            /* Some of the init files turn on carrier wave - make sure it's off when we leave. */
            rftc_comm_macops->rftc.api.CarrierWave_Off(rftc_comm_macops);
            STIM4_Disable();
        }
        LL_STIM_ClearFlag(ST4);//清除中断标志位
        if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
            LL_GPIO_TogglePin(CPUPORT_LED0, CPUIO_LED0);

        LL_GPIO_TogglePin(CPUPORT_LED3, CPUIO_LED3);
    }
}


int rftc_comm_init(struct macops* themacops)
{
    int retval = 0;

    rftc_comm_macops = themacops;

    /* Initialize data members to 0 */
#if RFTC_PER_TAG_RSSI
    themacops->rftc.rfcomm.rssi_stats.lastANA_RX_GAIN_NORM = 0;
    themacops->rftc.rfcomm.rssi_stats.lastRSSI_VALUES = 0;
    themacops->rftc.rfcomm.rssi_stats.lastXcvrTemp = 0;

#ifdef SUPPORT_29K
    themacops->rftc.rfcomm29k.rssi_stats.lastANA_RX_GAIN_NORM = 0;
    themacops->rftc.rfcomm29k.rssi_stats.lastRSSI_VALUES = 0;
    themacops->rftc.rfcomm29k.rssi_stats.lastXcvrTemp = 0;
#endif


#ifdef SUPPORT_6B
    themacops->rftc.rfcomm6b.rssi_stats.lastANA_RX_GAIN_NORM = 0;
    themacops->rftc.rfcomm6b.rssi_stats.lastRSSI_VALUES = 0;
    themacops->rftc.rfcomm6b.rssi_stats.lastXcvrTemp = 0;
#endif

#endif /* if RFTC_PER_TAG_RSSI */

    /* Set up the function pointers in the rfcomm section of the rftc
     * operations structure.
     */
    themacops->rftc.rfcomm.InitQueryParms = rftc_initialize_query_params;
    themacops->rftc.rfcomm.TxBuffer       = rftc_tx_buffer;
    themacops->rftc.rfcomm.TxRandom       = rftc_tx_random;
    themacops->rftc.rfcomm.TxPreamble     = rftc_tx_preamble;
    themacops->rftc.rfcomm.TxFrameSync    = rftc_tx_framesync;
    themacops->rftc.rfcomm.RxBuffer       = rftc_rx_buffer;
    themacops->rftc.rfcomm.RxRN16         = rftc_rx_rn16;
    themacops->rftc.rfcomm.RxPCEPCCRC16   = rftc_rx_pcepccrc16;
    themacops->rftc.rfcomm.RxTagResponse  = rftc_rx_tag_response;
    themacops->rftc.rfcomm.TxInsertT2Delay= rftc_wait_t2;

#ifdef SUPPORT_29K
    themacops->rftc.rfcomm29k.InitQueryParms  = rftc_initialize_query_params;
    themacops->rftc.rfcomm29k.TxRandom        = rftc_tx_random;
    themacops->rftc.rfcomm29k.RxRN16          = rftc_rx_rn11_scrc5;
    themacops->rftc.rfcomm29k.RxPCEPCCRC16    = rftc_rx_spcepccrc16;
    themacops->rftc.rfcomm29k.TxInsertT2Delay = rftc_wait_t2;
#if defined(SUPPORT_29K) && GB_SECCOMM
#include "seccom29k.h"
    themacops->rftc.rfcomm29k.TxBuffer        = gbTxCmd;
    themacops->rftc.rfcomm29k.TxPreamble      = gbTxPreamble; // no need to config clk_num
    themacops->rftc.rfcomm29k.RxBuffer        = gbRxBuffer;
    themacops->rftc.rfcomm29k.RxTagResponse   = gbRxResp;
#else
    themacops->rftc.rfcomm29k.TxBuffer        = rftc_tx_buffer;
    themacops->rftc.rfcomm29k.TxPreamble      = rftc_tx_framesync; // no need to config clk_num
    themacops->rftc.rfcomm29k.RxBuffer        = rftc_rx_buffer;
    themacops->rftc.rfcomm29k.RxTagResponse   = rftc_rx_tag_response29k;
#endif
#endif


#ifdef SUPPORT_6B
//    themacops->rftc.rfcomm6B.InitQueryParms   = rftc_initialize_query_params;
    themacops->rftc.rfcomm6b.TxBuffer         = rftc_tx_buffer;
    themacops->rftc.rfcomm6b.TxRandom         = rftc_tx_random;
    themacops->rftc.rfcomm6b.TxPreamble       = rftc_tx_preamble; // no need to config clk_num
    themacops->rftc.rfcomm6b.RxBuffer         = rftc_rx_buffer_6b;
    themacops->rftc.rfcomm6b.RxPCEPCCRC16     = rftc_rx_6b_uid;
    themacops->rftc.rfcomm6b.RxTagResponse    = rftc_rx_tag_response6b;
#endif
    STIM4_Int_Init(1000);
    return retval;
}
