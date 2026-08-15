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

#include "socket.h"
#include "w5500_spi.h"
#include "w5500.h"
#include "w5500_conf.h"

/*
 * Stream writer direction flags.
 * DIR_MSB_TO_LSB - Start writing from the high order bit down to the low order bit.
 * DIR_LSB_TO_MSB - Start writing from the low order bit up to the high order bit.
 * DIR_OFFSET_FROM_LSB - Offset (length bits) from the low order bit and start writing down to the low order bit.
 */

#define PC_CRC_ADDDER  2                      /* two words for PC and CRC */
#define M4_TID_ADDER  (M4_TID_WORDS + 1)      /* TID + CRC */

//=========LG===========
extern unsigned short net_cnt;
extern uint8_t receiver_helper_sel;
extern uint8_t Receiver_Help_Select;
extern void do_udp(void);

extern uint8_t buffw5500[1024]; /*定义一个2KB的缓存*/
extern uint8_t W5500_have_data_flag;
//=========LG===========

/*
 * This function writes a specified number of bits from a 32-bit register to a bit stream buffer.
 * Parms:
 *   pStream   - A STREAM_WRITER structure that manages the bit stream data.
 *   value     - Contains the bits that will be written to the bit stream.
 *   num_bits  - The number of bits from the value register to write to the bit stream.
 *   size      - The size of the value register in bytes (1 - byte, 2 - word, 3 - qdword, 4 - dword).
 *   direction - Write the bits from the value mask from msb to lsb, lsb to msb, or some offset from lsb.
 */
void WriteBitStream(PSTREAM_WRITER pStream, unsigned long value, unsigned long num_bits, unsigned long size, unsigned char direction_flag)
{
    unsigned long stream_byte_pos = 0;
    int stream_bits_left          = 0;
    unsigned long value_bit_mask  = 0;

    /* Align the buffer to its previous bit position. */
    stream_byte_pos  = (pStream->bits_written / 8);
    stream_bits_left = (7 - (pStream->bits_written % 8));

    /* Align the value field. */
    switch(direction_flag)
    {
    case DIR_OFFSET_FROM_LSB:
        value_bit_mask = 0x00001 << (num_bits-1);
        break;
    case DIR_LSB_TO_MSB:
        value_bit_mask = 0x00001;
        break;
    case DIR_MSB_TO_LSB:
        value_bit_mask = 0x00001 << ((size*8)-1);
        break;
    default:
        break;
    }

    /* Write each byte to the buffer and increment the number of bits written. */
    while(num_bits > 0)
    {
        if((value & value_bit_mask) == value_bit_mask)
            pStream->pBuffer[stream_byte_pos] |= (0x01 << stream_bits_left);
        else
            pStream->pBuffer[stream_byte_pos] &= ~(0x01 << stream_bits_left);

        if(direction_flag == DIR_LSB_TO_MSB)
            value_bit_mask <<= 1;
        else
            value_bit_mask >>= 1;

        stream_bits_left--;
        pStream->bits_written++;

        /* Go to the next byte in the buffer and start over at bit position 7. */
        if(stream_bits_left == -1)
        {
            stream_byte_pos++;
            stream_bits_left = 7;
        }

        num_bits--;
    }
}

/*
 * Build the 180006C select command from the inputs, and return the bit-stream command buffer
 */
