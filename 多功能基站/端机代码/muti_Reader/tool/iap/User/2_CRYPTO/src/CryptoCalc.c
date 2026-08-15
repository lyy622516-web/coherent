/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : CryptoCalc.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-05-16
* Description:
*******************************************************************************/

#include "function.h"
#include "flash.h"
#include "comm.h"

#include "FM_CryptoLib_Struct.h"
#include "FM_CryptoLib.h"
#include "md5.h"
#include "CryptoCalc.h"

#define ECC_PRO_LEVEL0_F	0x5A			  //Level 0：0x5A，“F”（founction）
#define ECC_PRO_LEVEL1_M	0x2D 			  //Level 1：0x2D，“M”（middle ，SCA）
#define ECC_PRO_LEVEL2_S	0x96			  //Level 2：0x96，“S”（secure ，SCA+FI1），脆弱数据
#define ECC_PRO_LEVEL3_H	0xE1		 	  //Level 3：0xE1，“H”（high secure ，SCA+FI2），安全数据

#define GETU32(pt) (((u32)(pt)[0] << 24) ^ ((u32)(pt)[1] << 16) ^ ((u32)(pt)[2] <<  8) ^ ((u32)(pt)[3]))

u8  pae_prot_level[4] = {
    ECC_PRO_LEVEL0_F,//	0x5A			  //Level 0：0x5A，“F”（founction）
    ECC_PRO_LEVEL1_M,//	0x2D 			  //Level 1：0x2D，“M”（middle ，SCA）
    ECC_PRO_LEVEL2_S,//	0x96			  //Level 2：0x96，“S”（secure ，SCA+FI1），脆弱数据
    ECC_PRO_LEVEL3_H,//	0xE1		 	  //Level 3：0xE1，“H”（high secure ，SCA+FI2），安全数据
};


/*
5.3.1 256 位素数域椭圆曲线参数（GMT 0003.5）
p = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFF
a = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFC
b = 28E9FA9E9D9F5E344D5A9E4BCF6509A7F39789F515AB8F92DDBCBD414D940E93
Gx= 32C4AE2C1F1981195F9904466A39C9948FE30BBFF2660BE1715A4589334C74C7
Gy= BC3736A2F4F6779C59BDCEE36B692153D0A9877CC62A474002DF32E52139F0A0
n = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123
h = 1
5.3.2 256 位素数域椭圆曲线参数（X9.62）
p = FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF
a = FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFC
b = 5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B
Gx= 6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296
Gy= 4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5
n = FFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
h = 1
*/
const u8 x962_GFp_p[] =
{
    0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF
};
const u8 x962_GFp_a[] =
{
    0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFC
};
const u8 x962_GFp_b[] =
{
    0x5A,0xC6,0x35,0xD8,0xAA,0x3A,0x93,0xE7,0xB3,0xEB,0xBD,0x55,0x76,0x98,0x86,0xBC,
    0x65,0x1D,0x06,0xB0,0xCC,0x53,0xB0,0xF6,0x3B,0xCE,0x3C,0x3E,0x27,0xD2,0x60,0x4B
};
const u8 x962_GFp_G[] =
{
    0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,0xBC,0xE6,0xE5,0x63,0xA4,0x40,0xF2,
    0x77,0x03,0x7D,0x81,0x2D,0xEB,0x33,0xA0,0xF4,0xA1,0x39,0x45,0xD8,0x98,0xC2,0x96,

    0x4f,0xe3,0x42,0xe2,0xfe,0x1a,0x7f,0x9b,0x8e,0xe7,0xeb,0x4a,0x7c,0x0f,0x9e,0x16,
    0x2b,0xce,0x33,0x57,0x6b,0x31,0x5e,0xce,0xcb,0xb6,0x40,0x68,0x37,0xbf,0x51,0xf5
};

const u8 x962_GFp_n[] =
{
    0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
    0xBC,0xE6,0xFA,0xAD,0xA7,0x17,0x9E,0x84,0xF3,0xB9,0xCA,0xC2,0xFC,0x63,0x25,0x51
};

const u8 x962_GFp_h =1;

ECC_KEY ecc_handle;
ECC_PARAM ecc_param;



#define RSA_MAX_MODULUS_LEN  256
#define RSA_MAX_EXPONENT_LEN 4

typedef struct _rsa_key_st {
    u32	BitLen;
    u8	E[RSA_MAX_EXPONENT_LEN];
    u8	N[RSA_MAX_MODULUS_LEN];
    u8	D[RSA_MAX_MODULUS_LEN];
    u8	P[RSA_MAX_MODULUS_LEN/2];
    u8	Q[RSA_MAX_MODULUS_LEN/2];
    u8	Dp[RSA_MAX_MODULUS_LEN/2];
    u8	Dq[RSA_MAX_MODULUS_LEN/2];
    u8	Iq[RSA_MAX_MODULUS_LEN/2];
} rsa_key_st;

rsa_key_st rsa_key= {0};
RSA_KEY  rsa_handle;

#ifdef UNION

rsa_key_st rsa_rootkey= {0};		//根密钥空间
rsa_key_st rsa_devkey= {0};		//设备密钥空间

RSA_KEY  rsa_roothandle;	//根密钥句柄
RSA_KEY  rsa_devhandle;		//设备密钥句柄

#endif

KeyChart_Def CommKey= {0};		//会话密钥

KeyList_Def *g_bKeyList = (KeyList_Def*)FLASH_KEY_LIST_ADDR;
EccKeyList_Def *g_bEccKeyList = (EccKeyList_Def*)FLASH_KEY_ECC_ADDR;

KeyChart_Def KeyRam[8];		//8组缓存密钥
HashChart_Def HashRam[8];	//8组缓存密钥


u8 xret=0;
u8 xbuf[255]= {0};


extern void DMAWRAllXdataByte(u8 btValue, LPBYTE ptrXram, u32 nLenByByte);


