/**
************************************* Copyright ******************************
* (C) Copyright 2021,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : spi.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2021-12-08
* Description:
*******************************************************************************/


#include "delay.h"
#include "spi.h"
#include "board.h"


#ifndef SPI_TIMEOUT
#define	SPI_TIMEOUT		200
#endif



/*********************************************************************************************************
** 函数名称:  SPI_Deinit
** 函数功能:
** 输入参数:  SPIx,
** 输出参数:  �
** 返回�:    �
*********************************************************************************************************/
void SPI_Deinit(SPI_TypeDef *SPIx)
{
    if (SPIx == SPI0)
    {
        GPIOPinxConfig(SPI0_CLK_GPIO, SPI0_CLK_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI0_MOSI_GPIO, SPI0_MOSI_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI0_MISO_GPIO, SPI0_MISO_PIN,Mode_In_No);
    }
    else if (SPIx == SPI1)
    {
        GPIOPinxConfig(SPI1_CLK_GPIO, SPI1_CLK_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI1_MOSI_GPIO, SPI1_MOSI_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI1_MISO_GPIO, SPI1_MISO_PIN,Mode_In_No);
    }
    else if (SPIx == SPI2)
    {
        GPIOPinxConfig(SPI2_CLK_GPIO, SPI2_CLK_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI2_MOSI_GPIO, SPI2_MOSI_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI2_MISO_GPIO, SPI2_MISO_PIN,Mode_In_No);
    }
    else if (SPIx == SPI3)
    {
        GPIOPinxConfig(SPI3_CLK_GPIO,SPI3_CLK_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI3_MOSI_GPIO, SPI3_MOSI_PIN,Mode_Out_Up);
        GPIOPinxConfig(SPI3_MISO_GPIO, SPI3_MISO_PIN,Mode_In_No);
    }

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);
    LL_SPI_Disable(SPIx);
}


