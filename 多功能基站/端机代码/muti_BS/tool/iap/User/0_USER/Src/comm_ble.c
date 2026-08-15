/************************************************************
 Shanghai Fudan MicroeleCardTyperonics Group Company Limited

 file name:comm_bt.c

 version:v0.01

 projeCardType:FM8303
*************************************************************/
#include "function.h"
#include "comm.h"
#include "comm_ble.h"
#include "board.h"
#include <string.h>


u8 Uart5Buf[BUF_LENTH] = {0};
u16 Uart5Len = 0;
u8 BLE_Address[6] = {0};
u8 g_bFlagBLEAddress =FALSE;
u32 CheckCount = 0;			//定时查询计数
u8 BLE_beep = 0;			//ble状态，对应蜂鸣器

u16 TimeOutCnt;
u8 TimeOutCtrl = OFF;


/*********************************************************************************************************
** 输入参数:    BlueTooth_USART1_Init
** 函数功能:    Uart1，蓝牙通讯接口初始化
** 输入参数:    无
** 输出参数:    无
** 返回值:     	无
*********************************************************************************************************/
void BT_UART5_Init(void)
{
    //串口参数初始化
    USART_InitTypeDef USART_InitStructure;
    //初始化参数设置
    USART_DeInit(UART5);
    USART_InitStructure.USART_BaudRate = 115200;                              //波特率57600
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; //字长8位
    USART_InitStructure.USART_StopBits = USART_StopBits_1;                  //1位停止字节
    USART_InitStructure.USART_Parity = USART_Parity_No;                    //无奇偶校验
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//打开Rx接收和Tx发送功能

    USART_Init(UART5, &USART_InitStructure);           //初始化
//	USART_ITConfig(UART5, USART_IT_RXNE, DISABLE);		//开启接收中断
//	USART_Cmd(UART5, DISABLE);                               //启动串口
    USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);		//开启接收中断
    USART_Cmd(UART5, ENABLE);


//	GPIOPinxConfig(BLE_NRESET_GPIO_PORT, BLE_NRESET_PIN, GPIO_Speed_50MHz, GPIO_Mode_Out_PP);
//	GPIO_ResetBits(BLE_NRESET_GPIO_PORT, BLE_NRESET_PIN);
//	SleepMs(100);
//	GPIO_SetBits(BLE_NRESET_GPIO_PORT, BLE_NRESET_PIN);
}

/*********************************************************************************************************
** 函数名称:	USART5_SendData
** 函数功能:	蓝牙数据通过uart1发送
** 输入参数:    ibuf,ilen
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UART5_SendData(u8 *ibuf, u16 ilen)
{
    u16 i,retry=0;

    for(i=0; i<ilen; i++)
    {
        USART_SendData(UART5,ibuf[i]);
        while(USART_GetFlagStatus(UART5, USART_FLAG_TXE) == RESET)			//等待发送完成
        {
            retry++;
            if(retry>=0XFFFE)
                break;  //超时退出
        }
    }
}

/*********************************************************************************************************
** 输入参数:   CheckUartData
** 函数功能:    查询串口收到的数据，并作出判断处理
** 输入参数:    无
** 输出参数:    无
** 返回值:     	无
*********************************************************************************************************/
#define RECV_OK			0
#define RECV_ING		1
#define RECV_ERR		2

u8 CheckUart5Data(void)
{
    if(Uart5Len>=BUF_LENTH) 	//数据溢出,清缓存
    {
        ClrLongBuf(Uart5Buf);
        Uart5Len = 0;
        return	RECV_ERR;
    }

    //开始处理接受数据
    if(Uart5Len>0)
    {
        switch(Uart5Buf[0])
        {
        case STX:		//接受的指令格式	(stx seq len0 len1 cla ins pid p data bcc etx)
            if((Uart5Buf[Uart5Len-1] == ETX)&&((Uart5Buf[3] + ((u16)Uart5Buf[4]<<8) + 7) == Uart5Len))		//收到完整数据
            {
                return RECV_OK;
            }
            else if( (Uart5Buf[3] + ((u16)Uart5Buf[4]<<8) + 7) < Uart5Len)
            {
                ClrLongBuf(Uart5Buf);
                Uart5Len = 0;
                return	RECV_ERR;
            }
            break;

        default:			//无效首字节数据，直接扔掉
            ClrLongBuf(Uart5Buf);
            Uart5Len = 0;
            return	RECV_ERR;
        }
    }

    return	RECV_ING;
}

