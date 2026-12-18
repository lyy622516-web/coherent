/**
************************************* Copyright ******************************
* (C) Copyright 2019,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : app.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2019-08-02
* Description:
*******************************************************************************/


/* Includes ------------------------------------------------------------------*/
#include "function.h"

#include "uart.h"
#include "comm.h"
#include "delay.h"
#include "board.h"
#include "flash.h"
#include "contactless.h"
#include "contact.h"
#include "tda8035.h"
#include "antiplug.h"
#include "card_ctrl.h"

#include "usb_bsp.h"
#include "usbd_usr.h"
#include "usbd_customhid_core.h"
#include "usbd_customhid_desc.h"

__ALIGN_BEGIN USB_OTG_CORE_HANDLE USB_OTG_dev __ALIGN_END ;


/*********************************************************************************************************
** 函数名称: System_Init
** 函数功能: 设备模块初始化
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void System_Init(void)
{
    /* Configure the Vector Table location add offset address ----*/
    SCB->VTOR = FLASH_APP1_ADDR;//设置偏移量

//MCU系统初始化，时钟，延时，IO等外设
    SystemClock_Config();
    DelayInit(LL_CMU_GetSysClock()/1000000U);

    //10ms中断计时初始化
    STIM5_Int_Init();
}


/*********************************************************************************************************
** 函数名称:  Hardware_Init
** 函数功能:  设备硬件初始化
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void Hardware_Init(void)
{
    GPIO_Config();

//USB接口初始化
    USBD_Init(&USB_OTG_dev,
              USB_OTG_FS_CORE_ID,
              &CUSTOMHID_desc,
              &USBD_CUSTOMHID_cb,
              &USR_cb);

//串口初始化
    UART_DMA_COMM_Init(UART_APP,115200,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8,1);

//射频硬件配置
    FM17_HWReset();		//初始化17
    FM17_Init(CTP_A);
    FM17_SetRf(OFF);

//7816初始化
    TDA8035_Init();
    DelayMs(10);
    for(u8 sl=0; sl<N_SLOT; sl++)
    {
        ISO7816_ClrParam((eCT_Slot)sl);
        CtDisactive((eCT_Slot)sl);
    }

//防插拔参数初始化
    AntiPlug_Init();

//指示
    DevShow_Status(LED_SHOW_START);

//开看门狗
#ifdef IWDG
    IWDG_Configuration();
#endif
}

/*********************************************************************************************************
** 函数名称:  Device_StatusPoll
** 函数功能:  设备状态轮询
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void Device_StatusPoll(void)
{
#ifdef IWDG
    IWDG_FeedDog();
#endif
    UART_APP_DMA_Handler();
}

/*********************************************************************************************************
** 函数名称:  Device_EventProc
** 函数功能:  设备事件处理
** 输入参数:  无
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void Device_EventProc(void)
{
    if(card_poll_ing == ON)
    {
        Card_Polling();
    }

    if(cmd_data_in == ON)		//处理上位机指令
    {
        CmdProc(CmdBuf,CmdLen);

        ClrLongBuf(CmdBuf,sizeof(CmdBuf));
        CmdLen = 0;
        cmd_data_in = OFF;

        if(card_poll_ing == ON)
        {
            card_poll_ing = OFF;
            DevShow_Status(LED_SHOW_CMD);
        }
    }

    if(resp_data_out == ON)
    {
        CmdResp(RespBuf,RespLen);

        ClrLongBuf(RespBuf,sizeof(RespBuf));
        RespLen = 0;
        resp_data_out = OFF;
    }

    //设备需要复位
    if(rst_flag_in == ON)
    {
        DelayMs(10);
        NVIC_SystemReset();
        while(1);
    }

}


/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
    System_Init();
    Hardware_Init();

    while(1)
    {
        Device_StatusPoll();	//状态轮询
        Device_EventProc();		//事件处理
    }
}



/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT *****END OF FILE****/