void buildSelectCmdBuffer(unsigned int target,
                          unsigned int action,
                          unsigned int truncate,
                          unsigned int mem_bank,
                          unsigned int maskAddress,
                          unsigned int maskLength,
                          unsigned int mask[],
                          PSTREAM_WRITER pstr_wr)
{

    int mask_len;
    unsigned char extensionBit;
    unsigned int crc_value;
    unsigned char ebv[5];
    int i, b, ebvLength;

    /* Write the Select Command. */
    WriteBitStream(pstr_wr, RFID_18K6C_SELECT, 4, 1, DIR_OFFSET_FROM_LSB );               /* CMD         */
    WriteBitStream(pstr_wr, target, 3, 1, DIR_OFFSET_FROM_LSB );                          /* Target      */
    WriteBitStream(pstr_wr, action, 3, 1,DIR_OFFSET_FROM_LSB );                           /* Action      */
    WriteBitStream(pstr_wr, mem_bank, 2, 1, DIR_OFFSET_FROM_LSB );                        /* Memory Bank */

    /* Process the address pointer in EBV format. */
    extensionBit=0;
    for(i=0; i<5; i++)
    {
        ebv[i] = ((unsigned char)maskAddress & 0x7f) | extensionBit;
        extensionBit = 0x80;
        maskAddress = maskAddress >> 7;
        if(maskAddress == 0) break;
    }
    ebvLength = i;

    for(i=ebvLength; i>=0; i--)
    {
        WriteBitStream( pstr_wr, ebv[i], 8, 1, DIR_OFFSET_FROM_LSB );
    }

    /* Write the tag mask length to the bit stream. */
    mask_len = (maskLength & 0xFF);
    WriteBitStream(pstr_wr, mask_len, 8, 1, DIR_OFFSET_FROM_LSB);

    i = 0;
    b = 0;

    while(mask_len > 0)
    {
        if(mask_len >= 8)
            WriteBitStream(pstr_wr, (mask[i]>>b)&0x00FF, 8, 1, DIR_MSB_TO_LSB);
        else
            WriteBitStream(pstr_wr, (mask[i]>>b)&0x00FF, mask_len % 8, 1, DIR_MSB_TO_LSB);

        b += 8;

        if(b == 32)
        {
            b = 0;
            i++;
        }

        mask_len -= 8;
    }

    /* Write the truncate portion to the bit stream. */
    WriteBitStream(pstr_wr, truncate, 1, 1, DIR_OFFSET_FROM_LSB);

    /* Write the CRC-16 for the bit stream. */
    crc_value = ~crc16( pstr_wr->pBuffer, (unsigned short)pstr_wr->bits_written );
    WriteBitStream(pstr_wr, crc_value, 16, 2, DIR_OFFSET_FROM_LSB);
}


/*
 * Transmit the 180006C select command on the current antenna
 */
void sendSelectCmdBuffer(struct macops* themacops, PSTREAM_WRITER pstr_wr)
{
    /* Write the actual TX buffer. */
    themacops->rftc.rfcomm.TxFrameSync();
    themacops->rftc.rfcomm.TxBuffer(pstr_wr->bits_written, pstr_wr->pBuffer, 0);
    xmitT4Delay(themacops);
    //themacops->dbg.pr_ser("sendSelectCmdBuffer\r\n");
}

/*
 * Build and transmit the 180006C select command on the current antenna
 */

/*
 * The following pragma sets the optimization level to low for this one function
 * only.  This eliminates what I believe to be an optimization error. The
 * line themacops->cpu.delay_ms(2);  is not being handled properly.
 */
