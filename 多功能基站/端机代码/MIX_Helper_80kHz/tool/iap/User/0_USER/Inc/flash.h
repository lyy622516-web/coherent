/**
************************************* Copyright ****************************** 
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : flash.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2020-03-17         
* Description:    
*******************************************************************************/


#ifndef __FLASH_H_
#define __FLASH_H_


/* 包含头文件 *****************************************************************/
#include "function.h"

typedef  void (*iapfun)(void);				//定义一个函数类型的参数.   

typedef struct
{
	u32 JumpFlag;			//跳转标志
	u16 Crc;					//CRC
} KeyDataInfo_Def;		

extern KeyDataInfo_Def *g_bKeyDataInfo;


//FLASH 扇区的起始地址
#define ADDR_FLASH_SECTOR(n)	(u32)(FLASH_BASE+((n)*0x800))		//扇区n起始地址,2k

#define FLASH_IAP_ADDR			ADDR_FLASH_SECTOR(0)
#define FLASH_KEY_ECC_ADDR		ADDR_FLASH_SECTOR(28)			//ECC密钥存储
#define FLASH_KEY_LIST_ADDR		ADDR_FLASH_SECTOR(29)		//对称密钥存储
#define FLASH_JUMPFLAG_ADDR		ADDR_FLASH_SECTOR(30)		//跳转标志位
#define FLASH_CONFIG_ADDR		ADDR_FLASH_SECTOR(31)		//配置信息区

#define FLASH_APP0_ADDR			ADDR_FLASH_SECTOR(0)  		//0x0001 0000第一个应用程序起始地址(存放在FLASH)
#define FLASH_APP1_ADDR			ADDR_FLASH_SECTOR(32)  		//0x0001 0000第一个应用程序起始地址(存放在FLASH)
#define FLASH_APP2_ADDR			ADDR_FLASH_SECTOR(96)  		//0x0001 0000第一个应用程序起始地址(存放在FLASH)




/* 函数声明 ------------------------------------------------------------------*/
void SaveKeyData(KeyDataInfo_Def keydata);
void LoadKeyData(KeyDataInfo_Def *keydata);

void CheckJumpToAPP(void);

void JumpToAPP(void);
void JumpToIAP(void);

u8 FLASH_Write(u32 WriteAddr,u32 *pBuffer,u32 NumToWrite);
void FLASH_Read(u32 ReadAddr,u32 *pBuffer,u32 NumToRead);

u8 EraseFlashSector(u16 sector);
u8 EraseFlashAPP(void);
u8 WriteFlash(u8* adr, u8* len ,u8* ibuf);
void WriteFlashFlag(void);

u32 Flash_EnableReadProtection(void);
u32 Flash_DisableReadProtection(void);
u32 MCU_ReturnBoot(void);

#endif 

/*******************************文件结束***************************************/