/*********************************************************************************************************
** 函数名称:	Copy_dat_n
** 函数功能:	数据拷贝
** 输入参数:	u8 *dst,u8 *src,u16 len
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Copy_dat_n(u8 *dst,u8 *src,u16 len)			//复制
{
    u8	i;

    if (dst < src)
    {
        for(i=0; i<len; i++)
            dst[i] = src[i];
    }
    else
    {
        while(len)
        {
            len--;
            dst[len] = src[len];
        }
    }

    return;
}


/*********************************************************************************************************
** 函数名称:	SaveEccKey
** 函数功能:	保存ECC密钥对
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void SaveKeyList(KeyList_Def keydata)
{
    FLASH_Write((u32)g_bKeyList, (u32*)&keydata, sizeof(KeyList_Def)/4);
}


/*********************************************************************************************************
** 函数名称:	LoadEccKey
** 函数功能:	载入ECC密钥对
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void LoadKeyList(KeyList_Def *keydata)
{
    memcpy((u8*)keydata, (u8*)g_bKeyList, sizeof(KeyList_Def));
}

/*********************************************************************************************************
** 函数名称:	SaveEccKey
** 函数功能:	保存ECC密钥对
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void SaveEccKey(EccKeyList_Def keydata)
{
    FLASH_Write((u32)g_bEccKeyList, (u32*)&keydata, sizeof(EccKeyList_Def)/4);
}


/*********************************************************************************************************
** 函数名称:	LoadEccKey
** 函数功能:	载入ECC密钥对
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void LoadEccKey(EccKeyList_Def *keydata)
{
    memcpy((u8*)keydata, (u8*)g_bEccKeyList, sizeof(EccKeyList_Def));
}



/*********************************************************************************************************
** 函数名称:	HASH_Pro_all
** 函数功能:	HASH处理
** 输入参数:  	LPBYTE inBuff,u32 msgLen,u8 HashType
** 输出参数:  	LPBYTE m_iv
** 返回值:    	nCalCount
*********************************************************************************************************/
static u8 HASH_Pro_all(LPBYTE m_iv,	LPBYTE inBuff,u32 msgLen,u8 HashType)
{
    u8 btRet;
    u8 nCalCount;

    btRet = HASH_Init(HashType);
    if (btRet != RESULT_OK)
        return 0;
    HASH_Update(inBuff, msgLen);
    nCalCount = HASH_Final(m_iv);

    return nCalCount;
}

/*********************************************************************************************************
** 函数名称:	ECDSA_DigitSign
** 函数功能:	ECDSA数字签名
** 输入参数:  	ECC_KEY *key, LPBYTE ptrMBuf, u32 mLen,
** 输出参数:  	LPBYTE Sig
** 返回值:    	result
** 备注：HashBuf指向的缓冲区空间需要开辟的空间为ECC计算长度对应的大小，采用SHA1签名的数据最小长度是160比特，即20个字节，
** 因此ECDSA的最小计算长度是160比特，如果大于160比特，需要将缓冲区的数据前面补零，补满到ECC计算长度。
** 如ECC计算位长=256，需要在HashBuf指向的缓冲区签名补12个字节的0x00。
*********************************************************************************************************/
u8 ECDSA_DigitSign(ECC_KEY *key, LPBYTE ptrMBuf, u32 mLen, LPBYTE Sig)
{
    u8 Hash_Buf[ECCMAXLEN];

    u8 buf1[4];
    u32 LenByWord, BitLen;

    //LenByWord = key->ECC_BitLen/32;	//ECC????
    SM2_GetParam(0x10,buf1);		//读出SM2曲线参数,ECC模长
    BitLen = GETU32(buf1);
    LenByWord = BitLen/32;				//ECC????->??

    //SHA-1(m)
    DMAWRAllXdataByte(0x00, Hash_Buf, LenByWord*4);					//Hash清0
    HASH_Pro_all(Hash_Buf+(LenByWord-5)*4,ptrMBuf,mLen,ALG_SHA_1);	//HASH?,???????->Hash_Buf

    //2. ??ECDSA??
    return ECDSA_SignHash(key, Hash_Buf, Sig);
}

/*********************************************************************************************************
** 函数名称:	ECDSA_DigitSignVerify
** 函数功能:	ECDSA数字验签
** 输入参数:  	ECC_KEY *key, LPBYTE ptrMBuf, u32 mLen,LPBYTE Sig
** 输出参数:  	无
** 返回值:    	result
*********************************************************************************************************/
u8 ECDSA_DigitSignVerify(ECC_KEY *key, LPBYTE ptrMBuf, u32 mLen,LPBYTE Sig)
{
    u8 Hash_Buf[ECCMAXLEN];
    u8 btRet;
    u32 nLen;
    u8 buf1[4];
    u32 BitLen;

    //nLen = key->ECC_BitLen/8;
    SM2_GetParam(0x10,buf1);
    BitLen = GETU32(buf1);
    nLen = BitLen/8;					//ECC????->???

    if (nLen<20)
    {   //ECC??????SHA-1??,ECC?????????160bit(20??)
        return RESULT_ERROR;
    }
    //2.??e=SHA-1(m)->Hash_Buf
    DMAWRAllXdataByte(0x00, Hash_Buf, nLen);				//0->Hash_Buf
    HASH_Pro_all(Hash_Buf+nLen-20,ptrMBuf,mLen,ALG_SHA_1);	//HASH?,????????->ECC_X3_BUF

    btRet = ECDSA_VerifyHash(key, Hash_Buf, Sig);
    return btRet;
}

/*********************************************************************************************************
** 函数名称:	SM2_Encrypt
** 函数功能:	SM2加密
** 输入参数:  	ECC_KEY *key, LPBYTE In, u32 InLen
** 输出参数:  	LPBYTE Out, u32 *pOutLen
** 返回值:    	result
*********************************************************************************************************/
static u8 SM2_Encrypt(ECC_KEY *key, LPBYTE In, u32 InLen, LPBYTE Out, u32 *pOutLen)
{
    SM2_CIPHER sm2Cipher;	//sm2Cipher：输出密文指针
    u8 btRet;

    //SM2秘钥指针：0-C1||C3||C2
    sm2Cipher.PCC		  = Out;	//C1->PCC
    sm2Cipher.XCoordinate = Out+1;	//C1->X
    sm2Cipher.YCoordinate = Out+33;	//C1->Y
    sm2Cipher.SM2_Hash    = Out+65;	//C3
    sm2Cipher.CipherText  = Out+97;	//C2

    btRet = SM2_Enc(key, In, InLen, &sm2Cipher);	//sm2Cipher：输出密文指针

    *pOutLen	= sm2Cipher.CipherTotalLen;

    return btRet;
}