/*********************************************************************************************************
** 函数名称:  SPI_Master_Init
** 函数功能:
** 输入参数:  SPIx:
**			  mode: spi模式0~3
** 输出参数:  �
** 返回�:    �
*********************************************************************************************************/
void SPI_Master_Init(SPI_TypeDef *SPIx, SPI_ModeType SpiMode, u32 BaudRate)
{
    //SPI时钟为bus clk(已设�60M)--60M/BaudRate
    LL_SPI_InitParamTypeDef SPI_InitParamStruct;

    //配置管脚
    if (SPIx == SPI0)
    {
        LL_GPIO_SetPinMux(SPI0_CLK_GPIO, SPI0_CLK_PIN, GPIO_AF_SPI0);     //spi0_sck
        LL_GPIO_SetPinMux(SPI0_MISO_GPIO, SPI0_MISO_PIN, GPIO_AF_SPI0);     //spi0_miso
        LL_GPIO_SetPinMux(SPI0_MOSI_GPIO, SPI0_MOSI_PIN, GPIO_AF_SPI0);     //spi0_mosi
    }
    else if (SPIx == SPI1)
    {
        LL_GPIO_SetPinMux(SPI1_CLK_GPIO, SPI1_CLK_PIN, GPIO_AF_SPI1);     //spi1_sck
        LL_GPIO_SetPinMux(SPI1_MISO_GPIO, SPI1_MISO_PIN, GPIO_AF_SPI1);     //spi1_miso
        LL_GPIO_SetPinMux(SPI1_MOSI_GPIO, SPI1_MOSI_PIN, GPIO_AF_SPI1);     //spi1_mosi
    }
    else if (SPIx == SPI2)
    {
        LL_GPIO_SetPinMux(SPI2_CLK_GPIO, SPI2_CLK_PIN, GPIO_AF_SPI2);     //spi2_sck
        LL_GPIO_SetPinMux(SPI2_MISO_GPIO, SPI2_MISO_PIN, GPIO_AF_SPI2);     //spi2_miso
        LL_GPIO_SetPinMux(SPI2_MOSI_GPIO, SPI2_MOSI_PIN, GPIO_AF_SPI2);     //spi2_mosi
    }
    else if (SPIx == SPI3)
    {
        LL_GPIO_SetPinMux(SPI3_CLK_GPIO, SPI3_CLK_PIN, GPIO_AF_SPI3);     //spi3_sck
        LL_GPIO_SetPinMux(SPI3_MISO_GPIO, SPI3_MISO_PIN, GPIO_AF_SPI3);     //spi3_miso
        LL_GPIO_SetPinMux(SPI3_MOSI_GPIO, SPI3_MOSI_PIN, GPIO_AF_SPI3);     //spi3_mosi
    }

    /*SPCR1*/
    if(SpiMode == SPI_MODE0)
    {
        SPI_InitParamStruct.ClockPhase		= LL_SPI_CPHA_1EDGE; 			   //LL_SPI_CPHA_2Edge;LL_SPI_CPHA_1Edge
        SPI_InitParamStruct.ClockPolarity	= LL_SPI_CPOL_LOW;				   //LL_SPI_CPOL_High;LL_SPI_CPOL_Low
    }
    else if(SpiMode == SPI_MODE1)
    {
        SPI_InitParamStruct.ClockPhase		= LL_SPI_CPHA_2EDGE; 			   //LL_SPI_CPHA_2Edge;LL_SPI_CPHA_1Edge
        SPI_InitParamStruct.ClockPolarity	= LL_SPI_CPOL_LOW;				   //LL_SPI_CPOL_High;LL_SPI_CPOL_Low
    }
    else if(SpiMode == SPI_MODE2)
    {
        SPI_InitParamStruct.ClockPhase		= LL_SPI_CPHA_1EDGE; 			   //LL_SPI_CPHA_2Edge;LL_SPI_CPHA_1Edge
        SPI_InitParamStruct.ClockPolarity	= LL_SPI_CPOL_HIGH;				   //LL_SPI_CPOL_High;LL_SPI_CPOL_Low
    }
    else	//MODE3
    {
        SPI_InitParamStruct.ClockPhase 		= LL_SPI_CPHA_2EDGE; 			   //LL_SPI_CPHA_2Edge;LL_SPI_CPHA_1Edge
        SPI_InitParamStruct.ClockPolarity	= LL_SPI_CPOL_HIGH;				   //LL_SPI_CPOL_High;LL_SPI_CPOL_Low
    }

    SPI_InitParamStruct.BaudRate		   = BaudRate;							//LL_SPI_BAUDRATE_DIV2;...;LL_SPI_BAUDRATE_DIV256;

    SPI_InitParamStruct.Mode			   = LL_SPI_MODE_MASTER;			   //LL_SPI_Mode_Slave;LL_SPI_Mode_Master
    SPI_InitParamStruct.BitOrder		   = LL_SPI_MSB_FIRST;				   //LL_SPI_LSB_First;LL_SPI_MSB_First
    SPI_InitParamStruct.SSNMode		       = LL_SPI_SSNMODE_HIGH;			   //LL_SPI_SSNMode_High;LL_SPI_SSNMode_Low
    SPI_InitParamStruct.T_BYTE 		       = LL_SPI_TBYTE_1BYTE;			   //LL_SPI_TByte_2byte;LL_SPI_TByte_3byte;LL_SPI_TByte_4byte
    SPI_InitParamStruct.WAIT_CNT		   = LL_SPI_WAITCNT_0CYCLE; 		   //LL_SPI_WaitCNT_1cycle;LL_SPI_WaitCNT_2cycle;LL_SPI_WaitCNT_3cycle
    SPI_InitParamStruct.SSN_MCU_EN 	       = LL_SPI_SSNMCUEN_MCU;		       //LL_SPI_SSNMCUEN_Mcu;LL_SPI_SSNMCUEN_Hardware
    SPI_InitParamStruct.SPI_EN 		       = LL_SPI_SPIEN_DISABLE;			   //LL_SPI_SPIEN_Enable;LL_SPI_SPIEN_Disable
    SPI_InitParamStruct.TXONLY 		       = LL_SPI_TXONLY_DISABLE; 		   //LL_SPI_TXONLY_Enable
    SPI_InitParamStruct.SamplePosition     = LL_SPI_SAMPLEPOSITION_DELAYHALFCYCLE;	   //LL_SPI_SamplePosition_DelayHalfCycle;LL_SPI_SamplePosition_Normal
    SPI_InitParamStruct.SlaveDataSendMode  = LL_SPI_SLAVEDATASENDMODE_NORMAL;  //LL_SPI_SlaveDataSendMode_AheadHalfCycle
    SPI_InitParamStruct.SignalFilterSSN    = LL_SPI_SIGNALFILTERSSN_DISABLE;   //LL_SPI_SignalFilterSSN_Enable;
    SPI_InitParamStruct.SignalFilterSCK    = LL_SPI_SIGNALFILTERSCK_DISABLE;   //LL_SPI_SignalFilterSCK_Enable
    SPI_InitParamStruct.SignalFilterMOSI   = LL_SPI_SIGNALFILTERMOSI_DISABLE;  //LL_SPI_SignalFilterMOSI_Enable
    SPI_InitParamStruct.SSNODEN		       = LL_SPI_SSNODEN_DISABLE;		   //LL_SPI_SsnOdEn_Enable
    /*SPCR2*/
    SPI_InitParamStruct.SSNMCU 		       = LL_SPI_SSNMCU_HIGH;			   //LL_SPI_SSNMCU_Low;LL_SPI_SSNMCU_High
    /*SPCR3*/
    SPI_InitParamStruct.TXONLY_EN		   = LL_SPI_TXONLYEN_DISABLE;			//LL_SPI_TXONLYEN_Disable;LL_SPI_TXONLYEN_Enable
    /*SPIIE*/
    SPI_InitParamStruct.RXNEIE 		       = LL_SPI_RXNEIE_DISABLE;				//LL_SPI_RXNEIE_Enable
    SPI_InitParamStruct.TXEIE			   = LL_SPI_TXEIE_DISABLE;				//LL_SPI_TXEIE_Enable
    SPI_InitParamStruct.RXFHALFIE		   = LL_SPI_RXFHALFIE_DISABLE;			//LL_SPI_RXFHalfIE_Enable
    SPI_InitParamStruct.TXEHalfIE		   = LL_SPI_TXEHALFIE_DISABLE;			//LL_SPI_TXEHalfIE_Enable
    SPI_InitParamStruct.ErrorIE		       = LL_SPI_ERRORIE_DISABLE;			//LL_SPI_ErrorIE_Enable

    LL_SPIx_Init(SPIx, &SPI_InitParamStruct);
    LL_SPI_Enable(SPIx);

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);
}


