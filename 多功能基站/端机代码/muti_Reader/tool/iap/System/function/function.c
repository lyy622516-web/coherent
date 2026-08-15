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

U32 le32p_to_cpu(U8*p)
{
    return (U32)((p[3]<<24)|(p[2]<<16)|(p[1]<<8)|p[0]);
}

U32 be32p_to_cpu(const U8*p)
{
    return (U32)((p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3]);
}

void cpu_to_le32p(U8*p, U32 n)
{
    p[3] = (U8)(n>>24);
    p[2] = (U8)(n>>16);
    p[1] = (U8)(n>>8);
    p[0] = (U8)(n);
}

void cpu_to_be32p(U8*p, U32 n)
{
    p[0] = (U8)(n>>24);
    p[1] = (U8)(n>>16);
    p[2] = (U8)(n>>8);
    p[3] = (U8)(n);
}

U32 le16p_to_cpu(const U8*p)
{
    return (U32)((p[1]<<8)|p[0]);
}

U32 be16p_to_cpu(U8*p)
{
    return (U32)((p[0]<<8)|p[1]);
}

void cpu_to_le16p(U8*p, U32 n)
{
    p[1] = (U8)(n>>8);
    p[0] = (U8)(n);
}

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
 
	}while(unum);//直至unum为0退出循环
 
	str[i]='\0';//在字符串最后添加'\0'字符，c语言字符串以'\0'结束。
 
	//将顺序调整过来
	if(str[0]=='-') k=1;//如果是负数，符号不用调整，从符号后面开始调整
	else k=0;//不是负数，全部都要调整
 
	char temp;//临时变量，交换两个值时用到
	for(j=k;j<=(i-1)/2;j++)//头尾一一对称交换，i其实就是字符串的长度，索引最大值比长度少1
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
int AesFill(unsigned char *d, int len, unsigned char *buf)
{
	unsigned char lrc;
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
int CheckAesFill(unsigned char *d, int len, unsigned char *buf)
{
	unsigned char lrc;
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
void ClrLongBuf(void* buf , u32 n)
{
	memset(buf,0x00,n);
}

//月份英语转数字
void MonthToData(char* en_mon, char* d_mon)
{
	if(memcmp("Jan",en_mon,3)==0)		//
	{
		strcpy(d_mon,"01");
	}
	else if(memcmp("Feb",en_mon,3)==0)
	{
		strcpy(d_mon,"02");
	}
	else if(memcmp("Mar",en_mon,3)==0)
	{
		strcpy(d_mon,"03");
	}
	else if(memcmp("Apr",en_mon,3)==0)
	{
		strcpy(d_mon,"04");
	}
	else if(memcmp("May",en_mon,3)==0)
	{
		strcpy(d_mon,"05");
	}
	else if(memcmp("Jun",en_mon,3)==0)
	{
		strcpy(d_mon,"06");
	}
	else if(memcmp("Jul",en_mon,3)==0)
	{
		strcpy(d_mon,"07");
	}
	else if(memcmp("Aug",en_mon,3)==0)
	{
		strcpy(d_mon,"08");
	}
	else if(memcmp("Sep",en_mon,3)==0)
	{
		strcpy(d_mon,"09");
	}
	else if(memcmp("Oct",en_mon,3)==0)
	{
		strcpy(d_mon,"10");
	}
	else if(memcmp("Nov",en_mon,3)==0)
	{
		strcpy(d_mon,"11");
	}
	else if(memcmp("Dec",en_mon,3)==0)
	{
		strcpy(d_mon,"12");
	}
	else
	{
		strcpy(d_mon,"01");	//其余默认1月
	}
	
}