/*********************************************************************************************************
** 函数名称:	SM2_Decrypt
** 函数功能:	SM2解密
** 输入参数:  	ECC_KEY *key, LPBYTE In, u32 InLen
** 输出参数:  	LPBYTE Out, u32 *pOutLen
** 返回值:    	result
*********************************************************************************************************/
static u8 SM2_Decrypt(ECC_KEY *key, LPBYTE In, u32 InLen, LPBYTE Out, u32 *pOutLen)
{
    SM2_CIPHER sm2Cipher;
    u8 btRet;

    //SM2秘钥指针：0-C1||C3||C2
    sm2Cipher.PCC          	 = (LPBYTE)In;		//C1->PCC
    sm2Cipher.XCoordinate 	 = (LPBYTE)In+1;	//C1->X
    sm2Cipher.YCoordinate 	 = (LPBYTE)In+33;	//C1->Y
    sm2Cipher.SM2_Hash    	 = (LPBYTE)In+65;	//C3
    sm2Cipher.CipherText  	 = (LPBYTE)In+97;	//C2
    sm2Cipher.CipherTotalLen = InLen;

    btRet = SM2_Dec(key, &sm2Cipher, Out, pOutLen);

    return btRet;
}


/*********************************************************************************************************
** 函数名称:	Crypto_Init
** 函数功能:	加密模块初始化
** 输入参数:  	无
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_Init(void)
{
    PAE_ClkOn();
    Random_ClkOn ();
    BCA_ClockOn ();
    RNG_StartUpTest ();
}

/*********************************************************************************************************
** 函数名称:	Crypto_LoadKey
** 函数功能:	载入需缓存密钥
** 输入参数:  	u8 *ibuf, u8 ilen
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_LoadKey(u8 *ibuf, u16 ilen)
{
    u8 keysn = ibuf[0];		//密钥编号
    u8 keylen = ibuf[1];	//密钥长度
    u8 mode = ibuf[2];		//载入模式
    u8 *key = &ibuf[3];

    u8 keysn_flash=key[0];		//flash中的密钥编号

    if(mode == 0)	//从指令调用加载
    {
        KeyRam[keysn].size = keylen;
        ClrLongBuf(KeyRam[keysn].data,sizeof(KeyRam[keysn].data));
        memcpy(KeyRam[keysn].data,key,keylen);
    }
    else		//从flash中加载，ikey[0]为flash逻辑地址
    {
        KeyRam[keysn].size = g_bKeyList->key[keysn_flash].size;
        ClrLongBuf(KeyRam[keysn].data,sizeof(KeyRam[keysn].data));
        memcpy(KeyRam[keysn].data,g_bKeyList->key[keysn_flash].data,g_bKeyList->key[keysn_flash].size);
    }
}


/*********************************************************************************************************
** 函数名称:	Crypto_SaveKey
** 函数功能:	密钥存入flash
** 输入参数:  	u8 sn, u8 ilen, u8 *ikey
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_SaveKey(u8 *ibuf, u16 ilen)
{
    u8 sn = ibuf[0];
    u8 keylen = ibuf[1];
    u8 *key = &ibuf[2];

    KeyList_Def KeyList;
    LoadKeyList(&KeyList);

    KeyList.key[sn].size = keylen;
    ClrLongBuf(KeyList.key[sn].data,sizeof(KeyList.key[sn].data));
    memcpy(KeyList.key[sn].data,key, KeyList.key[sn].size);

    SaveKeyList(KeyList);
}


/*********************************************************************************************************
** 函数名称:	Crypto_LoadHashValue
** 函数功能:	载入需缓存HASH值，32字节
** 输入参数:  	u8 *ibuf, u8 ilen
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_LoadHashValue(u8 *ibuf, u16 ilen)
{
    u8 hash_sn = ibuf[0];
    u8 hash_len = ibuf[1];
    u8 *hash = &ibuf[2];

    HashRam[hash_sn].size = hash_len;
    memcpy(HashRam[hash_sn].data,hash,HashRam[hash_sn].size);
}


/*********************************************************************************************************
** 函数名称:	Crypto_SM3_HASH
** 函数功能:	SM3 hash计算
** 输入参数:  	u8 *in, u8 ilen
** 输出参数:  	u8 *out, u8 *olen
** 返回值:    	无
*********************************************************************************************************/
void Crypto_SM3_HASH(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    obuf[0] = HASH_Pro_all(&obuf[1],ibuf,ilen,ALG_SM3);

    *olen = 1+obuf[0];
}



