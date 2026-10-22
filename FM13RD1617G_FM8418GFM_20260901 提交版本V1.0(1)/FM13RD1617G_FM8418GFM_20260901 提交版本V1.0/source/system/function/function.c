/**
************************************* Copyright ******************************
* (C) Copyright 2019,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : function.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2019-03-19
* Description:
*******************************************************************************/

#include "function.h"
#include "flash.h"

/**
  * @brief  Convert Hex 32Bits value into char
  * @param  value: value to convert
  * @param  pbuf: pointer to the buffer
  * @param  len: buffer length
  * @retval None
  */
void IntToUnicode (uint32_t value, uint8_t *pbuf, uint8_t len)
{
    uint8_t idx = 0;

    for( idx = 0 ; idx < len ; idx ++)
    {
        if( ((value >> 28)) < 0xA )
        {
            pbuf[ 2* idx] = (value >> 28) + '0';
        }
        else
        {
            pbuf[2* idx] = (value >> 28) + 'A' - 10;
        }

        value = value << 4;

        pbuf[ 2* idx + 1] = 0;
    }
}

//整形转换成字符串
u8 uitoa(u16 n,u8* s)
{
    u16 i=0,j;
    u16 len=0;
    u8 tmp[7] = {0};

    do
    {
        tmp[i++] = n%10+'0';	//取下一个数字
    }
    while((n/=10)>0);		//删除该数字

    len = i;

    for(j=0; j<len; j++,i--)		//逆序储存
    {
        s[j] = tmp[i-1];
    }

    return len;
}

//求平方
u32 power(u8 n)
{
    u8 i;
    u32 t;

    t = 1;
    for(i=0; i<n; i++)
        t *= 2;

    return t;

}

//m^n计算
u32 calpow(u8 m,u8 n)
{
    u32 result=1;
    while(n--)result*=m;
    return result;
}


//计算CRC
u16 UpdateCrc(u8 ch, u16 *lpwCrc)
{
    ch = (ch^(u8)((*lpwCrc) & 0x00FF));
    ch = (ch^(ch<<4));
    *lpwCrc = (*lpwCrc >> 8)^((u16)ch << 8)^((u16)ch<<3)^((u16)ch>>4);
    return(*lpwCrc);
}

u16 ComputeCrc(const u16 InitCRC, const u8 *Data, const u32 Length)
{
    u8 chBlock;
    u32  InLength=Length;
    u16 wCrc =InitCRC;
    do
    {
        chBlock = *Data++;
        UpdateCrc(chBlock, &wCrc);
    } while (--InLength);
    return ~wCrc; ;
}

u16 CalculateIapCrc(void)
{
    return ComputeCrc(0xffff,(u8 *)PROGRAM_IAP_BASE,PROGRAM_IAP_LENGTH);
}

u16 CalculateAppCrc(void)
{
    return ComputeCrc(0xffff,(u8 *)PROGRAM_APP_BASE,PROGRAM_APP_LENGTH);
}


#define CRC_16_CCITT 0x1021
static const U16 CRC_CCITT_table[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7, 0x8108, 0x9129,
    0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7, 0x62d6, 0x9339, 0x8318,
    0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485, 0xa56a, 0xb54b,
    0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4, 0xb75b, 0xa77a,
    0x9719, 0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc,
    0x48c4, 0x58e5, 0x6886, 0x78a7, 0x0840, 0x1861, 0x2802, 0x3823, 0xc9cc, 0xd9ed,
    0xe98e, 0xf9af, 0x8948, 0x9969, 0xa90a, 0xb92b,
    0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50, 0x3a33, 0x2a12, 0xdbfd, 0xcbdc,
    0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b, 0xab1a,
    0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41, 0xedae, 0xfd8f,
    0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49,
    0x7e97, 0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70, 0xff9f, 0xefbe,
    0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78,
    0x9188, 0x81a9, 0xb1ca, 0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f, 0x1080, 0x00a1,
    0x30c2, 0x20e3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d, 0xd31c, 0xe37f, 0xf35e, 0x02b1, 0x1290,
    0x22f3, 0x32d2, 0x4235, 0x5214, 0x6277, 0x7256,
    0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c, 0xc50d, 0x34e2, 0x24c3,
    0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c, 0x26d3, 0x36f2,
    0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xd94c, 0xc96d, 0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab, 0x5844, 0x4865,
    0x7806, 0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3,
    0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e, 0x8bf9, 0x9bd8, 0xabbb, 0xbb9a, 0x4a75, 0x5a54,
    0x6a37, 0x7a16, 0x0af1, 0x1ad0, 0x2ab3, 0x3a92,
    0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b, 0x9de8, 0x8dc9, 0x7c26, 0x6c07,
    0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0, 0x0cc1,
    0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8, 0x6e17, 0x7e36, 
	0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0
};

