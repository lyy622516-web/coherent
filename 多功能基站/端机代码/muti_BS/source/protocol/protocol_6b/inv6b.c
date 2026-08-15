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
 * Build the selecteq command from the inputs, and return the bit-stream command buffer
 */
void build6bSelectEQCmdBuffer(
    unsigned char cmd,
    unsigned char Address,
    unsigned char mask,
    unsigned char WORD_DATA[],
    PSTREAM_WRITER pstr_wr)
{
    unsigned short crc_value;
    //uint8_t selecteq[20] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    /* Write the selecteq Command. */
    WriteBitStream(pstr_wr, cmd, 8, 1, DIR_OFFSET_FROM_LSB);       /* CMD         */
    WriteBitStream(pstr_wr, Address, 8, 1, DIR_OFFSET_FROM_LSB);   /* Address    */
    WriteBitStream(pstr_wr, mask, 8, 1, DIR_OFFSET_FROM_LSB);      /* mask      */
    for(uint8_t i = 0; i < 8; i++)
    {
        WriteBitStream(pstr_wr, WORD_DATA[i], 8, 1, DIR_MSB_TO_LSB);
    }
    /* Write the CRC-16 for the bit stream. */
    crc_value = ~crc16(pstr_wr->pBuffer, (unsigned short)pstr_wr->bits_written);
    WriteBitStream(pstr_wr, crc_value, 16, 2, DIR_OFFSET_FROM_LSB);
}

/*
 * Transmit the sort command on the current antenna
 */
void send6bSelsetEQCmdBuffer(struct macops* themacops, PSTREAM_WRITER pstr_wr)
{
    /* Write the actual TX buffer. */
    themacops->rftc.rfcomm6b.TxPreamble();
    themacops->rftc.rfcomm6b.TxBuffer(pstr_wr->bits_written, pstr_wr->pBuffer, 0);
    //xmit6bDelay(themacops);
}

int xmit6bSelsetEQCmd(struct macops* themacops, unsigned int *timeUsed)
{
    unsigned char txbuf[64];
    unsigned char cmd=01;
    unsigned char Address=0;
    unsigned char mask=0xFF;
    unsigned char WORD_DATA[8]= {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    unsigned int timestamp;
    STREAM_WRITER str_wr;
    themacops->cpu.get_lltimer(&timestamp);
    /* Read in the host registers that we need. */
    /* Initialize the stream writer. */
    str_wr.bits_written = 0;
    str_wr.pBuffer = &txbuf[0];
    build6bSelectEQCmdBuffer(cmd,
                             Address,
                             mask,
                             &WORD_DATA[0],
                             &str_wr);

    send6bSelsetEQCmdBuffer(themacops, &str_wr);
    /* selset_eq command */
    *timeUsed = themacops->cpu.diff_us(timestamp);

    return 0;
}

/*
 * build query command
 */
void xmit6bCmd(struct macops* themacops,unsigned char Cmd)
{
    //uint8_t init[10] = {0x0A, 0xBF, 0x45};
    unsigned char initCmd[3];
    unsigned short crc;
    initCmd[0]  = Cmd;
    crc = ~crc16(initCmd,8);
    initCmd[1] = crc>>8;
    initCmd[2] = crc;
    themacops->rftc.rfcomm6b.TxPreamble();
    themacops->rftc.rfcomm6b.TxBuffer(24, initCmd, 0);
}
/*
 * build query command
 */
void xmit6bDataReadCmd(struct macops* themacops,unsigned char WORD_DATA[],unsigned char Address)
{
    unsigned char DataReadCmd[12];
    unsigned short crc;
    DataReadCmd[0]  = 0x0C;
    memcpy(DataReadCmd+1,WORD_DATA,8);
    DataReadCmd[9] = Address;
    crc = ~crc16(DataReadCmd,80);
    DataReadCmd[10] = crc>>8;
    DataReadCmd[11] = crc;
    themacops->rftc.rfcomm6b.TxPreamble();
    themacops->rftc.rfcomm6b.TxBuffer(96, DataReadCmd, 0);
}
/*
 * build InitCmd
 */
void xmit6bInitCmd(struct macops* themacops)
{
    xmit6bCmd(themacops,0x0A);
}

/*
 * build InitCmd
 */
void xmit6bResendCmd(struct macops* themacops)
{
    xmit6bCmd(themacops,0x15);
}
/*
 * build FailCmd
 */
void xmit6bFailCmd(struct macops* themacops)
{
    xmit6bCmd(themacops,0x08);
}
/*
 * build FailCmd
 */
void xmit6bSuccessCmd(struct macops* themacops)
{
    xmit6bCmd(themacops,0x09);
}

/* put a T4 delay into the transmit fifo.  */
void xmit6bDelay(struct macops* macops)
{
    macops->rftc.rfcomm6b.TxInsertT2Delay(macops->rftc.rfcomm6b.VarT4_delay); // 3Tc
}

int get6bPcEpcCrc(struct macops* themacops,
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
    status = themacops->rftc.rfcomm6b.RxPCEPCCRC16(timeout,smode,pcEpcCrc,&totalLength,flags,session,rn16);

    /* assume no serialized TID as the starting point */
    *epcLength = totalLength;
    *tidLength = 0;

    if(status == -10)
    {
        /* turn on LED0 indicating a CRC error */
        //status = PROTCRCERR;
    }
    if(status)
    {
        /* turn off LED1 indicating a bad read */
        if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
           // themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1); //LG=========

        themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1);

        return status;
    }
    themacops->cpu.delay_us(500);
    themacops->cpu.beep_ctrl(OFF,0,0);
    themacops->cpu.beep_ctrl(ON, 3, 1);
    /* turn on LED1 indicating a good read */
    if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
       // themacops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 0); //LG=========

    themacops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 0);

    return 0;
}
