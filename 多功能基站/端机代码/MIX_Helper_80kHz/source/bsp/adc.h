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
#ifndef __ADC_H_
#define __ADC_H_


#ifdef __cplusplus
extern "C" {
#endif


#include "fm15f3xx.h"
#include "fm15f3xx_conf.h"


#define  TEST_ADC_CH LL_ADC_CHANNEL_1


void ADC_Init(void);


void ADCChxIn_Init(uint8_t ch,uint32_t chx_in);


uint16_t Get_Adc_Average(uint32_t ch,uint32_t ch_in,uint8_t cnt);


#ifdef __cplusplus
}
#endif
#endif
