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

#include "delay.h"
#include "core_cm3.h"
			   
//SYSCLK:系统时钟频率
void DelayInit(u32 SYSCLK)
{
	init_systick();
}


//延时 nus
//nus 为要延时的 us 数.
//nus:0~204522252(最大值即 2^32/fac_us@fac_us=48)
void DelayUs(u32 nus)
{
	systick_delay_us(nus);
}

//延时 nms
//nms:要延时的 ms 数
void DelayMs(u16 nms)
{
	systick_delay_ms(nms);
}