/*********************************************************************************************************
** 函数名称:	Crypto_SM2_Verify
** 函数功能:	SM2 验签（预存数据）
** 输入参数:  	u8 *ibuf, u8 ilen,
** 输出参数:  	无
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_SM2_Verify_Mem(u8 *ibuf, u16 ilen)
{
    u8 key_sn = ibuf[0];	//密钥编号
    u8 hash_sn = ibuf[1];	//hash值编号
    u8 sig[64]= {0};

    u8 result=0;

    AFFPOINT Qkey= {0};	//公钥

    memcpy(sig,&ibuf[3],ibuf[2]);

    ecc_handle.param  = &ecc_param;
    result = ECC_Init(&ecc_handle,NULL);

    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    //以下配置必须在ECCInit之后，重新设置
    //SM2是参数已知的，如果采用SM2的参数，不用外部开辟param变量，而是指向内部的flash区的常量。
    //需要注意的是，不要去读或者写param变量的内容
    ecc_handle.ProtectLevel =  pae_prot_level[2];

    ecc_handle.Q = &Qkey;
    memmove((u8*)&Qkey, KeyRam[key_sn].data, KeyRam[key_sn].size);	//通常为64字节

    result = SM2_VerifyHash(&ecc_handle, HashRam[hash_sn].data, sig);
    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称:	Crypto_SM2_Verify_Data
** 函数功能:	SM2 验签(直接数据)
** 输入参数:  	u8 *ibuf, u8 ilen,
** 输出参数:  	无
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_SM2_Verify_Data(u8 *ibuf, u16 ilen)
{
    u8 hash[32]= {0};
    u8 sig[64]= {0};
    AFFPOINT Qkey= {0};	//公钥

    u8 result=0;

    memcpy(hash,&ibuf[67],ibuf[1]);
    memcpy(sig,&ibuf[99],ibuf[2]);

    ecc_handle.param  = &ecc_param;
    result = ECC_Init(&ecc_handle,NULL);

    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    //以下配置必须在ECCInit之后，重新设置
    //SM2是参数已知的，如果采用SM2的参数，不用外部开辟param变量，而是指向内部的flash区的常量。
    //需要注意的是，不要去读或者写param变量的内容
//    ecc_handle.param->AIsMinus3	=0x00;
    ecc_handle.ProtectLevel =  pae_prot_level[2];
//    ecc_handle.param->h = 0x01;

    ecc_handle.Q = &Qkey;
    memcpy((u8*)&Qkey,&ibuf[3],ibuf[0]);

    result = SM2_VerifyHash(&ecc_handle, hash, sig);

    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称:	Crypto_SM2_DeCompress
** 函数功能:	SM2公钥解压缩
** 输入参数:  	u8 *ibuf, u16 ilen
** 输出参数:  	u8 *obuf, u16 *olen
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_SM2_DeCompress(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u8 result=0;
    u8 PC = ibuf[2];
    u8 outY[32]= {0};
    u8 inX[32]= {0};
    *olen = 0;
    memcpy(inX,&ibuf[3],32);

    ecc_handle.param  = &ecc_param;
    result = ECC_Init(&ecc_handle,NULL);

    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    //SM2是参数已知的，如果采用SM2的参数，不用外部开辟param变量，而是指向内部的flash区的常量。
    //需要注意的是，不要去读或者写param变量的内容
    ecc_handle.ProtectLevel =  pae_prot_level[2];

    //33字节压缩公钥，首字节为PCC（符号），后32字节为公钥X轴坐标
    result = ECC_PointDeCompress(&ecc_handle,PC,inX,outY);
    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }

    //解压缩公钥为32字节X+32字节Y
    obuf[0]=64;
    memcpy(&obuf[1],&inX[1],32);
    memcpy(&obuf[33],outY,32);
    *olen = 65;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称:	Crypto_BCA_EncDec
** 函数功能:	BCA计算
** 输入参数:  	u8 *ibuf, u16 ilen,
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_BCA_EncDec(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u8 result = 0;
    u8 Alg = 0;
    u8 EncDec =0;

    u8 alg_mode = ibuf[0];
    u8 key_mode = ibuf[1];
    u8 KeyLen = ibuf[2];
    u8 encdec_mode = ibuf[3];
    u8 data_len = 0;

    u8 key[100]= {0};

    u8 Iv[16]= {0};

    memcpy(key,&ibuf[20],KeyLen);

    if(encdec_mode == BCA_MODE_CBC)
    {
        memcpy(Iv,&ibuf[4],16);
    }

    switch(alg_mode&0x0F)
    {
    case 0x00:
        Alg = ALG_DES;
        break;
    case 0x01:
        Alg = ALG_TDES_3KEY;
        break;
    case 0x02:
        Alg = ALG_AES;
        break;
    case 0x03:
        Alg = ALG_SM4;
        break;

    default:
        return ERR_FM_CMD_ERR;
    }

    if(alg_mode&0xF0)
        EncDec=0;	//解密
    else
        EncDec=1;	//加密

    //配置BCA算法及相关密钥数据并写入密钥寄存器
    if(key_mode==0xA0)	//直接数据密钥
    {
        result = BCA_SetKey(Alg, key, KeyLen, encdec_mode, EncDec);
    }
    else		//预存数据
    {
        u8 key_sn = key_mode;
        result = BCA_SetKey(Alg, KeyRam[key_sn].data, KeyRam[key_sn].size, encdec_mode, EncDec);
    }

    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }

    data_len = ibuf[20+KeyLen];
    result =  BCA_EncDec (Alg,Iv, &ibuf[20+KeyLen+1], obuf, data_len);
    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }

    *olen = data_len;

    return FM_OK;
}



/*********************************************************************************************************
** 函数名称:	Crypto_HASH_Calc
** 函数功能:	HASH计算
** 输入参数:  	u8 *ibuf, u16 ilen,
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_HASH_Calc(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u8 HashType = 0;
    u8 alg_mode = ibuf[0];
    u8 data_len = ibuf[1];

    switch(alg_mode&0x0F)
    {
    case 0x00:
        HashType = ALG_SHA_1;
        break;
    case 0x01:
        HashType = ALG_SHA_256;
        break;
    case 0x02:
        HashType = ALG_MD5;
        break;

    default:
        return ERR_FM_CMD_ERR;
    }

    if(HashType == ALG_MD5)
    {
        MD5(&ibuf[2], data_len, &obuf[1]);	//用软算法
        obuf[0] = 16;
    }
    else
    {
        obuf[0] = HASH_Pro_all(&obuf[1],&ibuf[2], data_len, HashType);	//obuf首字节做长度
    }

    if(obuf[0] == 0)
        return ERR_FM_CRYPTO;

    *olen = obuf[0]+1;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称:	Crypto_ECC_EncDec
** 函数功能:	ECC计算
** 输入参数:  	u8 *ibuf, u16 ilen,
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_ECC_EncDec(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u8 result = 0;
    u8 alg_mode = ibuf[0];
    u8 sn = ibuf[1];	//调用密钥数据
    u8 inlen = ibuf[2];
    u32 datalen = 0;

    u8 key_d[32]= {0};
    u8 key_Q[64]= {0};

    memcpy(key_d,g_bEccKeyList->ecc_key[sn].d,32);
    memcpy(key_Q,g_bEccKeyList->ecc_key[sn].Q,64);

    if((alg_mode&0x0F) == 1)	//x962.p256
    {
        ecc_handle.param  = &ecc_param;
        ecc_param.BitLen	=	256;
        ecc_param.p = (u8 *)x962_GFp_p;
        ecc_param.a = (u8 *)x962_GFp_a;
        ecc_param.b = (u8 *)x962_GFp_b;
        ecc_param.n = (u8 *)x962_GFp_n;
        ecc_param.G = (AFFPOINT *)x962_GFp_G;

        result = ECC_Init(&ecc_handle,&ecc_param);

        if(result != RESULT_OK)
        {
            return ERR_FM_CRYPTO;
        }

        //以下配置必须在ECCInit之后，重新设置
        ecc_handle.param->AIsMinus3	=0x00;
        ecc_handle.ProtectLevel =  pae_prot_level[2];
        ecc_handle.param->h = x962_GFp_h;
    }
    else
    {
        ecc_handle.param  = &ecc_param;
        result = ECC_Init(&ecc_handle,NULL);

        if(result != RESULT_OK)
        {
            return ERR_FM_CRYPTO;
        }

        //SM2是参数已知的，如果采用SM2的参数，不用外部开辟param变量，而是指向内部的flash区的常量。
        //需要注意的是，不要去读或者写param变量的内容
        ecc_handle.ProtectLevel =  pae_prot_level[2];
    }


    ecc_handle.d = key_d;				//私钥d指针(32字节)
    ecc_handle.Q = (AFFPOINT *)key_Q;	//公钥Q指针(XY=64字节)

    switch(alg_mode)
    {
    case 0x01:	//ECDSA签名
        result = ECDSA_DigitSign(&ecc_handle, &ibuf[4], inlen, obuf); 	//ECDSA

        if (result  == RESULT_OK)
        {
            *olen = 64;
            return FM_OK;
        }
        else
        {
            *olen = 0;
            return ERR_FM_CRYPTO;
        }

    case 0x11:	//ECDSA验签
        result = ECDSA_DigitSignVerify(&ecc_handle, &ibuf[4], inlen, &ibuf[4+inlen]);		//ECDSA验签
        *olen = 0;
        if (result  == RESULT_OK)
        {
            return FM_OK;
        }
        else
        {
            return ERR_FM_CRYPTO;
        }

    case 0x02:	//SM2加密
        result = SM2_Encrypt(&ecc_handle, &ibuf[4], inlen, obuf, &datalen);
        if (result  == RESULT_OK)
        {
            *olen = datalen;
            return FM_OK;
        }
        else
        {
            *olen = 0;
            return ERR_FM_CRYPTO;
        }

    case 0x12:	//SM2解密
        result = SM2_Decrypt(&ecc_handle, &ibuf[4], inlen, obuf, &datalen);
        if (result  == RESULT_OK)
        {
            *olen = datalen;
            return FM_OK;
        }
        else
        {
            *olen = 0;
            return ERR_FM_CRYPTO;
        }

    default:
        return ERR_FM_CMD_ERR;
    }
}

/*********************************************************************************************************
** 函数名称:	Crypto_ECC_GenKeyPair
** 函数功能:	ECC生成密钥对
** 输入参数:  	u8 *ibuf
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_ECC_GenKeyPair(u8 *ibuf, u8 *obuf, u16 *olen)
{
    u8 result = 0;
    u8 sn = ibuf[0];
    u8 param = ibuf[1];

    EccKeyList_Def EccKey;
    LoadEccKey(&EccKey);

    if(param==1)	//x962.p256
    {
        ecc_handle.param  = &ecc_param;
        ecc_param.BitLen	=	256;
        ecc_param.p = (u8 *)x962_GFp_p;
        ecc_param.a = (u8 *)x962_GFp_a;
        ecc_param.b = (u8 *)x962_GFp_b;
        ecc_param.n = (u8 *)x962_GFp_n;
        ecc_param.G = (AFFPOINT *)x962_GFp_G;

        result = ECC_Init(&ecc_handle,&ecc_param);

        if(result != RESULT_OK)
        {
            return ERR_FM_CRYPTO;
        }

        ecc_handle.param->AIsMinus3	=0x00;
        ecc_handle.ProtectLevel =  pae_prot_level[2];
        ecc_handle.param->h = x962_GFp_h;
    }
    else
    {
        ecc_handle.param  = &ecc_param;
        result = ECC_Init(&ecc_handle,NULL);

        if(result != RESULT_OK)
        {
            return ERR_FM_CRYPTO;
        }

        //SM2是参数已知的，如果采用SM2的参数，不用外部开辟param变量，而是指向内部的flash区的常量。
        //需要注意的是，不要去读或者写param变量的内容
        ecc_handle.ProtectLevel =  pae_prot_level[2];
    }

    ecc_handle.d  = (u8*)EccKey.ecc_key[sn].d;				//私钥d指针(32字节)
    ecc_handle.Q = (AFFPOINT *)EccKey.ecc_key[sn].Q;		//公钥Q指针(XY=64字节)

    result = ECC_GenKeyPair (&ecc_handle);

    if (result  == RESULT_OK)
    {
        SaveEccKey(EccKey);
        memcpy(obuf,g_bEccKeyList->ecc_key[sn].Q,64);
        *olen = 64;
        return FM_OK;
    }
    else
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }
}

/*********************************************************************************************************
** 函数名称:	Crypto_RSA_Init
** 函数功能:	RSA初始化
** 输入参数:  	u8 *ibuf
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_RSA_Init(u8 *ibuf, u16 ilen)
{
    rsa_handle.CRT = ibuf[0];

    //Copy_dat_n((u8 *)&rsa_handle.BitLen, buf, 4);
    rsa_handle.BitLen =  be32p_to_cpu(&ibuf[1]);		//大端模式

    rsa_key.BitLen = rsa_handle.BitLen;

    rsa_handle.P  = rsa_key.P;
    rsa_handle.Q  = rsa_key.Q;
    rsa_handle.Dp = rsa_key.Dp;
    rsa_handle.Dq = rsa_key.Dq;
    rsa_handle.Iq = rsa_key.Iq;
    rsa_handle.E  = rsa_key.E;
    rsa_handle.D  = rsa_key.D;
    rsa_handle.N  = rsa_key.N;
    rsa_handle.ProtectLevel = 'F';

    RSA_Init();
}

/*********************************************************************************************************
** 函数名称:	Crypto_RSA_GenKeyPair
** 函数功能:	RSA生成密钥对
** 输入参数:  	u8 *ibuf, u16 ilen
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_RSA_GenKeyPair(u8 *ibuf, u16 ilen,u8 *obuf, u16 *olen)
{
    u8 result = 0;

    rsa_handle.E[0] = ibuf[0];
    rsa_handle.E[1] = ibuf[1];
    rsa_handle.E[2] = ibuf[2];
    rsa_handle.E[3] = ibuf[3];

    result = RSA_GenKeyPair(&rsa_handle);

    if (result  == RESULT_OK)
    {
        *olen = rsa_handle.BitLen >> 3;
        memcpy(obuf, rsa_handle.N, *olen);

        return FM_OK;
    }
    else
    {
        return ERR_FM_CRYPTO;
    }
}


/*********************************************************************************************************
** 函数名称:	Crypto_RSA_GenKeyPair
** 函数功能:	RSA生成密钥对
** 输入参数:  	u8 *ibuf
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Crypto_RSA_ImportKey(u8 *ibuf, u16 ilen)
{
    u8 p2 = ibuf[0];
    u16 datalen = ibuf[1];
    u8 *rsabuf = &ibuf[2];

    switch (p2)
    {
    case 0x01: 	 //RSA_LEN
//        Copy_dat_n((u8 *)&rsa_key.BitLen, rsabuf, datalen);
        rsa_handle.BitLen = be32p_to_cpu(rsabuf);
        rsa_key.BitLen = rsa_handle.BitLen;
        break;

    case 0x02:	 //E
        Copy_dat_n(rsa_key.E, rsabuf, datalen);
        break;

    case 0x03:	 //N
        Copy_dat_n(rsa_key.N, rsabuf, datalen);
        break;

    case 0x04:   //D
        Copy_dat_n(rsa_key.D, rsabuf, datalen);
        break;

    case 0x05:   //P
        Copy_dat_n(rsa_key.P, rsabuf, datalen);
        break;

    case 0x06:   //Q
        Copy_dat_n(rsa_key.Q, rsabuf, datalen);
        break;

    case 0x07:   //Dp
        Copy_dat_n(rsa_key.Dp, rsabuf, datalen);
        break;

    case 0x08:   //Dq
        Copy_dat_n(rsa_key.Dq, rsabuf, datalen);
        break;

    case 0x09:   //Iq
        Copy_dat_n(rsa_key.Iq, rsabuf, datalen);
        break;

    case 0x0A:
        rsa_handle.CRT = rsabuf[0];
        break;
    }
}

/*********************************************************************************************************
** 函数名称:	Crypto_RSA_Calc
** 函数功能:	RSA运算
** 输入参数:  	u8 *ibuf, u16 ilen,
** 输出参数:  	u8 *obuf, u16 *olen
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_RSA_Calc(u8 *ibuf, u8 ilen, u8 *obuf, u16 *olen)
{
    u8 result = 0;
    u8 alg_mode = ibuf[0];
    u8 *rsabuf = &ibuf[2];

    if(alg_mode==0x00)	//RSA验签，公钥计算
    {
        result = RSA_Public(&rsa_handle, rsabuf, obuf);
    }
    else		//RSA签名，私钥计算
    {
        result = RSA_Private(&rsa_handle, rsabuf, obuf);
    }

    if (result  == RESULT_OK)
    {
        *olen = rsa_handle.BitLen >> 3; //位数转换字节数/8
        return FM_OK;
    }
    else
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }
}

/*********************************************************************************************************
** 函数名称:	Crypto_MAC_Calc
** 函数功能:	MAC计算
** 输入参数:  	u8 *ibuf, u16 ilen,
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_MAC_Calc(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u8 result = 0;
    u8 Alg = 0;
    u8 EncDec =0;

    u8 alg_mode = ibuf[0];
    u8 key_mode = ibuf[1];
    u8 KeyLen = ibuf[2];
    u8 encdec_mode = ibuf[3];
    u8 data_len = 0;

    u8 key[100]= {0};
    u8 Iv[16]= {0};

    memcpy(key,&ibuf[20],KeyLen);
    memcpy(Iv,&ibuf[4],16);

    switch(alg_mode&0x0F)
    {
    case 0x00:
        Alg = ALG_DES;
        break;
    case 0x01:
        Alg = ALG_TDES_3KEY;
        break;
    case 0x02:
        Alg = ALG_AES;
        break;
    case 0x03:
        Alg = ALG_SM4;
        break;

    default:
        return ERR_FM_CMD_ERR;
    }

    EncDec=1;	//加密

    //配置BCA算法及相关密钥数据并写入密钥寄存器
    if(key_mode==0xA0)	//直接数据密钥
    {
        result = BCA_SetKey(Alg, key, KeyLen, encdec_mode, EncDec);
    }
    else		//预存数据
    {
        u8 key_sn = key_mode;
        result = BCA_SetKey(Alg, KeyRam[key_sn].data, KeyRam[key_sn].size, encdec_mode, EncDec);
    }

    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }

    data_len = ibuf[20+KeyLen];
    result =  BCA_GeneralMac(Alg,Iv, &ibuf[20+KeyLen+1], data_len);
    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }
    else
    {
        *olen = 16;
        memcpy(obuf,Iv,16);
        return FM_OK;
    }
}


/*********************************************************************************************************
** 函数名称:	Crypto_MAC_Calc
** 函数功能:	MAC计算
** 输入参数:  	len
** 输出参数:  	u8 *obuf, u16 *olen,
** 返回值:    	result
*********************************************************************************************************/
u8 Crypto_GetRandNum(u8 len, u8 *obuf, u16 *olen)
{
    u8 result = 0;

    result = RNG_GetRandNum (obuf, len);

    if(result != RESULT_OK)
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }
    else
    {
        *olen = len;
        return FM_OK;
    }
}