int xmitSelectCmd(struct macops* themacops, unsigned int *timeUsed)
{
#define TRUNCATE_BIT 0x80
#define DESCRIPTOR_ENABLE_BIT 0x01

    unsigned char tx_buf[64];
    int i;
    unsigned int hst_tagmsk_desc_cfg,
             hst_tagmsk_bank,
             hst_tagmsk_ptr,
             hst_tagmsk_len,
             hst_tagmsk_0_3[8],
             target,
             action,
             truncate;
    unsigned char selCmd;
    unsigned int timeStamp1;
    STREAM_WRITER str_wr;

    themacops->cpu.get_lltimer(&timeStamp1);

    /* Read in the host registers that we need. */

    /* Look at each descriptor (0-7) to find an active select command */
    for(selCmd=0; selCmd<8; selCmd++) {
        themacops->hostif.loc_wr_reg(HST_TAGMSK_DESC_SEL, selCmd);
        themacops->hostif.loc_rd_reg(HST_TAGMSK_DESC_CFG, &hst_tagmsk_desc_cfg);
//        if(~(hst_tagmsk_desc_cfg & DESCRIPTOR_ENABLE_BIT)) continue;
        if(!(hst_tagmsk_desc_cfg & DESCRIPTOR_ENABLE_BIT)) continue;
        if (hst_tagmsk_desc_cfg & TRUNCATE_BIT)
        {
            macerrno = PROTOCOL_ERR_TRUNCATION_UNSUPPORTED;
            *timeUsed = 0;
            return -1;
        }

        themacops->hostif.loc_rd_reg(HST_TAGMSK_BANK, &hst_tagmsk_bank);
        themacops->hostif.loc_rd_reg(HST_TAGMSK_PTR, &hst_tagmsk_ptr);
        themacops->hostif.loc_rd_reg(HST_TAGMSK_LEN, &hst_tagmsk_len);

        /* Read in the host mask registers that we need. */
        for(i=0; i<8; i++) {
            themacops->hostif.loc_rd_reg(HST_TAGMSK_0_3+i, &hst_tagmsk_0_3[i]);
        }

        /* break out the remaining components of hst_tagmsk_desc_cfg */
        target   = (hst_tagmsk_desc_cfg>>1) & 0x07;
        action   = (hst_tagmsk_desc_cfg>>4) & 0x07;
        truncate = (hst_tagmsk_desc_cfg>>7) & 0x01;

        //target = 2;
        /* Initialize the stream writer. */
        str_wr.bits_written = 0;
        str_wr.pBuffer = &tx_buf[0];


        buildSelectCmdBuffer(target, action,  truncate, hst_tagmsk_bank, hst_tagmsk_ptr,
                             hst_tagmsk_len, hst_tagmsk_0_3, &str_wr);

        sendSelectCmdBuffer(themacops, &str_wr);

    } /* selCmd */

    *timeUsed = themacops->cpu.diff_us(timeStamp1);

    return 0;
}

/*
 * The following pragma sets the optimization level to low for this one function
 * only.  This eliminates what I believe to be an optimization error. The
 * line themacops->cpu.delay_ms(2);  is not being handled properly.
 */
int xmitSelectCmd_S2_inventoriedA(struct macops* themacops, unsigned int *timeUsed)
{
#define TRUNCATE_BIT 0x80
#define DESCRIPTOR_ENABLE_BIT 0x01

    unsigned char tx_buf[64];
    unsigned int hst_tagmsk_desc_cfg,
             hst_tagmsk_bank,
             hst_tagmsk_ptr,
             hst_tagmsk_len,
             hst_tagmsk_0_3[8]= {0},
                                target,
                                action,
                                truncate;
    unsigned int timeStamp1;
    STREAM_WRITER str_wr;

    themacops->cpu.get_lltimer(&timeStamp1);

    hst_tagmsk_desc_cfg = 0x05;		//S2_inventoriedA
    hst_tagmsk_bank = 0x01;
    hst_tagmsk_ptr = 0;
    hst_tagmsk_len = 0;

    /* break out the remaining components of hst_tagmsk_desc_cfg */
    target   = (hst_tagmsk_desc_cfg>>1) & 0x07;
    action   = (hst_tagmsk_desc_cfg>>4) & 0x07;
    truncate = (hst_tagmsk_desc_cfg>>7) & 0x01;

    //target = 2;
    /* Initialize the stream writer. */
    str_wr.bits_written = 0;
    str_wr.pBuffer = &tx_buf[0];


    buildSelectCmdBuffer(target, action,  truncate, hst_tagmsk_bank, hst_tagmsk_ptr,
                         hst_tagmsk_len, hst_tagmsk_0_3, &str_wr);

    sendSelectCmdBuffer(themacops, &str_wr);

    *timeUsed = themacops->cpu.diff_us(timeStamp1);
    return 0;
}


/*
 * Build and transmit the FMSH Extended Select command on the current antenna
 */
int xmitFmshExtendedSelectCmd(struct macops* themacops, unsigned int enableTagSuppression,
                              unsigned int enableSerializedTid, unsigned int *timeUsed)
{
    // TODO
    return 0;
}


/*
 * build an ISO180006C query command
 */
