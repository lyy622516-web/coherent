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
#include "mac.h"
#include "seccom29k.h"

#if defined(SUPPORT_29K) && GB_SECCOMM

extern int rftc_tx_framesync(void);
extern int rftc_tx_buffer(unsigned short bitlen, unsigned char *pBuf, unsigned short flags);
extern int rftc_rx_buffer(unsigned short usTimeout, unsigned short bitlen, unsigned char *pBuf);
extern int rftc_rx_tag_response29k(unsigned short usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle);


extern void EnableSE(int onoff);
extern void jmemcpy(unsigned char* dest, unsigned char* src, int len);
extern void jmemcpy2(unsigned char* dest, const char* src, int len);
extern int jstrcmp(unsigned char* str1, unsigned char* str2, int len);
extern unsigned char SendRecApdu(unsigned char* CmdBuf, unsigned int CmdLen, unsigned char* RecBuf, unsigned int* retlen);


extern int gbEncry(unsigned char resp[], unsigned char cmd[], unsigned short *cmdbitlen);
extern int gbDecry(unsigned char cmd[], unsigned short *cmdbitlen);



///////////////////////////////////////////////////////////////////////////////

#define RFID_29K_GETSECPARA 0xAE
#define RFID_29K_REQSAUTH	0xA0
#define RFID_29K_MULSAUTH	0xA1
#define RFID_29K_SECCOMM	0xAD

#define STREAM_LEN	200

struct tagInfoStr
{
    unsigned short handle;
    unsigned char  tid[8];
    unsigned char  secparam[6];
    unsigned char  stream[STREAM_LEN+2];
    int authOK;
    int bitlen;
};

static struct tagInfoStr tagInfo;
static unsigned char lastcmd;


/*********************************************************************************************************
** 函数名称: checkSecCmd
** 函数功能:
** 输入参数: cmd: [输入]
**			 bitlen: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int checkSecCmd(unsigned char cmd, int bitlen)
{
    lastcmd = cmd;
    if(bitlen < 8)
    {
        tagInfo.authOK = 0;
        return 1;
    }

    switch(cmd)
    {
    case 0xAE:  // get sec param
    case 0xA0:  // req sec auth
    case 0xB3:  // SAuth
    case 0xAC:  // Get SAuth
    case 0xA1:	// Mul SAuth
    case 0xB2:	// get rn
    case 0xB4:  // refresh rn
    case 0xA3:	// access
    case 0xA5:  // read
    case 0xA6:  // write
    case 0xA7:  // erase
    case 0xA8:  // lock
    case 0xA9:  // kill
        return 0;
    default:
        tagInfo.authOK = 0;
        return 1;
    }
}

/*********************************************************************************************************
** 函数名称: getSecRespLen
** 函数功能:
** 输入参数: cmd: [输入/出]
**			 bitlen: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int getSecRespLen(unsigned char cmd, int bitlen)
{
    switch(cmd)
    {
    case 0xAE:  // get sec param
    case 0xA0:  // req sec auth
    case 0xB3:  // SAuth
    case 0xAC:  // Get SAuth
    case 0xA1:	// Mul SAuth
        return bitlen;
    case 0xB2:	// get rn
        return (8+16+16+16+16);
    case 0xB4:	//refresh rn
        return (8+16+16+16+16);
    case 0xA3:	// access
        return 40;
    case 0xA5:  // read
        return bitlen+16;
    case 0xA6:  // write
    case 0xA7:  // erase
    case 0xA8:  // lock
    case 0xA9:  // kill
        return 40;
    default:
        return bitlen;
    }
}

/*********************************************************************************************************
** 函数名称: gbTxPreamble
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int  gbTxPreamble(void)
{
    return  0;
}


/*********************************************************************************************************
** 函数名称: gbTxCmd
** 函数功能:	
** 输入参数: bitlen: [输入/出] 
**			 pBuf: [输入/出] 
**			 flags: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int  gbTxCmd(unsigned short bitlen, unsigned char *pBuf, unsigned short flags)
{
    unsigned char cmdbuf[132];

    checkSecCmd(pBuf[0], bitlen);

    if(tagInfo.authOK == 0)
    {
        rftc_tx_framesync();
        return rftc_tx_buffer(bitlen, pBuf, flags);
    }


    if(bitlen > 128*8)
    {
        return 1;
    }
    if(gbEncry(cmdbuf, pBuf, &bitlen))
    {
        return 2;
    }

    rftc_tx_framesync();
    return rftc_tx_buffer(bitlen, cmdbuf, flags);
}


/*********************************************************************************************************
** 函数名称: gbRxResp
** 函数功能:	
** 输入参数: usTimeout: [输入/出] 
**			 bitlen: [输入/出] 
**			 pBuf: [输入/出] 
**			 handle: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int gbRxResp(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf, unsigned short handle)
{
    int ret;
    unsigned char resp[132];

    if(tagInfo.authOK == 0)
    {
        return  rftc_rx_tag_response29k(usTimeout, bitlen, pBuf, handle);
    }

    bitlen = getSecRespLen(lastcmd, bitlen);

    if(bitlen > 132*8)
        return 1;


    ret = rftc_rx_tag_response29k(usTimeout+2000, bitlen, resp, handle);
    if(ret)
        return ret;

    if(gbDecry(resp, &bitlen))
        return 2;

    jmemcpy(pBuf, resp, (bitlen+7)/8);

    return ret;

}


/*********************************************************************************************************
** 函数名称: gbRxBuffer
** 函数功能:	
** 输入参数: usTimeout: [输入/出] 
**			 bitlen: [输入/出] 
**			 pBuf: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int gbRxBuffer(unsigned int usTimeout, unsigned short bitlen, unsigned char *pBuf)
{
    int ret;
    unsigned char resp[132];

    if(tagInfo.authOK == 0)
    {
        return rftc_rx_buffer(usTimeout, bitlen, pBuf);
    }

    bitlen = getSecRespLen(lastcmd, bitlen);

    if(bitlen > 132*8)
        return 1;
    ret = rftc_rx_buffer(usTimeout+2000, bitlen, resp);
    if(ret)
        return ret;

    if(gbDecry(resp, &bitlen))
        return 2;

    jmemcpy(pBuf, resp, (bitlen+7)/8);

    return ret;
}


/*********************************************************************************************************
** 函数名称: AuthTagCmd
** 函数功能:	
** 输入参数: themacops: [输入/出] 
**			 cmd: [输入/出] 
**			 cmdlen: [输入/出] 
**			 resp: [输入/出] 
**			 retlen: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int AuthTagCmd(struct macops* themacops, unsigned char *cmd, int cmdlen, unsigned char *resp, int retlen)
{
    int status;
    unsigned short crc;

    //cmd[0] = 0xAE;
    cmd[cmdlen++] = tagInfo.handle>>8;
    cmd[cmdlen++] = tagInfo.handle;
    crc = ~crc16(cmd, cmdlen*8);
    cmd[cmdlen++] = crc>>8;
    cmd[cmdlen++] = crc;

    themacops->rftc.rfcomm29k.TxPreamble();
    themacops->rftc.rfcomm29k.TxBuffer(cmdlen*8, cmd, 0);

    /* wait for tag response */
    status = themacops->rftc.rfcomm29k.RxBuffer(40000, retlen, resp);

    if(status == -10)
        return PROT_ACCESS_ERROR_BAD_CRC;
    if(status)
        return PROT_ACCESS_ERROR_NO_REPLY; /* timeout */
    return PROT_ACCESS_ERROR_NONE;
}