#ifdef UNION

/******************************银联平台相关接口指令*******************************************************/

/*********************************************************************************************************
** 函数名称:	Union_LoadRootKey
** 函数功能:	将flash中密钥载入全局变量中
** 输入参数:  	无
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Union_LoadRootKey(void)
{
    memcpy((u8*)&rsa_rootkey,(u8*)FLASH_KEY_RSA_ADDR, sizeof(rsa_key_st));
}


/*********************************************************************************************************
** 函数名称:	Union_SaveRootKey
** 函数功能:	将全局变量中的根密钥存入flash
** 输入参数:  	无
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Union_SaveRootKey(void)
{
    INTX_DISABLE();
    FLASH_Write((u32)FLASH_KEY_RSA_ADDR,(u32*)&rsa_rootkey,sizeof(rsa_key_st)/4);
    INTX_ENABLE();
}

/*********************************************************************************************************
** 函数名称:	Union_SaveRootKey
** 函数功能:	将全局变量中的根密钥存入flash
** 输入参数:  	无
** 输出参数:  	无
** 返回值:    	无
*********************************************************************************************************/
void Union_ClrRootKey(void)
{
    INTX_DISABLE();
    FLASH_Erase((u32)FLASH_KEY_RSA_ADDR,sizeof(rsa_key_st)/4);	//擦除存储空间
    Union_LoadRootKey();	//重新载入mem
    INTX_ENABLE();
}