void xmitQueryCmd(struct macops* themacops,unsigned char q,unsigned char target,unsigned int hstQueryCfg)
{
    unsigned char queryCmd[3];
    unsigned char crc;
	  uint16_t regTxcfg;
	  int retval;
	  int status;
		  int hwj;
	  uint8_t query_flag, len_bit;
	  uint8_t start_send_flag;
	
    printf("%02X %02X %02X %02X %02X %02X\r\n", ((hstQueryCfg>>1)&0xf0), target, q, (themacops->rftc.rfcomm.DR & 0x02), (themacops->rftc.rfcomm.Miller_Num & 0x03), (themacops->rftc.rfcomm.DR & 0x01));

    queryCmd[0] = RFID_18K6C_QUERY<<4;
    queryCmd[0] |= (themacops->rftc.rfcomm.DR & 0x02)>>1; /* TRExt */
    queryCmd[0] |= (themacops->rftc.rfcomm.Miller_Num & 0x03) << 1;
    queryCmd[0] |= (themacops->rftc.rfcomm.DR & 0x01) << 3;

    queryCmd[1] = ((hstQueryCfg>>1)&0xf0) | target<<3 | q>>1;
    queryCmd[2] = (q<<7)&0x80;
    crc = crc5(queryCmd,17);
    queryCmd[2] = queryCmd[2] | (crc<<2);
	
    /* Send a preamble followed by the query command.  The TRUE parameter
       indicates the receiver should be turned on when transmit is complete. */
	
	start_send_flag=1;
	
	while(1)
		{
			if(start_send_flag  == 0x0)
		{
			break;
		}
		
			
    // CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		 	
    // do_udp();
			
		
		//================LG=================================
	    int16_t len = 0;
	    uint32_t wait_cnt = 0;
		
		    while ((len = getSn_RX_RSR(SOCK_UDPS)) <= 0) {
      
          wait_cnt = wait_cnt + 1;
					
					if(wait_cnt>0x3FFF0)
					 break;
					
       }
		
 
        recvfrom(SOCK_UDPS, buffw5500, len, remote_ip, &remote_port); /*W5500接收计算机发送来的数据*/
        receiver_helper_sel  = 1;
			  W5500_have_data_flag = 1;
		
		
		
//		if(buffw5500[0] == 0xC0)
//		    W5500_have_data_flag = 1 ;
//		
//		
//		if(buffw5500[0]  == 0xEF)
//		{
//		  W5500_have_data_flag = 0;
//			break;
//		}

		if(W5500_have_data_flag==1)
		{
			
      W5500_have_data_flag=0;
			len_bit = buffw5500[0] & 0x3F;
			
			if((buffw5500[0] & 0xC0) == 0xC0)
		    query_flag = 1 ;
			else
				query_flag = 0 ;
			
		if(query_flag)
		  {
				themacops->rftc.rfcomm.TxPreamble();
				themacops->rftc.rfcomm.TxBuffer(len_bit, &buffw5500[1], 0);
				query_flag = 0;
		  }
	  else
		  {	
				themacops->rftc.rfcomm.TxFrameSync();
				status = themacops->rftc.rfcomm.TxBuffer(len_bit, &buffw5500[1], 0);
		  }
			
				themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
				regTxcfg &= 0xFFDF;
				regTxcfg |= 0x40;
				themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);

		}
		
//			memset(buffw5500, 0, sizeof(buffw5500));
//    buffw5500[0]=0x00;
//		buffw5500[1]=0x00;
//		buffw5500[2]=0x00;	
//		buffw5500[3]=0x00;	
//    buffw5500[4]=0x00;
//		buffw5500[5]=0x00;
//		buffw5500[6]=0x00;	
//		buffw5500[7]=0x00;		
		
    iinchip_csoff(); // 0x002748

    IINCHIP_SpiSendData(0x00);
    IINCHIP_SpiSendData(0x27);
    IINCHIP_SpiSendData(0x48);	
		
		//================LG=================================		
		
//    themacops->rftc.rfcomm.TxPreamble();
//    themacops->rftc.rfcomm.TxBuffer(22, queryCmd, 0);

//    themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
//    regTxcfg &= 0xFFDF;
//    regTxcfg |= 0x40;
//    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);
			
		}

}

