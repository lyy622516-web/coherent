/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : iap.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-12-24
* Description:
*******************************************************************************/



/* Includes ------------------------------------------------------------------*/
#include "function.h"
#include "comm.h"
#include "delay.h"
#include "board.h"
#include "flash.h"
#include "uart.h"

#include "usb_bsp.h"
#include "usbd_usr.h"
#include "usbd_cdc_core.h"
#include "usbd_cdc_desc.h"
#include "usbd_cdc_vcp.h"


__ALIGN_BEGIN USB_OTG_CORE_HANDLE USB_OTG_dev __ALIGN_END ;


/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
    CheckJumpToAPP();
    /* Configure the Vector Table location add offset address ----*/
    SCB->VTOR = FLASH_IAP_ADDR;//设置偏移量

//1.MCU系统初始化，时钟，延时，IO等外设
    SystemClock_Config();
    DelayInit(LL_CMU_GetSysClock()/1000000U);
    GPIO_Config();	//初始化IO

    LED_Ctrl(LED_NULL,0);

//3.UART和USB接口初始化
    UART_DMA_COMM_Init(UART_APP,115200,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8,1);

    USBD_Init(&USB_OTG_dev,
              USB_OTG_FS_CORE_ID,
              &USR_CDC_desc,
              &USBD_CDC_cb,
              &USR_cb);

    while(1)
    {
        UART_APP_DMA_Handler();

        if(cmd_data_in == ON)		//处理上位机指令
        {
            CmdProc(CmdBuf,CmdLen);

            ClrLongBuf(CmdBuf,sizeof(CmdBuf));
            CmdLen = 0;
            cmd_data_in = OFF;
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
}



/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT *****END OF FILE****/
