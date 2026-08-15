/**
  ******************************************************************************
  * @file    usb_conf.h
  * @author  fmsh
  * @version V1.0.0
  * @date    2019.07
  * @brief   General low level driver configuration
  ******************************************************************************
  */
  
 /* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_CONF__H__
#define __USB_CONF__H__
#include "fm15f3xx.h"

/** @defgroup USB_CONF
  * @brief USB low level driver configuration file
  */ 
/** @defgroup USB_CONF_Exported_Defines
  */ 
/****************** USB OTG FS PHY CONFIGURATION *******************************
*******************************************************************************/
#ifndef USE_USB_OTG_FS
 #define USE_USB_OTG_FS */
#endif /* USE_USB_OTG_FS */

#ifdef USE_USB_OTG_FS 
 #define USB_OTG_FS_CORE
#endif

/****************** USB OTG CONFIGURATION **********************************/
#ifdef USB_OTG_HS_CORE
 #define RX_FIFO_HS_SIZE                        288
 #define TX0_FIFO_HS_SIZE                       256
 #define TX1_FIFO_HS_SIZE                       256
 #define TX2_FIFO_HS_SIZE                       256
 #define TX3_FIFO_HS_SIZE                       0
 #define TX4_FIFO_HS_SIZE                       0
 #define TX5_FIFO_HS_SIZE                       0
 #define USB_OTG_HS_INTERNAL_DMA_ENABLED
 #define USB_OTG_HS_DEDICATED_EP1_ENABLED
#endif

#ifdef USB_OTG_FS_CORE
 //it could not be modified in FM399
 #define RX_FIFO_FS_SIZE                        (32/4)
 #define TX0_FIFO_FS_SIZE                       (64/4)
 #define TX1_FIFO_FS_SIZE                       (64/4)
 #define TX2_FIFO_FS_SIZE                       (64/4)
 #define TX3_FIFO_FS_SIZE                       0

/****************** USB OTG MODE CONFIGURATION ********************************/
//#define USE_HOST_MODE
#define USE_DEVICE_MODE
//#define USE_OTG_MODE

#ifndef USB_OTG_FS_CORE
 #ifndef USB_OTG_HS_CORE
    #error  "USB_OTG_HS_CORE or USB_OTG_FS_CORE should be defined"
 #endif
#endif

#ifndef USE_DEVICE_MODE
 #ifndef USE_HOST_MODE
    #error  "USE_DEVICE_MODE or USE_HOST_MODE should be defined"
 #endif
#endif

#endif //USB_OTG_FS_CORE

#endif //__USB_CONF__H__
