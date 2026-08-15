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

#ifndef __SYS_H_
#define __SYS_H_

#include "fm15f3xx.h"

//#define AT_VOICEDATA_SECTION_INIT(var) __attribute__((section("Voicedata.init"))) var

#define IWDG_FEED		LL_WDT_FeedDog(WDT0);


//以下为汇编函数
void WFI_SET(void);		//执行WFI指令
void INTX_DISABLE(void);//关闭所有中断
void INTX_ENABLE(void);	//开启所有中断
void MSR_MSP(uint32_t addr);	//设置堆栈地址

void STOP_WKUP_CFG(void);
void EnterLowpowerMode(void);

#endif