/*********************************************************************************************************
** 函数名称:	Union_GenRootKey
** 函数功能:	银联功能，RSA生成根密钥对
** 输入参数:  	u8 *ibuf, u16 ilen
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	result
*********************************************************************************************************/
u8 Union_GenRootKey(u8 p, u8 *ibuf, u16 ilen)
{
    u8 result = 0;

    if(p==1)		//清除根密钥
    {
        Union_ClrRootKey();
        return FM_OK;
    }

//RSA初始化
    RSA_Init();

    rsa_roothandle.CRT = 1;		//CRT模式
    rsa_roothandle.BitLen =  2048;

    rsa_rootkey.BitLen = rsa_roothandle.BitLen;

    rsa_roothandle.P  = rsa_rootkey.P;
    rsa_roothandle.Q  = rsa_rootkey.Q;
    rsa_roothandle.Dp = rsa_rootkey.Dp;
    rsa_roothandle.Dq = rsa_rootkey.Dq;
    rsa_roothandle.Iq = rsa_rootkey.Iq;
    rsa_roothandle.E  = rsa_rootkey.E;
    rsa_roothandle.D  = rsa_rootkey.D;
    rsa_roothandle.N  = rsa_rootkey.N;
    rsa_roothandle.ProtectLevel = 'F';

    rsa_roothandle.E[0] = ibuf[0];
    rsa_roothandle.E[1] = ibuf[1];
    rsa_roothandle.E[2] = ibuf[2];
    rsa_roothandle.E[3] = ibuf[3];

//生成RSA秘钥对
    result = RSA_GenKeyPair(&rsa_roothandle);

    if (result  == RESULT_OK)
    {
        Union_SaveRootKey();		//保存进flash
        return FM_OK;
    }
    else
    {
        return ERR_FM_CRYPTO;
    }
}


