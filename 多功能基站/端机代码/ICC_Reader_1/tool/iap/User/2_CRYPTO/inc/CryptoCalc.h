/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : CryptoCalc.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-05-16
* Description:
*******************************************************************************/


#ifndef __CRYPTOCALC_H_
#define __CRYPTOCALC_H_

#include "function.h"
#include "FM_CryptoLib.h"
#include "FM_CryptoLib_Struct.h"

//256 位素数域椭圆曲线参数（GMT 0003.5）
//p = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFF
//a = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFC
//b = 28E9FA9E9D9F5E344D5A9E4BCF6509A7F39789F515AB8F92DDBCBD414D940E93
//Gx= 32C4AE2C1F1981195F9904466A39C9948FE30BBFF2660BE1715A4589334C74C7
//Gy= BC3736A2F4F6779C59BDCEE36B692153D0A9877CC62A474002DF32E52139F0A0
//n = FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123
//h = 1


typedef struct
{
    u32 size;
    u8 data[255];
} KeyChart_Def;

typedef struct
{
    u32 size;
    u8 data[32];
} HashChart_Def;

typedef struct
{
    u8 d[32];                //私钥d
    u8 Q[64];                //公钥Q
} EccKey_Def;


typedef struct
{
    KeyChart_Def key[8];
} KeyList_Def;


typedef struct
{
    EccKey_Def ecc_key[8];  //ecc公私钥对
} EccKeyList_Def;


extern EccKeyList_Def *g_bEccKeyList;
extern KeyList_Def *g_bKeyList;
extern KeyChart_Def CommKey;

void Crypto_Init(void);

void Crypto_LoadKey(u8 *ibuf, u16 ilen);
void Crypto_LoadHashValue(u8 *ibuf, u16 ilen);

void Crypto_SM3_HASH(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);
u8 Crypto_SM2_Verify_Mem(u8 *ibuf, u16 ilen);
u8 Crypto_SM2_Verify_Data(u8 *ibuf, u16 ilen);

u8 Crypto_SM2_DeCompress(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);

void Crypto_SaveKey(u8 *ibuf, u16 ilen);

u8 Crypto_BCA_EncDec(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);
u8 Crypto_HASH_Calc(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);

u8 Crypto_ECC_EncDec(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);
u8 Crypto_ECC_GenKeyPair(u8 *ibuf, u8 *obuf, u16 *olen);

void Crypto_RSA_Init(u8 *ibuf, u16 ilen);
u8 Crypto_RSA_GenKeyPair(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);
void Crypto_RSA_ImportKey(u8 *ibuf, u16 ilen);
u8 Crypto_RSA_Calc(u8 *ibuf, u8 ilen, u8 *obuf, u16 *olen);

u8 Crypto_MAC_Calc(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);

u8 Crypto_GetRandNum(u8 len, u8 *obuf, u16 *olen);


void Union_LoadRootKey(void);
void Union_SaveRootKey(void);
void Union_ClrRootKey(void);

u8 Union_GenRootKey(u8 p, u8 *ibuf, u16 ilen);
u8 Union_GenDevKey(u8 *ibuf, u16 ilen);
u8 Union_GetRootPubKey(u8 *obuf, u16 *olen);
u8 Union_RSA_Sign(u8 *ibuf, u16 ilen, u8 *obuf, u16 *olen);
u8 Union_GetDevPubKey(u8 *obuf, u16 *olen);
u8 Union_ImportCommKey(u8 *ibuf, u16 ilen);
u8 Union_DataEncrypt(u8 *ibuf, u16 ilen, u8 *obuf);



#endif



/*******************************文件结束***************************************/