/*********************************************************************************************************
** 函数名称:	GetBLEAddress
** 函数功能:	获取蓝牙地址
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void GetBLEAddress(void)
{
    UART5_SendData((u8*)"\x11",1);

    CheckCount=0;
}


/*********************************************************************************************************
** 函数名称:	UART5_Interrupt
** 函数功能:	Uart中断程序
** 输入参数:    uart端口
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UART5_Interrupt(void)
{
    if (USART_GetITStatus(UART5, USART_IT_RXNE) != RESET) // Received characters modify string
    {
        USART_ClearITPendingBit(UART5,USART_IT_RXNE);		//清除中断标志.

        //USART_ReceiveData返回值为9bit，最高位校验位
        Uart5Buf[Uart5Len] = (u8)USART_ReceiveData(UART5);				//也行GetData=USART1->DR;
        Uart5Len++;

//		CheckUart5Data();
    }
}


/*********************************************************************************************************
** 函数名称:	BLE_proc
** 函数功能:	ble数据处理
** 输入参数:    uart端口
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 BLE_proc(u8 *ibuf,u16 ilen,u8 *rbuf,u16 *rlen,u32 timerout)
{
    u8 ret;

    ClrLongBuf(Uart5Buf);
    Uart5Len = 0;

//	USART_Cmd(UART5, ENABLE);
//	USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);		//开启接收中断

    LEDShow(3,LED_ON);

    UART5_SendData(ibuf,ilen);		//发送给串口，蓝牙模块

    TimeOutCtrl = ON;
    TimeOutCnt = timerout;		//3000ms超时时间

    while(1)
    {
        ret = CheckUart5Data();

        if(ret == RECV_OK)
        {
            TimeOutCtrl = OFF;

            memcpy(rbuf,Uart5Buf,Uart5Len);
            *rlen = Uart5Len;

//			USART_ITConfig(UART5, USART_IT_RXNE, DISABLE);		//开启接收中断
//			USART_Cmd(UART5, DISABLE);

            ClrLongBuf(Uart5Buf);
            Uart5Len = 0;

            LEDShow(3,LED_OFF);

            return FM_OK;
        }
        else if(ret == RECV_ERR)
        {
            TimeOutCtrl = OFF;

//			USART_ITConfig(UART5, USART_IT_RXNE, DISABLE);		//开启接收中断
//			USART_Cmd(UART5, DISABLE);

            ClrLongBuf(Uart5Buf);
            Uart5Len = 0;
            *rlen = 0;

            return ERR_FM_BLE;
        }
        else
        {
        }

        if(TimeOutCnt==0)			//接收超时
        {
            TimeOutCtrl = OFF;

//			USART_ITConfig(UART5, USART_IT_RXNE, DISABLE);		//开启接收中断
//			USART_Cmd(UART5, DISABLE);

            ClrLongBuf(Uart5Buf);
            Uart5Len = 0;
            *rlen = 0;

            return ERR_FM_OVERTIME;
        }
    }
}

/*********************************************************************************************************
** 函数名称:	BLE_datasend
** 函数功能:	ble数据发送处理
** 输入参数:    uart端口
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void BLE_datasend(u8 *ibuf,u16 ilen)
{
    ClrLongBuf(Uart5Buf);
    Uart5Len = 0;

    LEDShow(3,LED_ON);

    UART5_SendData(ibuf,ilen);		//发送给串口，蓝牙模块
}


/*********************************************************************************************************
** 函数名称:	BLE_datarecv
** 函数功能:	ble数据接收处理
** 输入参数:    uart端口
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void BLE_datarecv(void)
{
    u8 ret=0;

    ret = CheckUart5Data();

    if(ret == RECV_OK)
    {
        memcpy(CmdBuf,Uart5Buf,Uart5Len);
        CmdLen = Uart5Len;
        ClrLongBuf(Uart5Buf);
        Uart5Len = 0;

        if(g_bbleConnStatus == COMM_USB)
        {
            UsbSendProcess(CmdBuf,CmdLen);
        }
        else if(g_bbleConnStatus == COMM_RS232)
        {
            SendFrame(COMM_RS232);
        }
        else if(g_bbleConnStatus == COMM_RS422)
        {
            SendFrame(COMM_RS422);
        }

        LEDShow(3,LED_OFF);

        g_bbleConnStatus = COMM_ING;
    }
    else if(ret == RECV_ERR)
    {
        ClrLongBuf(Uart5Buf);
        Uart5Len = 0;
    }
}







