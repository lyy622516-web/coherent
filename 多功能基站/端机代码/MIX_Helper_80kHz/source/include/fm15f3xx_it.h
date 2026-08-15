/**
  ******************************************************************************
  * @file    fm15f3xx_it.h
  * @author  hedong
  * @version V1.0.0
  * @date    2020-03-17
  * @brief   
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 FudanMicroelectronics.
  * All rights reserved.</center></h2>
  *
  ******************************************************************************
*/

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __FM15F3XX_IT_H__
#define __FM15F3XX_IT_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

void UART0_Handler(void);
void UART1_Handler(void);
void UART2_Handler(void);
void STIMER0_Handler(void);
void STIMER1_Handler(void);
void STIMER2_Handler(void);
void STIMER3_Handler(void);
void STIMER4_Handler(void);

//void STIMER5_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __FM15F3XX_IT_H_ */
