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

/*
 * Build the sort command from the inputs, and return the bit-stream command buffer
 */
void build29kSortCmdBuffer(unsigned int mem_bank,
                           unsigned int target,
                           unsigned int action,
                           unsigned int maskAddress,
                           unsigned int maskLength,
                           unsigned int mask[],
                           PSTREAM_WRITER pstr_wr)
{
    int mask_len;
    unsigned short crc_value;
    int i, b;

    /* Write the Sort Command. */
    WriteBitStream(pstr_wr, RFID_29K_SORT, 8, 1, DIR_OFFSET_FROM_LSB);       /* CMD         */
    WriteBitStream(pstr_wr, mem_bank, 6, 1, DIR_OFFSET_FROM_LSB);            /* Memory Bank */
    WriteBitStream(pstr_wr, target, 4, 1, DIR_OFFSET_FROM_LSB);              /* Target      */
    WriteBitStream(pstr_wr, action, 2, 1, DIR_OFFSET_FROM_LSB);              /* Action      */
    WriteBitStream(pstr_wr, maskAddress, 16, 2, DIR_OFFSET_FROM_LSB);        /* Pointer     */
    /* Write the tag mask length to the bit stream. */
    mask_len = (maskLength & 0xFF);
    WriteBitStream(pstr_wr, mask_len, 8, 1, DIR_OFFSET_FROM_LSB);

    i = 0;
    b = 0;

    while (mask_len > 0)
    {
        if (mask_len >= 8)
            WriteBitStream(pstr_wr, (mask[i] >> b) & 0x00FF, 8, 1, DIR_MSB_TO_LSB);
        else
            WriteBitStream(pstr_wr, (mask[i] >> b) & 0x00FF, mask_len % 8, 1, DIR_MSB_TO_LSB);

        b += 8;

        if (b == 32)
        {
            b = 0;
            i++;
        }

        mask_len -= 8;
    }

    /* Write the CRC-16 for the bit stream. */
    crc_value = ~crc16(pstr_wr->pBuffer, (unsigned short)pstr_wr->bits_written);
    WriteBitStream(pstr_wr, crc_value, 16, 2, DIR_OFFSET_FROM_LSB);
}

/*
 * Transmit the sort command on the current antenna
 */
void send29kSortCmdBuffer(struct macops* themacops, PSTREAM_WRITER pstr_wr)
{
    /* Write the actual TX buffer. */
    themacops->rftc.rfcomm29k.TxPreamble();
    themacops->rftc.rfcomm29k.TxBuffer(pstr_wr->bits_written, pstr_wr->pBuffer, 0);

    xmit29kT4Delay(themacops);
}

int xmit29kSortCmd(struct macops* themacops, unsigned int *timeUsed)
{
    unsigned char txbuf[64];
    int i;
    unsigned int hst_tagmsk_desc_cfg,
             hst_tagmsk_bank,
             hst_tagmsk_ptr,
             hst_tagmsk_len,
             hst_tagmsk_0_3[8],
             target,
             action;
    unsigned char sortcmd;
    unsigned int timestamp;
    STREAM_WRITER str_wr;

    themacops->cpu.get_lltimer(&timestamp);

    /* Read in the host registers that we need. */

    /* Look at each descriptor (0-7) to find an active select command */
    for(sortcmd=0; sortcmd<8; sortcmd++) {
        themacops->hostif.loc_wr_reg(HST_TAGMSK_DESC_SEL, sortcmd);
        themacops->hostif.loc_rd_reg(HST_TAGMSK_DESC_CFG, &hst_tagmsk_desc_cfg);
        if(!(hst_tagmsk_desc_cfg & 0x1)) continue;

        themacops->hostif.loc_rd_reg(HST_TAGMSK_BANK, &hst_tagmsk_bank); // bit 5:0
        themacops->hostif.loc_rd_reg(HST_TAGMSK_PTR, &hst_tagmsk_ptr);
        themacops->hostif.loc_rd_reg(HST_TAGMSK_LEN, &hst_tagmsk_len);

        /* Read in the host mask registers that we need. */
        for(i=0; i<8; i++) {
            themacops->hostif.loc_rd_reg(HST_TAGMSK_0_3+i, &hst_tagmsk_0_3[i]);
        }

        /* break out the remaining components of hst_tagmsk_desc_cfg */
        target   = (hst_tagmsk_desc_cfg>>1) & 0x07; // 兼容18K6C
        action   = (hst_tagmsk_desc_cfg>>4) & 0x03; // 兼容18K6C

        /* Initialize the stream writer. */
        str_wr.bits_written = 0;
        str_wr.pBuffer = &txbuf[0];

        build29kSortCmdBuffer(hst_tagmsk_bank,
                              target,
                              action,
                              hst_tagmsk_ptr,
                              hst_tagmsk_len,
                              hst_tagmsk_0_3,
                              &str_wr);

        send29kSortCmdBuffer(themacops, &str_wr);

    } /* sort command */

    *timeUsed = themacops->cpu.diff_us(timestamp);

    return 0;
}