void hwxmitQueryCmd(struct macops* themacops,unsigned char q,unsigned char target,unsigned int hstQueryCfg, uint8_t * buff)
{
    unsigned char queryCmd[3];
    unsigned char crc;
	  uint16_t regTxcfg;
	  int retval;
	
    printf("%02X %02X %02X %02X %02X %02X\r\n", ((hstQueryCfg>>1)&0xf0), target, q, (themacops->rftc.rfcomm.DR & 0x02), (themacops->rftc.rfcomm.Miller_Num & 0x03), (themacops->rftc.rfcomm.DR & 0x01));

	  queryCmd[0]=buff[1];
	  queryCmd[1]=buff[2];
	  queryCmd[2]=buff[3];

	
    queryCmd[0] = RFID_18K6C_QUERY<<4;
    queryCmd[0] |= (themacops->rftc.rfcomm.DR & 0x02)>>1; /* TRExt */
    queryCmd[0] |= (themacops->rftc.rfcomm.Miller_Num & 0x03) << 1;
    queryCmd[0] |= (themacops->rftc.rfcomm.DR & 0x01) << 3;

    queryCmd[1] = ((hstQueryCfg>>1)&0xf0) | target<<3 | q>>1;
    queryCmd[2] = (q<<7)&0x80;
    crc = crc5(queryCmd,17);
    queryCmd[2] = queryCmd[2] | (crc<<2);
	
    /* Send a preamble followed by the query command.  The TRUE parameter
       indicates the receiver should be turned on when transmit is complete. */
    themacops->rftc.rfcomm.TxPreamble();
    themacops->rftc.rfcomm.TxBuffer(22, queryCmd, 0);

    themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    regTxcfg &= 0xFFDF;
    regTxcfg |= 0x40;
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);

}

int getRN16(struct macops* themacops,unsigned short *rn16,unsigned short flags,unsigned char session)
{
    unsigned short usec_timeout = 8000;
    int status=0;

    status = themacops->rftc.rfcomm.RxRN16(usec_timeout,rn16,flags,session);

    return status;
}


int xmitNak(struct macops* macops)
{
    int status=0;
    unsigned char nakCmd[2];

    nakCmd[0] = RFID_18K6C_NAK;

    macops->rftc.rfcomm.TxFrameSync();
    status = macops->rftc.rfcomm.TxBuffer(8, nakCmd, 0);

    return status;
}


void send4bits(struct macops* macops, char bits)
{
    unsigned char cmd[2];

    cmd[0] = bits;

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(4, cmd, 0);
}


void xmitQueryRep(struct macops* macops,unsigned char session)
{
    send4bits(macops, (session<<4)&0x30);
}

/* Put a minimal delay into the transmit fifo */
void xmitDummyDelay(struct macops* macops)
{
    //macops->rftc.rfcomm.TxInsertT2Delay(1);
    __NOP();
}

/* put a T4 delay into the transmit fifo.  */
void xmitT4Delay(struct macops* macops)
{
    macops->rftc.rfcomm.TxInsertT2Delay(macops->rftc.rfcomm.VarT4_delay); // 2xRTcal
}

void xmitQueryRep_NoRcv(struct macops* macops,unsigned char session)
{
    send4bits(macops, (session<<4)&0x30);
}


void xmitQueryRep_FS(struct macops* macops,unsigned char session)
{
    send4bits(macops, (session<<4)&0x30);
}

/*
 * Send a queryAdjust command.  The parameter upDn has three values:
 * -1 -> Q=Q-1
 *  0 -> No Change
 *  1 -> Q=Q+1
 */
void xmitQueryAdj(struct macops* macops,unsigned char session,signed char upDn)
{
    unsigned char cmd[2];

    cmd[0] = (RFID_18K6C_QUERYADJ<<4) | ((session<<2)&0x0C);
    cmd[1] = 0;
    if(upDn > 0) cmd[0] |= 0x03;
    if(upDn < 0) {
        cmd[0] |= 0x01;
        cmd[1] = 0x80;
    }

    macops->rftc.rfcomm.TxFrameSync();
    macops->rftc.rfcomm.TxBuffer(9, cmd, 0);
}