/******函数名:CRC16_CCITT() *********************
* *
功能描述:
* 这个函数为系统的 CRC16 的计算函数， 将给定的 CRC 值和要
* 计算的数据做 CRC 计算并将计算结果赋予前面给定的 CRC 值。
* 计算公式：
* CRC_16= x^16 + x^12 + x^5 + 1
* *
调用参数:
* pchMsg 要计算的数据直针
* wDataLen 数据长度
* 返回值:
* wCRC 函数新计算的 CRC 值
* 函数代码:
*/
u16 CRC16_CCITT(u8* pchMsg, u16 wDataLen) // 1. MSB first; 2. Initial value is 0000;
{
    u8 i, chChar;
    u16 wCRC = 0;
    while (wDataLen--)
    {
        chChar = *pchMsg++;
        wCRC ^= (((u16)chChar) << 8);
        for (i = 0; i < 8; i++)
        {
            if (wCRC & 0x8000)
                wCRC = (wCRC << 1) ^ CRC_16_CCITT;
            else
                wCRC <<= 1;
        }
    }
    return wCRC;
}

/*
*****函数名:CRC16_CCITT_CalateByte() *********************
* *
功能描述:
* 这个函数为系统的 CRC16 的计算函数， 将给定的 CRC 值和要
* 计算的数据做 CRC 计算并将计算结果赋予前面给定的 CRC 值。
* 计算公式：
* CRC_16= x^16 + x^12 + x^5 + 1
* 调用参数:
* CRC_byte 要计算的数据
* last_CRC_value 上次计算的 CRC 值
* 返回值:
* 函数新计算的 CRC 值
* 函数代码:
*/
U16 CRC16_CCITT_CalateByte(U8 CheckByte, U16 LastCRC)
{
    return (LastCRC << 8) ^ CRC_CCITT_table[(LastCRC >> 8) ^ CheckByte];
}

/*
*****函数名:CRC16_CalculateBuf() *********************
* *
功能描述:
* 这个函数为系统的 CRC16 的计算函数， 计算指定地址和个数
* 的数据的 CRC_16 的校验值.
* 计算公式：
* CRC_16= x^16 + x^15 + x^2 + 1
* *
调用参数:
* ptr 计算的数据起始地址
len 计算的数据长度
* 返回值:
* 函数计算的 CRC 值
* 函数代码:
*/
U16 CRC16_CCITT_CalculateBuf(U8 *ptr, U16 len)
{
    U16 crc_result = 0x0000;
    while (len--)
    {
        crc_result = CRC16_CCITT_CalateByte(*ptr, crc_result);
        ptr++;
    }
    return crc_result;
}


/*********************************************************************************************************
** 函数名称:	CalcBCC
** 函数功能:	计算bcc校验码
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 CalcBCC(u8 *ibuf,u16 ilen)
{
    u8 BCC = 0x00;
    u16 i=0;
    for(i=0; i<ilen; i++)
    {
        BCC=BCC^ibuf[i];
    }

    return BCC;
}

/*********************************************************************************************************
** 函数名称: CalcSum
** 函数功能: Function to calculate the sum of a data string	
** 输入参数: buf: [输入/出] 
**			 ilen: [输入/出] 
** 输出参数: 无
** 返回值:   和
*********************************************************************************************************/
u32 CalcSum(u8 *ibuf, u16 ilen)
{
    u32 sum = 0;
    for (u16 i = 0; i < ilen; i++) 
	{
        sum += ibuf[i];
    }
    return sum;
}

/*
// C prototype : void StrToHex(BYTE *pbDest, BYTE *pbSrc, int nLen)
// parameter(s): [OUT] pbDest - 输出缓冲区
//	 [IN] pbSrc - 字符串
//	 [IN] nLen - 16进制数的字节数(字符串的长度/2)
// return value:
// remarks : 将字符串转化为16进制数
*/
void StrToHex(BYTE *pbDest, BYTE *pbSrc, int nLen)
{
    char h1,h2;
    BYTE s1,s2;
    int i;

    for (i=0; i<nLen; i++)
    {
        h1 = pbSrc[2*i];
        h2 = pbSrc[2*i+1];

        s1 = toupper(h1) - 0x30;
        if (s1 > 9)
            s1 -= 7;

        s2 = toupper(h2) - 0x30;
        if (s2 > 9)
            s2 -= 7;

        pbDest[i] = s1*16 + s2;
    }
}

