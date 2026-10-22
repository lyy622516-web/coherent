/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : uart_dma.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-03-17
* Description:
*******************************************************************************/


#ifndef __UART_H_
#define __UART_H_

#include <mac.h>
#include "function.h"


#define UART_MODE_INT		0
#define UART_MODE_DMA		1

#define UART_DBG_SIZE		(200)
#define UART_HOST_SIZE		RX_BUFFER_LENGTH
#define UART_BUF_SIZE		TX_BUFFER_LENGTH

#define UART_RX_STOP		0x8000			//最高位用作停止标志
#define UART_HOST_LEN		(Uart_Host_ReSize&0x7FFF)
#define UART_DBG_LEN		(Uart_Dbg_ReSize&0x7FFF)

#define	UART_HOST					UART0
#define UART_HOST_SN        		0
#define UART_HOST_IRQ				UART0_IRQn
#define UART_HOST_TX_DMA_CH_SN 		1           //DMA_CHANNEL_1
#define UART_HOST_RX_DMA_CH_SN 		0           //DMA_CHANNEL_0

#define DMA_UART_HOST				UART_HOST   //DMA UART
#define DMA_UART_HOST_SN 			UART_HOST_SN

#define	UART_DBG					UART2
#define UART_DBG_SN         		2
#define UART_DBG_IRQ				UART2_IRQn
#define UART_DBG_TX_DMA_CH_SN 		3           //LL_DMA_CHANNEL_3
#define UART_DBG_RX_DMA_CH_SN 		2           //LL_DMA_CHANNEL_2

#define DMA_UART_DBG				UART_DBG    //DMA UART
#define DMA_UART_DBG_SN 			UART_DBG_SN


//下述宏定义无需修改
#define _MERGE3(x,n,y)	__MERGE3(x,n,y)
#define __MERGE3(x,n,y) x ## n ## y
#define _MERGE2(x,n)	__MERGE2(x,n)
#define __MERGE2(x,n)	x ## n
#define __MERGE(x)		x

#define UART_HOST_RX_DMA_Handler	_MERGE3(DMA_Channel,UART_HOST_RX_DMA_CH_SN,_Handler)
#define UART_HOST_RX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_HOST_RX_DMA_CH_SN)
#define UART_HOST_RX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_HOST_RX_DMA_CH_SN,_IRQn)
#define UART_HOST_RX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_0
#define UART_HOST_RX_DMA_CH_TRIG	_MERGE3(LL_DMA_TRIG_UART,DMA_UART_HOST_SN,_RX_NOEMPTY)   //

#define UART_HOST_TX_DMA_Handler	_MERGE3(DMA_Channel,UART_HOST_TX_DMA_CH_SN,_Handler)
#define UART_HOST_TX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_HOST_TX_DMA_CH_SN)
#define UART_HOST_TX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_HOST_TX_DMA_CH_SN,_IRQn)
#define UART_HOST_TX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_1
#define UART_HOST_TX_DMA_CH_TRIG	_MERGE3(LL_DMA_TRIG_UART,DMA_UART_HOST_SN,_TX_EMPTY)     //


#define UART_DBG_RX_DMA_Handler		_MERGE3(DMA_Channel,UART_DBG_RX_DMA_CH_SN,_Handler)
#define UART_DBG_RX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_DBG_RX_DMA_CH_SN)
#define UART_DBG_RX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_DBG_RX_DMA_CH_SN,_IRQn)
#define UART_DBG_RX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_2
#define UART_DBG_RX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_DBG_SN,_RX_NOEMPTY)   //

#define UART_DBG_TX_DMA_Handler		_MERGE3(DMA_Channel,UART_DBG_TX_DMA_CH_SN,_Handler)
#define UART_DBG_TX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_DBG_TX_DMA_CH_SN)
#define UART_DBG_TX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_DBG_TX_DMA_CH_SN,_IRQn)
#define UART_DBG_TX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_3
#define UART_DBG_TX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_DBG_SN,_TX_EMPTY)     //


extern const u32 UART_BPS[10];
extern const u32 UART_PARITY[3];
extern const u32 UART_STOPBIT[3];

extern u8 Uart_Dbg_ReBuf[UART_DBG_SIZE];   //接收缓冲
extern u8 Uart_Dbg_DataBuf[UART_DBG_SIZE];   //DMA数据接收缓冲
extern u16 Uart_Dbg_ReSize;

extern u8 Uart_Host_ReBuf[UART_HOST_SIZE];   //接收缓冲
extern u8 Uart_Host_DataBuf[UART_HOST_SIZE];   //DMA数据接收缓冲
extern u32 Uart_Host_ReSize;


int fputc(int ch,FILE *f);
u32 LL_Get_UART_Clk(void);


ErrorStatus UART_DMA_SetBuffer(uint32_t Channel, uint32_t SrcAddress, uint32_t DstAddress, uint32_t MajorLoopNum);

void __uart_tx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc);
void __uart_rx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc, const uint32_t transferBytes);

void UART_GPIO_Config(UART_TypeDef *UARTx);
void UART_Config(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity);
void UART_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity);
void UART_Deinit(UART_TypeDef *UARTx);

void UART_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity, u32 idletime);
void UART_DMA_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity);

void UART_SendByte(UART_TypeDef *UARTx,u8 byte);
u8 UART_RecvByte(UART_TypeDef *UARTx);
void UART_SendBytes(UART_TypeDef *UARTx, u8* pSendInfo, u16 nSendCount);

void UART_RecvBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pRecvInfo,uint16_t nRecvCount);
void UART_SendBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pSendInfo,uint16_t nSendCount,uint8_t int_en);

void UART_Printf(UART_TypeDef *UARTx,char* fmt,...);

void UART_DBG_Handler(void);
void UART_HOST_Handler(void);
void STIMER_UART_Idle_Handler(void);

u16 Uart_Dbg_RecvData(u8 mode, u8* rdata, u16 rdlen);


void UART_Timer_Start(void);
void UART_Timer_Stop(void);
void UART_Timer_Relaod(void);


#endif


