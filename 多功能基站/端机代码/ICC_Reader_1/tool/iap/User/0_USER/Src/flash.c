/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : flash.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-03-17
* Description:
*******************************************************************************/


/* 包含头文件 *****************************************************************/

#include "function.h"
#include "comm.h"
#include "flash.h"
#include "delay.h"
#include "uart.h"


iapfun jump2app;
u32 JumpAddress;

u32 iapbuf[128]; 	//512字节缓存

KeyDataInfo_Def *g_bKeyDataInfo = (KeyDataInfo_Def*)FLASH_JUMPFLAG_ADDR;


/*********************************************************************************************************
** 函数名称:	FLASH_ReadWord
** 函数功能:	读取指定地址的半字(16位数据)
** 输入参数:  faddr:读地址
** 输出参数:  无
** 返回值:    对应数据.
*********************************************************************************************************/
u32 FLASH_ReadWord(u32 faddr)
{
    return *(u32*)faddr;
}

/*********************************************************************************************************
** 函数名称:	FLASH_GetFlashSector
** 函数功能:	获取某个地址所在的flash扇区
** 输入参数:	addr:flash地址
** 输出参数:	无
** 返回值:	返回值:0~304,即addr所在的扇区
//MAIN 区容量为 640KB，包含 320 个 Sectors。每 16 个 Sectors 划分为 1 个 Block
//MAIN 区的最后 32KB（也即最后一个 Block）用作 Boot 程序区
*********************************************************************************************************/
u16 FLASH_GetFlashSector(u32 addr)
{
    u16 sec;
    u32 start;

    for(sec=1; sec<=304; sec++)
    {
        start = ADDR_FLASH_SECTOR(sec);
        if(addr < start)
            return (sec-1);
    }

    return sec;		//超过范围
}

/*********************************************************************************************************
** 函数名称:	FLASH_EraseSector
** 函数功能:	读取指定地址的半字(16位数据)
** 输入参数:  nSector:扇区号
** 输出参数:  无
** 返回值:    对应数据.
*********************************************************************************************************/
FLASH_Status FLASH_EraseSector(u32 nSector)
{
    return LL_FLASH_Erase1Sector(ADDR_FLASH_SECTOR(nSector));
}