/*********************************************************************************************************
** 函数名称: addTail
** 函数功能:	
** 输入参数: buf: [输入/出] 
**			 value: [输入/出] 
**			 pos: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static void addTail(unsigned char *buf, unsigned short value, int pos)
{
    int pos1 = pos/8;
    int offset = pos%8;
    unsigned int temp = value;
    unsigned char ch;

    temp <<= (8-offset);

    ch = temp>>16;
    ch |= (buf[pos1] & (~(0xFF>>offset)));
    buf[pos1++] = ch;
    buf[pos1++] = (temp>>8);
    buf[pos1] = temp;
}


/*********************************************************************************************************
** 函数名称: getTail
** 函数功能:	
** 输入参数: buf: [输入/出] 
**			 pos: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static unsigned short getTail(unsigned char *buf, int pos)
{
    unsigned int temp;
    int pos1 = pos/8;

    temp = buf[pos1++];
    temp <<= 8;
    temp |= buf[pos1++];
    temp <<= 8;
    temp |= buf[pos1];
    temp >>= (8-(pos%8));
    return temp;
}

/*********************************************************************************************************
** 函数名称: xmit29kSecComm
** 函数功能:	
** 输入参数: themacops: [输入/出] 
**			 handle: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int xmit29kSecComm(struct macops* macops, unsigned short handle)
{
    unsigned char readCmd[39];
    unsigned short crc;
    
		readCmd[0] = RFID_29K_SEC_COM;
		readCmd[1] = 0;
		readCmd[2] = 32;
		readCmd[35] = handle>>8;
		readCmd[36] = handle;
		crc = ~crc16(readCmd, 34 * 8);
		readCmd[37] = crc>>8;
		readCmd[38] = crc;
    
    macops->rftc.rfcomm29k.TxPreamble();
    macops->rftc.rfcomm29k.TxBuffer(312, readCmd, 0);
    return PROT_ACCESS_ERROR_NONE;
}
/*********************************************************************************************************
** 函数名称: gbReqAuthen
** 函数功能:	
** 输入参数: themacops: [输入/出] 
**			 rnd[4]: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static int gbReqAuthen(struct macops* themacops,unsigned char rnd[4])
{
    unsigned char cmd[16];
    unsigned char resp[32];

    cmd[0] = RFID_29K_REQSAUTH; //

    if(AuthTagCmd(themacops, cmd, 1, resp, 32+16+16))
        return 1;

    jmemcpy(rnd, resp, 4);

    return 0;
}


/*********************************************************************************************************
** 函数名称: gbAuthen1
** 函数功能:	
** 输入参数: themacops: [输入/出] 
**			 resp[]: [输入/出] 
**			 token2[]: [输入/出] 
**			 len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static int gbAuthen1(struct macops* themacops, unsigned char resp[], unsigned char token2[], int len)
{
    // cmd:  A1 + 8字节数据 + handle + crc16
    // resp: state(1byte) + token2(8bytes) + handle(2bytes) + crc16
    unsigned char cmd[32];
    int ret ;

    cmd[0] = RFID_29K_MULSAUTH;
    jmemcpy(&cmd[1], token2, len);
    ret = AuthTagCmd(themacops, cmd, len+1, resp, 8+8*8+16+16);
    if(ret)
        return 1;
    return 0;
}


/*********************************************************************************************************
** 函数名称: gbGetSecParam
** 函数功能:	
** 输入参数: themacops: [输入/出] 
**			 handle: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static int gbGetSecParam(struct macops* themacops, unsigned short handle)
{
    unsigned char cmd[16];
    unsigned char resp[32];

    cmd[0] = 0xAE; //

    if(AuthTagCmd(themacops, cmd, 1, resp, 144))
        return 1;

    if(tagInfo.handle != ((resp[14]<<8)+resp[15]))
    {
        return 2;
    }
    jmemcpy(tagInfo.secparam, resp, 6);            /*转存安全参数*/

    jmemcpy(tagInfo.tid, &resp[6], 8);            /*转存tid*/

    return 0;
}