/*
 * build query command
 */
void xmit29kQueryCmd(struct macops* themacops,unsigned char target,unsigned int hstQueryCfg)
{
    unsigned char queryCmd[5];
    unsigned short crc;

    queryCmd[0]  = RFID_29K_QUERY;
    queryCmd[1]  = ((hstQueryCfg>>1) & 0xF0) | (target << 3);
    queryCmd[1] |= (themacops->rftc.rfcomm29k.DR & 0x10) >> 2; /* TRExt */
    queryCmd[1] |= (themacops->rftc.rfcomm29k.DR & 0xF) >> 2;
    queryCmd[2]  = (themacops->rftc.rfcomm29k.DR & 0xF) << 6;
    queryCmd[2] |= (themacops->rftc.rfcomm29k.Miller_Num & 0x03) << 4;
    crc = ~crc16(queryCmd,20);
    queryCmd[2] |= crc >> 12;
    queryCmd[3]  = crc >> 4;
    queryCmd[4]  = crc << 4;

    /* Send a preamble followed by the query command.  The TRUE parameter
       indicates the receiver should be turned on when transmit is complete. */
    themacops->rftc.rfcomm29k.TxPreamble();
    themacops->rftc.rfcomm29k.TxBuffer(36, queryCmd, 0);
}

int get29kRN16(struct macops* themacops,unsigned short *rn16,unsigned short flags,unsigned char session)
{
    unsigned short usec_timeout = 8000;
    int status=0;
    status = themacops->rftc.rfcomm29k.RxRN16(usec_timeout,rn16,flags,session);
    return status;
}

int xmit29kNak(struct macops* macops)
{
    int status=0;
    unsigned char nakCmd[2];

    nakCmd[0] = RFID_29K_NAK;

    macops->rftc.rfcomm29k.TxPreamble();
    status = macops->rftc.rfcomm29k.TxBuffer(8, nakCmd, 0);

    return status;
}

void xmit29kQueryRep(struct macops* macops, unsigned char session)
{
    unsigned char cmd[2];

    cmd[0] = (session<<4)&0x30;

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(4, cmd, 0);
}

void xmit29kDivide(struct macops* macops, unsigned char pos, unsigned char session)
{
    unsigned char divideCmd[2];

    divideCmd[0] = (RFID_29K_DIVIDE << 6) | ((pos & 0x3) << 4) | ((session & 0x3) << 2);

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(6, divideCmd, 0);
}

void xmit29kDisperse(struct macops* macops, unsigned char session)
{
    unsigned char cmd[2];

    cmd[0] = (RFID_29K_DISPERSE << 4) | ((session & 0x3) << 2);

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(6, cmd, 0);
}

void xmit29kShrink(struct macops* macops, unsigned char session)
{
    unsigned char cmd[2];

    cmd[0] = (RFID_29K_SHRINK << 4) | ((session & 0x3) << 2);

    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(6, cmd, 0);
}

/* put a T4 delay into the transmit fifo.  */
void xmit29kT4Delay(struct macops* macops)
{
    macops->rftc.rfcomm29k.TxInsertT2Delay(macops->rftc.rfcomm29k.VarT4_delay); // 3Tc
}

int get29kPcEpcCrc(struct macops* themacops,
                   unsigned char *smode,
                   unsigned char* pcEpcCrc,
                   unsigned short *epcLength,
                   int flags,
                   unsigned char session,
                   unsigned short *tidLength,
                   unsigned short rn16)
{
    int status=0,timeout=20000;
    unsigned short totalLength;

    totalLength = *epcLength;

    /* timeout is hard coded to 20000 us right now.  Should it change based on data rate? */
    status = themacops->rftc.rfcomm29k.RxPCEPCCRC16(timeout,smode,pcEpcCrc,&totalLength,flags,session,rn16);

    /* assume no serialized TID as the starting point */
    *epcLength = totalLength;
    *tidLength = 0;
	/*
    if(check_crc16_withsecmode(*smode,pcEpcCrc, totalLength))
	  {
        status = PROTCRCERR;
    }
  */
	/*
    if(pcEpcCrc[0] == 0x00 && pcEpcCrc[1] == 0x00)
    {
        status = PROTCRCERR;
    }
    if(status == -10)
    {
        status = PROTCRCERR;
    }
  */
    if(status)
    {
        /* turn off LED1 indicating a bad read */
        if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
            themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1);

        themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1);

        return status;
    }
    themacops->cpu.beep_ctrl(OFF,0,0);
    themacops->cpu.beep_ctrl(ON, 3, 1);
    /* turn on LED1 indicating a good read */
    if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
        themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 0);

    themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 0);

    return 0;
}
