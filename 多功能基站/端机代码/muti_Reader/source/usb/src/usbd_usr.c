/**
  ******************************************************************************
  * @file    usbd_usr.c
  * @author  fmsh
  * @version V1.0.0
  * @date    2019.07
  * @brief   This file includes the user application layer
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/

#include "usbd_usr.h"
#include "usb_dcd_int.h"
#include "usb_bsp.h"

extern USB_OTG_CORE_HANDLE  USB_OTG_dev;

void USB_Handler(void)
{
    USBD_OTG_ISR_Handler(&USB_OTG_dev);
}

USBD_Usr_cb_TypeDef USR_cb =
{
    USBD_USR_Init,
    USBD_USR_DeviceReset,
    USBD_USR_DeviceConfigured,
    USBD_USR_DeviceSuspended,
    USBD_USR_DeviceResumed,


    USBD_USR_DeviceConnected,
    USBD_USR_DeviceDisconnected,
};


/**
* @brief  USBD_USR_Init
* @param  None
* @retval None
*/
void USBD_USR_Init(void)
{
    return;
}


/**
* @brief  USBD_USR_DeviceReset
* @param  speed : device speed
* @retval None
*/
void USBD_USR_DeviceReset(uint8_t speed)
{
    return;
}


/**
* @brief  USBD_USR_DeviceConfigured
* @param  None
* @retval Status
*/
void USBD_USR_DeviceConfigured(void)
{
    return;
}

/**
* @brief  USBD_USR_DeviceSuspended
* @param  None
* @retval None
*/
void USBD_USR_DeviceSuspended(void)
{
    return;
}


/**
* @brief  USBD_USR_DeviceResumed
* @param  None
* @retval None
*/
void USBD_USR_DeviceResumed(void)
{
    return;
}


/**
* @brief  USBD_USR_DeviceConnected
* @param  None
* @retval Status
*/
void USBD_USR_DeviceConnected(void)
{
    return;
}


/**
* @brief  USBD_USR_DeviceDisonnected
* @param  None
* @retval Status
*/
void USBD_USR_DeviceDisconnected(void)
{
    return;
}
