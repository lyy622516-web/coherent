/**
************************************* Copyright ****************************** 
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : uart.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2020-03-17         
* Description:    
*******************************************************************************/


#ifndef __UART_DMA_H_
#define __UART_DMA_H_

#include "function.h"
#include "comm.h"

#define	UART_APP			UART0
#define UART_APP_IRQ		UART0_IRQn
#define UART_APP_SN         0
#define	UART_APP_DMA_CH		LL_DMA_CHANNEL_0
						
#define	UART_ID1			UART1
#define UART_ID1_IRQ		UART1_IRQn
#define UART_ID1_SN        	1
#define	UART_ID1_DMA_CH		LL_DMA_CHANNEL_1

#define	UART_SIM			UART2
#define UART_SIM_IRQ		UART2_IRQn
#define UART_SIM_SN        	2
#define	UART_SIM_DMA_CH		LL_DMA_CHANNEL_2

#define UART_MODE_INT		0
#define UART_MODE_DMA		1


//////////////////////////////////////////////////////
#define UART_APP_SIZE		(2500)
#define UART_ID1_SIZE		(300)
#define UART_SIM_SIZE		(300)	//用最大的缓存


#define UART_RX_STOP				0x8000			//最高位用作停止标志
#define UART_APP_LEN				(Uart_APP_ReSize&0x7FFF)
#define UART_ID1_LEN				(Uart_ID1_ReSize&0x7FFF)
#define UART_SIM_LEN				(Uart_SIM_ReSize&0x7FFF)


//用户定义要使用的DMA的串口通道序号
#define DMA_UART_APP				UART_APP    //DMA UART
#define DMA_UART_APP_SN 			UART_APP_SN

#define UART_APP_TX_DMA_CH_SN 		0           //LL_DMA_CHANNEL_0
#define UART_APP_RX_DMA_CH_SN 		1           //LL_DMA_CHANNEL_1

#define DMA_UART_ID1				UART_ID1   //DMA UART
#define DMA_UART_ID1_SN 			UART_ID1_SN

#define UART_ID1_TX_DMA_CH_SN 		2           //LL_DMA_CHANNEL_2
#define UART_ID1_RX_DMA_CH_SN 		3           //LL_DMA_CHANNEL_3

#define DMA_UART_SIM				UART_SIM   //DMA UART
#define DMA_UART_SIM_SN 			UART_SIM_SN

#define UART_SIM_TX_DMA_CH_SN 		4           //LL_DMA_CHANNEL_4
#define UART_SIM_RX_DMA_CH_SN 		5           //LL_DMA_CHANNEL_5

//下述宏定义无需修改
#define _MERGE3(x,n,y)	__MERGE3(x,n,y)
#define __MERGE3(x,n,y) x ## n ## y
#define _MERGE2(x,n)	__MERGE2(x,n)
#define __MERGE2(x,n)	x ## n
#define __MERGE(x)		x

#define UART_APP_TX_DMA_Handler		_MERGE3(DMA_Channel,UART_APP_TX_DMA_CH_SN,_Handler)
#define UART_APP_TX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_APP_TX_DMA_CH_SN)
#define UART_APP_TX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_APP_TX_DMA_CH_SN,_IRQn)
#define UART_APP_TX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_0
#define UART_APP_TX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_APP_SN,_TX_EMPTY)     //

#define UART_APP_RX_DMA_Handler		_MERGE3(DMA_Channel,UART_APP_RX_DMA_CH_SN,_Handler)
#define UART_APP_RX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_APP_RX_DMA_CH_SN)
#define UART_APP_RX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_APP_RX_DMA_CH_SN,_IRQn)
#define UART_APP_RX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_1
#define UART_APP_RX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_APP_SN,_RX_NOEMPTY)   //