/*
// C prototype : void HexToStr(BYTE *pbDest, BYTE *pbSrc, int nLen)
// parameter(s): [OUT] pbDest - 存放目标字符串
//	 [IN] pbSrc - 输入16进制数的起始地址
//	 [IN] nLen - 16进制数的字节数
// return value:
// remarks : 将16进制数转化为字符串
*/
void HexToStr(BYTE *pbDest, BYTE *pbSrc, int nLen)
{
    char	ddl,ddh;
    int i;

    for (i=0; i<nLen; i++)
    {
        ddh = 48 + pbSrc[i] / 16;
        ddl = 48 + pbSrc[i] % 16;
        if (ddh > 57) ddh = ddh + 7;
        if (ddl > 57) ddl = ddl + 7;
        pbDest[i*2] = ddh;
        pbDest[i*2+1] = ddl;
    }

    pbDest[nLen*2] = '\0';
}

//数组->32bit 低字节在前
U32 le32p_to_cpu(U8*p)
{
    return (U32)((p[3]<<24)|(p[2]<<16)|(p[1]<<8)|p[0]);
}

//数组->32bit 高字节在前
U32 be32p_to_cpu(const U8*p)
{
    return (U32)((p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3]);
}

//32bit->数组 低字节在前
void cpu_to_le32p(U8*p, U32 n)
{
    p[3] = (U8)(n>>24);
    p[2] = (U8)(n>>16);
    p[1] = (U8)(n>>8);
    p[0] = (U8)(n);
}

//32bit->数组 高字节在前
void cpu_to_be32p(U8*p, U32 n)
{
    p[0] = (U8)(n>>24);
    p[1] = (U8)(n>>16);
    p[2] = (U8)(n>>8);
    p[3] = (U8)(n);
}

//数组->24bit 低字节在前
U32 le24p_to_cpu(U8*p)
{
    return (U32)((p[2]<<16)|(p[1]<<8)|p[0]);
}

//数组->16bit 低字节在前
U32 le16p_to_cpu(const U8*p)
{
    return (U32)((p[1]<<8)|p[0]);
}

//数组->16bit 高字节在前
U32 be16p_to_cpu(U8*p)
{
    return (U32)((p[0]<<8)|p[1]);
}

//16bit->数组 低字节在前
void cpu_to_le16p(U8*p, U32 n)
{
    p[1] = (U8)(n>>8);
    p[0] = (U8)(n);
}

//16bit->数组 高字节在前
void cpu_to_be16p(U8*p, U32 n)
{
    p[0] = (U8)(n>>8);
    p[1] = (U8)(n);
}

/*将字符串s转换成相应的整数*/
//int atoi(char s[])
//{
//    int i;
//    int n = 0;
//    for (i = 0; s[i] >= '0' && s[i] <= '9'; ++i)
//    {
//        n = 10 * n + (s[i] - '0');
//    }
//    return n;
//}

int atoi_b(u8 *s, u32 sl)
{
    int i;
    int n = 0;
    for (i = 0; i < sl; i++)
    {
        n = 10 * n + (s[i] - '0');
    }
    return n;
}



/*将大写字母转换成小写字母*/
int tolower(int c)
{
    if (c >= 'A' && c <= 'Z')
    {
        return c + 'a' - 'A';
    }
    else
    {
        return c;
    }
}

//将十六进制的字符串转换成整数
int htoi(char s[])
{
    int i;
    int n = 0;
    if (s[0] == '0' && (s[1]=='x' || s[1]=='X'))
    {
        i = 2;
    }
    else
    {
        i = 0;
    }
    for (; (s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'z') || (s[i] >='A' && s[i] <= 'Z'); ++i)
    {
        if (tolower(s[i]) > '9')
        {
            n = 16 * n + (10 + tolower(s[i]) - 'a');
        }
        else
        {
            n = 16 * n + (tolower(s[i]) - '0');
        }
    }
    return n;
}