/*********************************************************************************************************
** 函数名称:	Union_GenDevKey
** 函数功能:	银联功能，RSA生成密钥对
** 输入参数:  	无
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	result
*********************************************************************************************************/
u8 Union_GenDevKey(u8 *ibuf, u16 ilen)
{
    u8 result = 0;

//RSA初始化
    RSA_Init();

    rsa_devhandle.CRT = 1;		//CRT模式
    rsa_devhandle.BitLen =  2048;

    rsa_devkey.BitLen = rsa_devhandle.BitLen;

    rsa_devhandle.P  = rsa_devkey.P;
    rsa_devhandle.Q  = rsa_devkey.Q;
    rsa_devhandle.Dp = rsa_devkey.Dp;
    rsa_devhandle.Dq = rsa_devkey.Dq;
    rsa_devhandle.Iq = rsa_devkey.Iq;
    rsa_devhandle.E  = rsa_devkey.E;
    rsa_devhandle.D  = rsa_devkey.D;
    rsa_devhandle.N  = rsa_devkey.N;
    rsa_devhandle.ProtectLevel = 'F';

    rsa_devhandle.E[0] = ibuf[0];
    rsa_devhandle.E[1] = ibuf[1];
    rsa_devhandle.E[2] = ibuf[2];
    rsa_devhandle.E[3] = ibuf[3];

//生成RSA秘钥对
    result = RSA_GenKeyPair(&rsa_devhandle);

    if (result  == RESULT_OK)
    {
        return FM_OK;
    }
    else
    {
        return ERR_FM_CRYPTO;
    }
}