/*********************************************************************************************************
** 函数名称:	FLASH_Write
** 函数功能:	从指定地址开始写入指定长度的数据
** 输入参数:  WriteAddr:起始地址(此地址必须为4的倍数!!);
**						pBuffer:数据指针;
**						NumToWrite:字(32位)数(就是要写入的32位数据的个数.)
** 输出参数:  无
** 返回值:    无
** 备注：			该函数对OTP区域也有效!可以用来写OTP区!OTP区域地址范围:0X1FFF7800~0X1FFF7A0F
*********************************************************************************************************/
u8 FLASH_Write(u32 WriteAddr,u32 *pBuffer,u32 NumToWrite)
{
    FLASH_Status status = FLASH_COMPLETE;

    u32 addrx=0;
    u32 endaddr=0;
    if(WriteAddr%4 || WriteAddr>FLASH_MAIN_END)
        return ERR_FM_CMD_ERR;	//非法地址

//    LL_Data_Cache_Disable();		//FLASH擦除期间,必须禁止数据缓存

    addrx=WriteAddr;				//写入的起始地址
    endaddr=WriteAddr+NumToWrite*4;	//写入的结束地址

    while(addrx<endaddr)		//扫清一切障碍.(对非FFFFFFFF的地方,先擦除)
    {
        if(FLASH_ReadWord(addrx)!=0XFFFFFFFF)//有非0XFFFFFFFF的地方,要擦除这个扇区
        {
            status=FLASH_EraseSector(FLASH_GetFlashSector(addrx));

            if(status!=FLASH_COMPLETE)
            {
                return ERR_FM_ERASEFLASH;	//发生错误了
            }
        }
        else
        {
            addrx+=4;
        }
    }

    if(status==FLASH_COMPLETE)
    {
        while(WriteAddr<endaddr)//写数据
        {
            if(LL_FLASH_Prog1Word(WriteAddr,*pBuffer,1)!=FLASH_COMPLETE)//写入数据
            {
                return ERR_FM_WRITEFLASH;		//写入异常
            }
            WriteAddr+=4;
            pBuffer++;
        }
    }

//    LL_Data_Cache_Enable();	//FLASH擦除结束,开启数据缓存

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称:	FLASH_Erase
** 函数功能:	从指定地址开始擦除指定长度的数据（按照涉及长度的完整扇区擦除）
** 输入参数:  WriteAddr:起始地址(此地址必须为4的倍数!!);
**						NumToWrite:字(32位)数(就是要写入的32位数据的个数.)
** 输出参数:  无
** 返回值:    无
** 备注：			该函数对OTP区域也有效!可以用来写OTP区!OTP区域地址范围:0X1FFF7800~0X1FFF7A0F
*********************************************************************************************************/
u8 FLASH_Erase(u32 WriteAddr,u32 NumToWrite)
{
    FLASH_Status status = FLASH_COMPLETE;

    u32 addrx=0;
    u32 endaddr=0;
    if(WriteAddr%4 || WriteAddr>FLASH_MAIN_END)
        return ERR_FM_CMD_ERR;	//非法地址

//    LL_Data_Cache_Disable();		//FLASH擦除期间,必须禁止数据缓存

    addrx = WriteAddr;				//写入的起始地址
    endaddr = WriteAddr+NumToWrite*4;	//写入的结束地址

    while(addrx<endaddr)		//扫清一切障碍.(对非FFFFFFFF的地方,先擦除)
    {
        if(FLASH_ReadWord(addrx)!=0XFFFFFFFF)//有非0XFFFFFFFF的地方,要擦除这个扇区
        {
            status=FLASH_EraseSector(FLASH_GetFlashSector(addrx));
            if(status!=FLASH_COMPLETE)
                return ERR_FM_ERASEFLASH;	//发生错误了
        }
        else
            addrx+=4;
    }

//    LL_Data_Cache_Enable();	//FLASH擦除结束,开启数据缓存

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称:	STMFLASH_Read
** 函数功能:	从指定地址开始读出指定长度的数据
** 输入参数: 	ReadAddr:起始地址;pBuffer:数据指针;NumToRead:字(4位)数
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void FLASH_Read(u32 ReadAddr,u32 *pBuffer,u32 NumToRead)
{
    u32 i;
    for(i=0; i<NumToRead; i++)
    {
        pBuffer[i]=FLASH_ReadWord(ReadAddr);//读取4个字节.
        ReadAddr+=4;//偏移4个字节.
    }
}


/*********************************************************************************************************
** 函数名称:	iap_load_app
** 函数功能:	跳转到应用程序段
** 输入参数:  appxaddr:用户代码起始地址.
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void iap_load_app(u32 appxaddr)
{
    if(((*(vu32*)appxaddr)&0x2FFE0000)==0x20000000)	//检查栈顶地址是否合法.
    {
        //跳转至用户代码
        JumpAddress = *(__IO uint32_t*) (appxaddr + 4);
        jump2app = (pFunction) JumpAddress;

        //初始化用户程序的堆栈指针
        __set_MSP(*(__IO uint32_t*) appxaddr);
        jump2app();
    }
}

/*********************************************************************************************************
** 函数名称:	SaveConfigInfo
** 函数功能:	将配置信息存入flash
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void SaveKeyData(KeyDataInfo_Def keydata)
{
    u32 len = (sizeof(KeyDataInfo_Def)%4)?(sizeof(KeyDataInfo_Def)/4+1):(sizeof(KeyDataInfo_Def)/4);
    FLASH_Write((u32)g_bKeyDataInfo, (u32*)&keydata, len);
}


/*********************************************************************************************************
** 函数名称:	LoadConfigInfo
** 函数功能:	将配置信息从flash中读出
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void LoadKeyData(KeyDataInfo_Def *keydata)
{
    memcpy((u8*)keydata, (u8*)g_bKeyDataInfo, sizeof(KeyDataInfo_Def));
}


/*********************************************************************************************************
** 函数名称:	CheckJumpToAPP
** 函数功能:	检验是否跳转app
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void CheckJumpToAPP(void)
{
    if(g_bKeyDataInfo->JumpFlag == 0x0000AA55)
    {
        if(((*(u32*)(FLASH_APP1_ADDR+4))&0xFF000000)!=0x00000000)
            return;

        iap_load_app(FLASH_APP1_ADDR);
    }
}


/*********************************************************************************************************
** 函数名称:	CheckJumpToAPP
** 函数功能:	检验是否跳转app
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void JumpToIAP(void)
{
    KeyDataInfo_Def KeyDataInfo;

    LoadKeyData(&KeyDataInfo);
    KeyDataInfo.JumpFlag = 0xFFFFFFFF;
    SaveKeyData(KeyDataInfo);
}


/*********************************************************************************************************
** 函数名称:	JumpToAPP
** 函数功能:	跳转app
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void JumpToAPP(void)
{
    if(g_bKeyDataInfo->JumpFlag != 0x0000AA55)
    {
        KeyDataInfo_Def KeyDataInfo;

        LoadKeyData(&KeyDataInfo);
        KeyDataInfo.JumpFlag = 0x0000AA55;
        SaveKeyData(KeyDataInfo);
    }
}


/*********************************************************************************************************
** 函数名称:	EraseFlashSector
** 函数功能:	按扇区擦除flash
** 输入参数:   sector号
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 EraseFlashSector(u16 sector)
{
    FLASH_Status status = FLASH_COMPLETE;

//    LL_Data_Cache_Disable();		//FLASH擦除期间,必须禁止数据缓存

    status = FLASH_EraseSector(sector);

//    LL_Data_Cache_Enable();	//FLASH擦除结束,开启数据缓存

    if(status == FLASH_COMPLETE)
        return FM_OK;
    else
        return ERR_FM_ERASEFLASH;
}


/*********************************************************************************************************
** 函数名称:	EraseFlashAPP
** 函数功能:	擦除所有app的Flash
** 输入参数:   无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 EraseFlashAPP(void)
{
    return FLASH_Erase(PROGRAM_APP_BASE,PROGRAM_APP_LENGTH/4);
}

/*********************************************************************************************************
** 函数名称:	WriteFlash
** 函数功能:	写Flash
** 输入参数:  appxaddr:应用程序的起始地址(高字节在前,转u32);
**						appsize:应用程序大小(高字节在前,转u16)
**						appbuf:应用程序CODE(低字节在前，转u32);
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 WriteFlash(u8* appxaddr, u8* appsize,u8* appbuf)
{
    u8 status = FM_OK;
    u32 t=0;
    u8 i=0;
    u32 addr = 0;
    u16 ilen = 0;
    u8 *dfu=appbuf;

    addr = be32p_to_cpu(appxaddr);
    ilen = be16p_to_cpu(appsize);

    for(t=0; t<ilen; t+=4)
    {
        iapbuf[i++] = le32p_to_cpu(dfu);
        dfu += 4;//偏移4个字节
        if(i==128)
        {
            i=0;
            status = FLASH_Write(addr,iapbuf,128);

            addr+=512;//偏移512 128*4=512
        }
    }

    if(i)//若不满512字节，再写入
    {
        status = FLASH_Write(addr,iapbuf,i);
    }

    return status;
}

/*********************************************************************************************************
** 函数名称:	WriteFlashFlag
** 函数功能:	写Flash的标示为（0xAA55AA55）
** 输入参数:   adr
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void WriteFlashFlag(void)
{
//    LL_Data_Cache_Disable();		//FLASH擦除期间,必须禁止数据缓存

    FLASH_EraseSector(FLASH_JUMPFLAG_ADDR);
    LL_FLASH_Prog1Word(FLASH_JUMPFLAG_ADDR,0x0000AA55,1);	//注意写入顺序，以及需要先擦写！

//    LL_Data_Cache_Enable();	//FLASH擦除结束,开启数据缓存
}

/****************************************************************
 * Function:    Flash_EnableReadProtection
 * Description: Enable the read protection of user flash area.
 * Input:
 * Output:
 * Return:      1: Read Protection successfully enable
 *              2: Error: Flash read unprotection failed
*****************************************************************/
u32 Flash_EnableReadProtection(void)
{
    u32 status = FLASH_COMPLETE;
//	LL_Data_Cache_Disable();		//FLASH写期间,必须禁止数据缓存
    status = LL_FLASH_Prog1Word(0x3FFF1200,0x00000001,0);		//用户OTP配置正码：地址0x3FFF1200，数据0x00000001
    status = LL_FLASH_Prog1Word(0x3FFF1204,0xFFFFFFFE,0);		//用户OTP配置反码：地址0x3FFF1204，数据0xFFFFFFFE

    if(status != FLASH_COMPLETE)
        UART_SendBytes(UART_APP,(u8*)"Fail!\0",5);
    else
        UART_SendBytes(UART_APP,(u8*)"Success!\0",9);

//	LL_Data_Cache_Enable();			//FLASH写期间结束,开启数据缓存

    return (1);
}


/****************************************************************
 * Function:    Flash_DisableReadProtection
 * Description: Disable the read protection of user flash area.
 * Input:
 * Output:
 * Return:      1: Read Protection successfully disable
 *              2: Error: Flash read unprotection failed
*****************************************************************/
u32 Flash_DisableReadProtection(void)
{
    u32 status  =0;
    u32 temp[512]= {0}; //2k扇区

    memcpy(temp, (u8*)0x3FFF1000, 2048);
    temp[128] = 0x00000000;
    temp[129] = 0xFFFFFFFF;

    status = FLASH_Write(0x3FFF1000,temp,512);

    if(status != FM_OK)
        UART_SendBytes(UART_APP,(u8*)"Fail!\0",5);
    else
        UART_SendBytes(UART_APP,(u8*)"Success!\0",9);

    return (1);
}

/****************************************************************
 * Function:    MCU_ReturnBoot
 * Description: Mcu return to Boot.
 * Input:
 * Output:
 * Return:
*****************************************************************/
u32 MCU_ReturnBoot(void)
{
    u32 status = FLASH_COMPLETE;

// 用户模式下的芯片，NVR0区擦除（NVR0地址为0x3FFF0000），擦除后芯片下次复位即开始执行BOOT。
    LL_FLASH_Erase1Sector_Single(0x3FFF0000);

    if(status != FLASH_COMPLETE)
        UART_SendBytes(UART_APP,(u8*)"Fail!\0",5);
    else
        UART_SendBytes(UART_APP,(u8*)"Please Reset MCU!\0",17);

    return (1);
}


/*******************************文件结束***************************************/