/*********************************************************************************************************
** 函数名称: gbClrAuthFlag
** 函数功能:	
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void gbClrAuthFlag(void)
{
    tagInfo.authOK = 0;
}


/*********************************************************************************************************
** 函数名称: gbAuthProc
** 函数功能:	
** 输入参数: macops*themacops: [输入/出] 
**			 handle: [输入/出] 
**			 enable: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int gbAuthProc(struct macops*themacops, u16 handle, int enable)
{
    int result;
    int ret;

    unsigned char rnd[16];
    unsigned char apdu[64];
    unsigned char resp[64];

    unsigned int retlen;

    // clear auth ok flag
    tagInfo.authOK = 0;
    tagInfo.handle = handle;

    if(enable==0)
    {
        return 0;
    }

    while(1)
    {
        result = gbGetSecParam(themacops, handle);
        if(result)	//获取安全参数失败，按明文操作
        {
            ret = 0x21;
            break;
        }

        result = (tagInfo.secparam[0]>>6);

        if(result == 0x03)
        {
        }
        else
        {
            // 不需要加解密操作
            return 0;
        }
        if(gbReqAuthen(themacops, rnd))
        {
            ret = 0x23;
            break;
        }

        EnableSE(1);
        //select file : DF01
        jmemcpy2(apdu, "\x00\xA4\x00\x00\x02\xDF\x01", 7);

        if(SendRecApdu(apdu, 7, resp, &retlen))
        {
            ret = 1;
            break;
        }
        if(jstrcmp(resp, (unsigned char*)"\x6F\x09\x84\x07\xCA\x00\x00\x00\x33\x01\x01\x90\x00",13) != 0)
        {
            ret = 2;
            break;
        }

        jmemcpy2(apdu, "\x80\xF0\x00\x01\x0C", 5);	//认证1
        jmemcpy(&apdu[5], rnd, 4);	   			//随机数
        jmemcpy(&apdu[9], tagInfo.tid, 8);  	//分散因子
        apdu[17] = 0x08;			//Le
        ret = SendRecApdu(apdu, 18, resp, &retlen);

        if(ret)
        {
            ret = 4;
            break;
        }
        if(retlen != 10)
        {
            ret = 5;
            break;
        }
        if((resp[retlen-2]!=0x90)||(resp[retlen-1]!=0x00))
        {
            ret = 6;
            break;
        }
        if(gbAuthen1(themacops, resp, resp, 8))
        {
            ret = 7;
            break;
        }
        if(resp[0] != 0)
        {
            ret = 8;
            break;
        }
        // authencation 2
        jmemcpy2(apdu, "\x80\xF2\x00\x00\x09", 5);
        jmemcpy(&apdu[5], &resp[1], 8);
        apdu[13] = STREAM_LEN;		//Le crypto stream length

        ret = SendRecApdu(apdu, 14, tagInfo.stream, &retlen);
        // get crypto stream: 80 1C 00 00 Le(bytes)
        if(ret != 0)
        {
            ret = 9;
            break;
        }
        if(retlen != apdu[13]+2)
        {
            ret = 10;
            break;
        }
        if((tagInfo.stream[retlen-2]!=0x90)||(tagInfo.stream[retlen-1]!=0x00))
        {
            ret = 11;
            break;
        }

        tagInfo.bitlen = (retlen-2)*8;
        tagInfo.authOK =  1;


        return 0;
    }
    if(ret<0x20)
    {
        EnableSE(0);
    }

    return ret;
}


/*********************************************************************************************************
** 函数名称: LeftShift
** 函数功能:	
** 输入参数: bitlen: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
static void LeftShift(int bitlen)
{
    int i;
    int offset;
    int pos;

    tagInfo.bitlen -= bitlen;

    if(bitlen==0)
    {
        return;
    }
    if((bitlen%8)==0)
    {
        pos = bitlen/8;
        jmemcpy(tagInfo.stream, &tagInfo.stream[pos], STREAM_LEN - pos);
    }
    else
    {
        pos    = bitlen/8;
        offset = bitlen%8;

        for(i=0; i<STREAM_LEN-pos; i++)
        {
            tagInfo.stream[i] = (tagInfo.stream[pos+i]<<offset)|(tagInfo.stream[pos+1+i]>>(8-offset));
        }
    }
}


/*********************************************************************************************************
** 函数名称: gbEncry
** 函数功能:	
** 输入参数: resp[]: [输入/出] 
**			 cmd[]: [输入/出] 
**			 cmdbitlen: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int gbEncry(unsigned char resp[], unsigned char cmd[], unsigned short *cmdbitlen)
{
    int i;
    unsigned short handle, crc;

    int bitlen = *cmdbitlen-32;

    if(*cmdbitlen <= 32)
    {
        return 1;
    }

    if(tagInfo.bitlen < bitlen)
    {
        return 2;
    }
    handle = getTail(cmd, bitlen);

    resp[0] = RFID_29K_SECCOMM;
    resp[1] = bitlen>>8;
    resp[2] = bitlen;


    for(i=0; i<(bitlen+7)/8; i++)
    {
        resp[i+3] = cmd[i]^tagInfo.stream[i];
    }

    LeftShift(bitlen);

    bitlen += 24;
    addTail(resp, handle, bitlen);
    bitlen += 16;
    crc = ~crc16(resp, bitlen);
    addTail(resp, crc, bitlen);
    *cmdbitlen = bitlen +16;

    return 0;
}


/*********************************************************************************************************
** 函数名称: gbDecry
** 函数功能:	
** 输入参数: buf[]: [输入/出] 
**			 bitlen: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int gbDecry(unsigned char buf[], unsigned short *bitlen)
{
    int i;
    int databit;
    unsigned short handle, crc;
    // check crc ?

    //resp[0] = en_data[0];
    //
    //
    if(*bitlen == (8+16+16))
    {
        return 0;
    }
    if(*bitlen <= (8+16+16+16))
    {
        return 1;
    }

    databit = (buf[1]<<8) + buf[2];

    if((databit + 8 + 48) != *bitlen)
    {
        return 1;
    }

    if(tagInfo.bitlen < databit)
    {
        return 2;
    }

    handle = getTail(buf, *bitlen-32);

    switch(lastcmd)
    {
    case 0xB2: 	//get rn
    {
        if(buf[0])
        {
            return 3;
        }
        buf[0] = buf[3] ^tagInfo.stream[0];
        buf[1] = buf[4] ^tagInfo.stream[1];
        addTail(buf, handle, 16);
        crc  = ~crc16(buf, 32);
        addTail(buf, crc,  32);
        *bitlen = 48;

        break;
    }
    case 0xB4:  //refresh sn
    {
        if(buf[0])
        {
            return 3;
        }

        buf[0] = buf[3] ^tagInfo.stream[0];
        buf[1] = buf[4] ^tagInfo.stream[1];
        *bitlen = 16;
        break;
    }
    default:
    {
        for(i=0; i<(databit+7)/8; i++)
        {
            buf[i+1] = buf[i+3]^tagInfo.stream[i];
        }
        *bitlen = *bitlen - 16;
        addTail(buf, handle, *bitlen-32);
        crc  = ~crc16(buf, *bitlen-16);
        addTail(buf, crc, *bitlen - 16);
        break;
    }
    }

    LeftShift(databit);

    return 0;
}

#endif