/*********************************************************************************************************
** 函数名称:	SPI_Write_Byte
** 函数功能:	spi写一个字�
** 输入参数:	SPIx,value
** 输出参数:	�
** 返回�:		�
*********************************************************************************************************/
void SPI_WriteByte(SPI_TypeDef *SPIx, u8 value)
{
    u16 retry=0;

    LL_SPI_TransmitData(SPIx,(u16)value);
    LL_SPI_ReceiveData(SPIx);

    while(LL_SPI_IsBusy(SPIx))	//�查指定的SPI是否�
    {
        retry++;
        if(retry>SPI_TIMEOUT)	 return;		//超时��
    }

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);
}


/*********************************************************************************************************
** 函数名称:  SPI_WriteBytes
** 函数功能:
** 输入参数:  SPIx: [输入]
**			  data: [输入]
**			  size: [输入]
** 输出参数:  �
** 返回�:    �
*********************************************************************************************************/
void SPI_WriteBytes(SPI_TypeDef *SPIx, u8* data, u32 size)
{
    for(u32 i=0; i<size; i++)
    {
        SPI_WriteByte(SPIx,data[i]);
    }
}

/*********************************************************************************************************
** 函数名称:	SPI_Write_Byte
** 函数功能:	spi写一个字�
** 输入参数:	SPIx,value
** 输出参数:	�
** 返回�:		�
*********************************************************************************************************/
u8 SPI_ReadByte(SPI_TypeDef *SPIx)
{
    u8 val=0;
    u16 retry=0;

    LL_SPI_TransmitData(SPIx,0x00ff);

    retry=0;
    while (LL_SPI_IsEmpty_RxFifo(SPIx)) //判断接收是否完成
    {
        retry++;
        if(retry>SPI_TIMEOUT)	return 0;		//超时��
    }
    val=(u8)LL_SPI_ReceiveData(SPIx);

    retry=0;
    while(LL_SPI_IsBusy(SPIx))	//�查指定的SPI是否�
    {
        retry++;
        if(retry>SPI_TIMEOUT)	 return 0;		//超时��
    }

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);

    return val;
}