#define UART_ID1_TX_DMA_Handler		_MERGE3(DMA_Channel,UART_ID1_TX_DMA_CH_SN,_Handler)
#define UART_ID1_TX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_ID1_TX_DMA_CH_SN)
#define UART_ID1_TX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_ID1_TX_DMA_CH_SN,_IRQn)
#define UART_ID1_TX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_2
#define UART_ID1_TX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_ID1_SN,_TX_EMPTY)     //

#define UART_ID1_RX_DMA_Handler		_MERGE3(DMA_Channel,UART_ID1_RX_DMA_CH_SN,_Handler)
#define UART_ID1_RX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_ID1_RX_DMA_CH_SN)
#define UART_ID1_RX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_ID1_RX_DMA_CH_SN,_IRQn)
#define UART_ID1_RX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_3
#define UART_ID1_RX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_ID1_SN,_RX_NOEMPTY)   //


#define UART_SIM_TX_DMA_Handler		_MERGE3(DMA_Channel,UART_SIM_TX_DMA_CH_SN,_Handler)
#define UART_SIM_TX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_SIM_TX_DMA_CH_SN)
#define UART_SIM_TX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_SIM_TX_DMA_CH_SN,_IRQn)
#define UART_SIM_TX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_4
#define UART_SIM_TX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_SIM_SN,_TX_EMPTY)     //

#define UART_SIM_RX_DMA_Handler		_MERGE3(DMA_Channel,UART_SIM_RX_DMA_CH_SN,_Handler)
#define UART_SIM_RX_DMA_CH			_MERGE2(LL_DMA_CHANNEL_,UART_SIM_RX_DMA_CH_SN)
#define UART_SIM_RX_DMA_CH_IRQ		_MERGE3(DMA_Channel,UART_SIM_RX_DMA_CH_SN,_IRQn)
#define UART_SIM_RX_DMA_CH_PRI		LL_DMA_PRIORITY_FIX_5
#define UART_SIM_RX_DMA_CH_TRIG		_MERGE3(LL_DMA_TRIG_UART,DMA_UART_SIM_SN,_RX_NOEMPTY)   //

#define	UART_WAIT_TXDONE		while(!LL_UART_GetFlag(UARTx,UART_STATUS_TXDONE))

extern const u32 UART_BPS[10];
extern const u32 UART_PARITY[3];
extern const u32 UART_STOPBIT[3];



//函数定义
u32 LL_Get_UART_Clk(void);

ErrorStatus UART_DMA_SetBuffer(uint32_t Channel, uint32_t SrcAddress, uint32_t DstAddress, uint32_t MajorLoopNum);

void __uart_tx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc);
void __uart_rx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc, const uint32_t transferBytes);

void UART_GPIO_EnableTx(UART_TypeDef *UARTx);
void UART_GPIO_EnableRx(UART_TypeDef *UARTx);
void UART_GPIO_DisableTx(UART_TypeDef *UARTx);
void UART_GPIO_DisableRx(UART_TypeDef *UARTx);


void UART_GPIO_Config(UART_TypeDef *UARTx);
void UART_Config(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity);
void UART_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity);
void UART_Deinit(UART_TypeDef *UARTx);

void UART_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity, u32 idletime);
void UART_DMA_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity,u32 idletime);

void UART_SendByte(UART_TypeDef *UARTx,u8 byte);
u8 UART_RecvByte(UART_TypeDef *UARTx);
void UART_SendBytes(UART_TypeDef *UARTx, u8* pSendInfo, u16 nSendCount);

void UART_RecvBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pRecvInfo,uint16_t nRecvCount);
void UART_SendBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pSendInfo,uint16_t nSendCount,uint8_t int_en);

void UART_Printf(UART_TypeDef *UARTx,char* fmt,...);


void UART_APP_Handler(void);
void UART_APP_DMA_Handler(void);


void UART_ID1_Handler(void);
void UART_SIM_Handler(void);

void UART_ID1_DMA_Handler(u32 idle_delay_ms);
void UART_SIM_DMA_Handler(u32 idle_delay_ms);



#endif


