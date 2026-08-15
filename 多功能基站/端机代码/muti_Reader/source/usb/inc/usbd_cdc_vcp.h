/**
  ******************************************************************************
  * @file    usbd_cdc_vcp.h
  * @author  fmsh
  * @version V1.0.0
  * @date    2019.07
  * @brief   Header for usbd_cdc_vcp.c file.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USBD_CDC_VCP_H
#define __USBD_CDC_VCP_H

/* Includes ------------------------------------------------------------------*/
#include <mac.h>

#include "usbd_cdc_core.h"
#include "usbd_conf.h"


#define USBCDC_HOST_SIZE		RX_BUFFER_LENGTH


extern uint8_t Usbcdc_Host_DataBuf[USBCDC_HOST_SIZE];  	//Ω” ’ª∫≥Â
extern uint32_t Usbcdc_Host_ReSize;


/* Exported typef ------------------------------------------------------------*/
/* The following structures groups all needed parameters to be configured for the 
   ComPort. These parameters can modified on the fly by the host through CDC class
   command class requests. */
typedef struct
{
  uint32_t bitrate;
  uint8_t  format;
  uint8_t  paritytype;
  uint8_t  datatype;
}LINE_CODING;

/* Exported constants --------------------------------------------------------*/
/* The following define is used to route the USART IRQ handler to be used.
   The IRQ handler function is implemented in the usbd_cdc_vcp.c file. */

#define EVAL_COM1                      UART2
#define DEFAULT_CONFIG                  0
#define OTHER_CONFIG                    1

/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
void EVAL_COM_IRQHandler(void);

/* send data function */
void VCP_SendData( USB_OTG_CORE_HANDLE *pdev, uint8_t* pbuf, uint32_t  buf_len);
uint32_t VCP_CheckDataSent (void);
void VCP_ReceiveData(USB_OTG_CORE_HANDLE *pdev, uint8_t  *pbuf, uint32_t   buf_len);
uint32_t VCP_CheckDataReceived(void);

void VCP_SendBytes(uint8_t* sdata, uint16_t sdlen);
uint16_t VCP_RecvData(uint8_t* rdata, uint16_t rdlen);

#endif /* __USBD_CDC_VCP_H */