int getPcEpcCrcSerializedTid(struct macops* themacops,
                             unsigned char* pcEpcCrcSerTid,
                             unsigned short *epcLength,
                             int flags,
                             unsigned char session,
                             unsigned short *tidLength,
                             unsigned short rn16)
{
    int status=0,timeout=20000;
    unsigned int junk=0;
    unsigned short totalLength;

    totalLength = *epcLength;

    /* timeout is hard coded to 20000 us right now.  Should it change based on data rate? */
    status = themacops->rftc.rfcomm.RxPCEPCCRC16(timeout, pcEpcCrcSerTid,&totalLength,flags,session,rn16);

    /* assume no serialized TID as the starting point */
    *epcLength = totalLength;
    *tidLength = 0;

    if(status == -10)
    {
        /* turn on LED0 indicating a CRC error */
        //themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 0);
        status = PROTCRCERR;
    }

    if(status)
    {
        /* turn off LED1 indicating a bad read */
        if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
          //  themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1); //LG===========

        //themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1); //LG=====

        return status;
    }

    if(pcEpcCrcSerTid[0] != 0x30)
        junk++;

    themacops->cpu.beep_ctrl(OFF,0,0);
    themacops->cpu.beep_ctrl(ON, 3, 1);

    /* turn on LED1 indicating a good read */
    if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
        //themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 0); //LG==============

   // themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 0); //LG===========

    return 0;
}


/*********************************************************
 * Statistics gathering routines
*********************************************************/

static unsigned int cycleStats[NUM_INV_STAT],roundStats[NUM_INV_STAT],allStats[NUM_INV_STAT];

void clrInvStats(int flag)
{
    int i;

    for(i=0; i<NUM_INV_STAT; i++) {
        roundStats[i] = 0;
    }

    if(flag == 1) {
        for(i=0; i<NUM_INV_STAT; i++) {
            cycleStats[i] = 0;
        }
    }

    if(flag == 2) {
        for(i=0; i<NUM_INV_STAT; i++) {
            allStats[i] = 0;
        }
    }
}

unsigned int getInvAllStat(int index)
{
    return allStats[index];
}

unsigned int getInvCycleStat(int index)
{
    return cycleStats[index];
}

unsigned int getInvRoundStat(int index)
{
    return roundStats[index];
}

void incInvStat(int index)
{
    roundStats[index]++;
    cycleStats[index]++;
    allStats[index]++;
}

/* Post singulation match routine.  */
unsigned char getByte(int indx,unsigned char *array)
{
    int byte,bit;
    unsigned short val;

    byte = indx/8;
    bit = indx - byte*8;
    val = array[byte]<<8 | array[byte+1];
    return (unsigned char)(val>>(8-bit))&0xff;
}


int epcMatch(struct macops* macops, unsigned char *epc,int length)
{
    unsigned char epcDat[64];
    unsigned char mask[8] = {0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe};
    short bytes,bits,matchLength,matchOffset;
    short i;
    int flag;
    unsigned int hstMatchCfg;

    macops->hostif.loc_rd_reg(HST_INV_EPC_MATCH_CFG, &hstMatchCfg);

    /* if we should not match then always return a "matched" condition" */
    if ((hstMatchCfg & 1) == 0)
    {
        return 0;
    }

    matchLength = (hstMatchCfg>>2)&0x1ff;
    matchOffset = (hstMatchCfg>>11)&0x1ff;

    /* if the compare takes us beyond the epc then return a match fail */
    if (matchLength+matchOffset > length)
    {
        return 1;
    }

    for (i=0; i<16; i++)
    {
        macops->hostif.loc_rd_reg(HST_INV_EPCDAT_0_3+i, (unsigned int*)&epcDat[i*4]);
    }

    flag=0;

    bytes = matchLength/8;
    bits = matchLength-bytes*8;

    for (i=0; i<bytes; i++)
    {
        if (epcDat[i] != getByte(matchOffset+(i*8),epc))
        {
            flag = 1;
            break;
        }
    }

    if (bits)
    {
        if ((epcDat[bytes] ^ getByte(matchOffset+(bytes*8),epc)) & mask[bits-1])
        {
            flag = 1;
        }
    }

    /* invert match flag if this should return true on epc mismatch */
    flag = flag ^ ((hstMatchCfg>>1)&1);

    return flag;
}