// itoa (表示 integer to alphanumeric)是把整型数转换成字符串的一个函数
char* itoa(int64_t num,char* str,int radix)
{
    char index[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";//索引表
    unsigned unum;//存放要转换的整数的绝对值,转换的整数可能是负数
    int i=0,j,k;//i用来指示设置字符串相应位，转换之后i其实就是字符串的长度；转换后顺序是逆序的，有正负的情况，k用来指示调整顺序的开始位置;j用来指示调整顺序时的交换。

    //获取要转换的整数的绝对值
    if(radix==10&&num<0)//要转换成十进制数并且是负数
    {
        unum=(unsigned)-num;//将num的绝对值赋给unum
        str[i++]='-';//在字符串最前面设置为'-'号，并且索引加1
    }
    else unum=(unsigned)num;//若是num为正，直接赋值给unum

    //转换部分，注意转换后是逆序的
    do
    {
        str[i++]=index[unum%(unsigned)radix];//取unum的最后一位，并设置为str对应位，指示索引加1
        unum/=radix;//unum去掉最后一位

    } while(unum);//直至unum为0退出循环

    str[i]='\0';//在字符串最后添加'\0'字符，c语言字符串以'\0'结束。

    //将顺序调整过来
    if(str[0]=='-') k=1;//如果是负数，符号不用调整，从符号后面开始调整
    else k=0;//不是负数，全部都要调整

    char temp;//临时变量，交换两个值时用到
    for(j=k; j<=(i-1)/2; j++) //头尾一一对称交换，i其实就是字符串的长度，索引最大值比长度少1
    {
        temp=str[j];//头部赋值给临时变量
        str[j]=str[i-1+k-j];//尾部赋值给头部
        str[i-1+k-j]=temp;//将临时变量的值(其实就是之前的头部值)赋给尾部
    }

    return str;//返回转换后的字符串
}


static const char *ALPHA_BASE = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

//base64编码函数
int base64_encode(const char *buf, const long size, char *base64Char)
{
    int a = 0;
    int i = 0;
    int base64Len=0;

    while (i < size) {
        char b0 = buf[i++];
        char b1 = (i < size) ? buf[i++] : 0;
        char b2 = (i < size) ? buf[i++] : 0;

        int int63 = 0x3F; //  00111111
        int int255 = 0xFF; // 11111111
        base64Char[a++] = ALPHA_BASE[(b0 >> 2) & int63];
        base64Char[a++] = ALPHA_BASE[((b0 << 4) | ((b1 & int255) >> 4)) & int63];
        base64Char[a++] = ALPHA_BASE[((b1 << 2) | ((b2 & int255) >> 6)) & int63];
        base64Char[a++] = ALPHA_BASE[b2 & int63];
    }

    base64Len = a;

    switch (size % 3) {
    case 1:
        base64Char[--a] = '=';
    case 2:
        base64Char[--a] = '=';
    }

    return base64Len;
}

//base64解码函数
char *base64_decode(const char *base64Char, const long base64CharSize, char *originChar, long originCharSize)
{
    int toInt[128] = {-1};
    for (int i = 0; i < 64; i++) {
        toInt[ALPHA_BASE[i]] = i;
    }
    int int255 = 0xFF;
    int index = 0;
    for (int i = 0; i < base64CharSize; i += 4) {
        int c0 = toInt[base64Char[i]];
        int c1 = toInt[base64Char[i + 1]];
        originChar[index++] = (((c0 << 2) | (c1 >> 4)) & int255);
        if (index >= originCharSize) {
            return originChar;
        }
        int c2 = toInt[base64Char[i + 2]];
        originChar[index++] = (((c1 << 4) | (c2 >> 2)) & int255);
        if (index >= originCharSize) {
            return originChar;
        }
        int c3 = toInt[base64Char[i + 3]];
        originChar[index++] = (((c2 << 6) | c3) & int255);
    }
    return originChar;
}

// 返回填充后数据长度
int AesFill(u8 *d, int len, u8 *buf)
{
    u8 lrc;
    int i, l, t;

    l = 0;
    buf[l++] = len>>8;
    buf[l++] = len;
    memcpy(buf+2, d, len);
    l += len;
    lrc = 0;
    for(i=0; i<l; i++)
        lrc ^= buf[i];
    lrc ^= 0xff;
    buf[l++] = lrc;
    t = (l+15)/16*16;	// 返回数据长度
    buf[l++] = 0x80;
    if(l >= t)
    {
        return t;
    }
    while(1)
    {
        buf[l++] = 0;
        if(l==t)
        {
            return t;
        }
    }

}

// 返回有效数据长度
int CheckAesFill(u8 *d, int len, u8 *buf)
{
    u8 lrc;
    int i, l;

    l = (d[0]<<8)+d[1];
    if(l > len-3)		// 长度错误
        return 0;
    lrc = 0;
    for(i=0; i<l+2+1; i++)
        lrc ^= d[i];
    if(lrc != 0xff)		// 校验错误
        return 0;

    // 0x80+0x00...暂时不校验
    memcpy(buf, d+2, l);
    return l;
}

//初始化缓存,所有内容清零
void ClrLongBuf(void* buf, u32 n)
{
    memset(buf,0x00,n);
}

// 定义一个函数，入参是月份缩写字符串，出参是2位数字字符串，若入参值不符合月份，则输出为"01"
char* month_to_num(char* month)
{
    char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char* nums[] = {"01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12"};
    for (int i = 0; i < 12; i++)
    {
        if (strcmp(month, months[i]) == 0)
        {
            return nums[i];
        }
    }
    return "01";
}