/*********************************************************************************************************
** 函数名称:	Union_GetRootPubKey
** 函数功能:	银联功能，获取RSA根公钥
** 输入参数:  	无
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	result
*********************************************************************************************************/
u8 Union_GetRootPubKey(u8 *obuf, u16 *olen)
{
    Union_LoadRootKey();

    if((rsa_devkey.BitLen == 0xFFFFFFFF)||(rsa_devkey.BitLen == 0))
        return ERR_FM_CRYPTO;

    *olen =	rsa_devkey.BitLen>>3;
    memcpy(obuf,rsa_rootkey.N,*olen);

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称:	Union_RSA_Sign
** 函数功能:	银联功能，RSA私钥签名（明文+签名）
** 输入参数:  	u8 *ibuf, u16 ilen
** 输出参数:  	u8 *obuf, u16 *olen
** 返回值:    	result
** 备注：S = SIGN（K，E(D)）：K为签名者的私钥，E(D)为填充后的签名数据，S为签名结果。
	输入数据D采用PKCS_1的填充方式进行填充
	E(D)的编码方式为：E(D)=00||BT||PS||00||D
	BT  = 0x01，表示为签名计算。
	PS  =‘FF……FF’,表示填充数据PS由‘FF’数据块组成。
	PS的长度=LEN（E(D)）-3-LEN(D)。PS至少为8字节的‘FF’。
	D  = 30||Len1||30||Len2||DigestAlg||04||Len3||Hash
	Len1 表示后续所有数据的长度。
	Len2表示DigestAlg数据压缩算法标识的长度，卡片默认支持SHA-1的数据压缩算法长度等于09，算法标识为06||05||2B||0E||03||02||1A||05||00。
	04为数据摘要的DER编码标准Tag。
	Len3表示Hash摘要的长度，SHA-1算法，Len3一定等于0x14。
	Hash为20字节的SHA-1算法的数据摘要
*********************************************************************************************************/
u8 Union_RSA_Sign(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen)
{
    u16 i=0;	//指针技术
    u8 result=0;

    u16 le = rsa_devkey.BitLen >> 3 ;
    u16 ld = 35;
    u16 lp = le-3-ld;

    u8 tbuf[300]= {0};	//2048bitkey

//	数据填充E(D)=00||BT||PS||00||D
    i=2;
    tbuf[i++] = 0x00;
    tbuf[i++] = 0x01;	//BT
    memset(&tbuf[i],0xFF,lp);	//PS
    i+=lp;
    tbuf[i++] = 0x00;

//D部分	30||Len1||30||Len2||DigestAlg||04||Len3||Hash
    memcpy(&tbuf[i],(u8*)"\x30\x21\x30\x09\x06\x05\x2B\x0E\x03\x02\x1A\x05\x00\x04\x14",15);
    i+=15;

    if(HASH_Pro_all(&tbuf[i],ibuf, ilen, ALG_SHA_1)!=20)	//hash计算
        return ERR_FM_CRYPTO;

//RSA私钥签名
    RSA_Init();
    result = RSA_Private(&rsa_roothandle, tbuf, obuf);

    if (result  == RESULT_OK)
    {
        *olen = rsa_handle.BitLen >> 3; //位数转换字节数/8
        return FM_OK;
    }
    else
    {
        *olen = 0;
        return ERR_FM_CRYPTO;
    }
}


/*********************************************************************************************************
** 函数名称:	Union_GetRootPubKey
** 函数功能:	银联功能，获取RSA设备公钥（明文+签名）
** 输入参数:  	无
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	result
** 备注：S = SIGN（K，E(D)）：K为签名者的私钥，E(D)为填充后的签名数据，S为签名结果。输入数据D采用PKCS_1的填充方式进行填充
*********************************************************************************************************/
u8 Union_GetDevPubKey(u8 *obuf, u16 *olen)
{
    u16 lk = rsa_devkey.BitLen>>3;
    u16 l = 0;
    u8 result=0;

    if(rsa_devkey.BitLen==0)
        return ERR_FM_CRYPTO;

    memcpy(obuf,rsa_devkey.N,lk);
    result = Union_RSA_Sign(rsa_devkey.N,lk,&obuf[lk],&l);	//签名数据

    if(result != FM_OK)
    {
        *olen =	0;
        return result;
    }

    *olen =	lk*2;
    return FM_OK;
}

/*********************************************************************************************************
** 函数名称:	Union_GetCommKey
** 函数功能:	银联功能，导入会话密钥（明文+签名）
** 输入参数:  	无
** 输出参数:  	u8 *obuf, u16 *olen,返回公钥
** 返回值:    	无
** 备注：C = ENCRYPT(P,E(D))， P为接收方RSA公钥, D为被加密的明文数据，C为加密后的密文。
	C的长度一定等于P的长度。
	需要对实际的输入数据D采用PKCS_1_ OAEP的填充方式进行填充。按照算法约束，实际进行计算的数据D的长度最大为 (公钥模长-11)个字节。
	E(D)的编码方式为：E(D)=00||BT||PS||00||D
	BT  = 0x02，表示为加密计算。
	PS  = 长度不小于8字节的非零随机数(任意字节都不能为零)。
	PS的长度=LEN（E(D)）-3-LEN(D)。
	D: 实际进行计算的明文数据。
	加密过程中，D是指令中的data域，其余的填充部分由卡片内部自动完成。
*********************************************************************************************************/
u8 Union_ImportCommKey(u8 *ibuf, u16 ilen)
{
    u16 i = 2;
    u8 result=0;
    u8 tbuf[300]= {0};

    RSA_Init();
    result = RSA_Private(&rsa_devhandle, ibuf, tbuf);	//私钥解密（设备密钥）
    if( (result!=RESULT_OK) || (tbuf[0]!=0x00) || (tbuf[1]!=0x02) )
        return ERR_FM_CRYPTO;

    while(tbuf[i++])	//长度不小于8字节的非零随机数(任意字节都不能为零)。
        break;	//解出0x00退出

    if(i<10)
        return ERR_FM_CRYPTO;

    CommKey.size = ilen - i;	//D长度
    memcpy(CommKey.data,&tbuf[i],CommKey.size);

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称:	Union_DataEncrypt
** 函数功能:	银联功能，二维码数据加密（3DES）
** 输入参数:  	u8 *ibuf, u16 ilen
** 输出参数:  	u8 *obuf, u16 *olen
** 返回值:    	result
*********************************************************************************************************/
u8 Union_DataEncrypt(u8 *ibuf, u16 ilen, u8 *obuf)
{
    u8 result = 0;
    u8 Iv[16]= {0};
    u8 tbuf[SEND_BUF_SIZE+100]= {0};

    //配置BCA算法及相关密钥数据并写入密钥寄存器
    result = BCA_SetKey(ALG_TDES_3KEY, CommKey.data, CommKey.size, BCA_MODE_ECB, 1);

    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    result =  BCA_EncDec(ALG_TDES_3KEY,Iv, ibuf, tbuf, ilen);
    if(result != RESULT_OK)
    {
        return ERR_FM_CRYPTO;
    }

    memcpy(obuf,tbuf,ilen);

    return FM_OK;
}



#endif







