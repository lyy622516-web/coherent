/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/
#ifndef __UTIL_H__
#define __UTIL_H__

#include "core_cm3.h"

typedef enum 
{
  LED1 = 0,
  LED2 = 1,
  LED3 = 2,
  LED4 = 3
} Led_TypeDef;

extern uint32_t us_ticks;
extern uint32_t ms_ticks;
#define LEDn                             4

#define LED1_PIN                         GPIO_Pin_0
#define LED1_GPIO_PORT                   GPIOC

#define LED2_PIN                         GPIO_Pin_1
#define LED2_GPIO_PORT                   GPIOC

#define LED3_PIN                         GPIO_Pin_2
#define LED3_GPIO_PORT                   GPIOC

#define LED4_PIN                         GPIO_Pin_3
#define LED4_GPIO_PORT                   GPIOC

//void LEDInit(Led_TypeDef Led);
//void LEDOn(Led_TypeDef Led);
//void LEDOff(Led_TypeDef Led);
//void LEDToggle(Led_TypeDef Led);
int32_t DELAY_Init(void);
int32_t DELAY_WaituS(uint32_t uS);
int32_t DELAY_WaitmS(uint32_t mS);
uint32_t DELAY_GetuS(void);
uint32_t DELAY_GetuSSince(uint32_t t);
uint32_t DELAY_GetRaw(void);
uint32_t DELAY_DiffuS(uint32_t raw);
uint32_t DELAY_DiffuS2(uint32_t raw, uint32_t later);
uint32_t DELAY_DiffmS(uint32_t raw);

#endif
