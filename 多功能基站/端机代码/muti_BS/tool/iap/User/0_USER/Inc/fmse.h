/**
************************************* Copyright ****************************** 
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : fmse.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2020-03-28         
* Description:    
*******************************************************************************/


#ifndef __FMSE_H_
#define __FMSE_H_


#include "function.h"


typedef struct
{
	u8 Flag;		//输入输出标识 收款0；付款1
	
	u8 OL1;			//自己联机状态
	u8 OL2;			//对方联机状态
	u8 iRTC[4];		//内部时间
	u8 DC[32];		//交易对应DC冠字号
	
	u8 SN1[16];		//付款方钱包序号	
	u8 AB[6];		//付款方可用余额	
	u8 BL1[6];		//本钱包脱机余额
	u8 AB1[6];		//脱机可用余额
	u8 NA1[6];		//在途余额
	u8 AM[6];		//本次交易金额	
	u8 SN2[16];		//付款方钱包序号
	
	u8 CTC[2];		//付款方交易计数器
	u8 RTC[4];		//付款方交易时间
	
	u8 RND1[4];		//付款方随机数
	u8 RND2[4];		//收款方随机数
	
	u8 PaySign[64];		//付款签名
	u8 Receipt[64];		//收款回执
	u8 RecFlag;			//回执确认
	u8 RTCupdate[6];	//上次后台更新余额的结算时间
//	u8 Upload;			//是否已上传
//	u8 UpConfirm;		//上传确认	
} TransRecord_Def;		//交易记录机构体

typedef struct
{
	u8 SN[16];		//付款方钱包序号
	u8 AB1[6];		//脱机可用余额
	u8 BL1[6];		//本钱包脱机余额
	u8 NA1[6];		//在途余额
	u8 AM[6];		//本次交易金额	
	u8 RND[4];		//付款方随机数
	u8 RTC[4];		//付款方交易时间
	u8 RTCH1[6];	//上次后台更新余额时结算时间
	u8 Sign1[64];	//设备签名
	u8 PubKey[64];	//身份公钥
} PayRequest_Def;		//支付请求响应结构体

typedef struct
{
	u8 PaWltID[8];		//母钱包ID
	u8 HwWltID[8];		//硬钱包ID
	u8 BL[6];			//硬钱包余额
	u8 WltLmt[6];		//硬钱包额度
	u8 ContID[8];		//关联码	
	u8 WltStatus;		//钱包状态
	u8 RemainTimes;		//剩余可用次数
	u8 WltName[10];		//钱包名
} WalletValue_Def;		//支付请求响应结构体

typedef struct
{
	u8 Type;			//交易类型
	u8 Amount[6];		//交易总金额
	u8 Time[7];			//交易时间
} TransBill_Def;		//单条交易流水

typedef struct
{
	TransBill_Def Record[100];	//交易流水
	u8 RecordCount;
} Transaction_Def;		//交易流水记录

extern TransRecord_Def g_sTransRecord[5];
extern PayRequest_Def g_sPayReqInfo;
extern WalletValue_Def g_sWalletValue;
extern Transaction_Def g_sTransaction;

extern u8 g_bCurID;			//当前ID号
extern u8 g_bMaxID;	//最大ID号
extern u8 g_bIsActivation;		//是否激活

extern u8 SE_ID[7];


void SPI_FMSE_Init(void);

void SE_GetID(u8 *id);
u8 SE_Apdu(u8 *idata, u16 ilen, u8 *rdata, u16 *rlen);
u8 SE_GetTransRecord(u8 id);
u8 SE_GetAllTransRecord(void);
u8 SE_CheckActivation(void);

void FMSE_PowerOn(void);
void FMSE_PowerOff(void);

u8 SE_GetUID(u8 *id);

u8 SE_GetWalletValue(void);
u8 SE_GetTransaction(void);

u8 SE_PayMoneyInput(uint64_t money);
u8 SE_PayReqInit(void);

u8 SE_CollectionInput(uint64_t money);

u32 SE_Value_HexToInt(u8 *hex_v,u8 size);
void SE_Value_HexToStr(u8 *hex_v, char *str_v, u8 size);


#endif
/***********************************************************
						end file
***********************************************************/


