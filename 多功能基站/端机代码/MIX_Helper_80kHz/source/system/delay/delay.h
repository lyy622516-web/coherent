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


#ifndef __DELAY_H_
#define __DELAY_H_

#include "function.h"

void DelayInit(u32 SYSCLK);
void DelayMs(u16 nms);
void DelayUs(u32 nus);

#endif





























