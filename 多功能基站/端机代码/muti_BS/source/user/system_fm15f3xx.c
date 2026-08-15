/**************************************************************************//**
 * @file     system_fm15f3xx.c
 * @brief    CMSIS Cortex-M3 Device Peripheral Access Layer Source File for
 *           FM15F3XX <Device>
 * @version  V1.01
 * @date     14. November 2017
 *
 * @note
 *
 ******************************************************************************/
/* Copyright (c) 2017 ARM LIMITED

   All rights reserved.
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions are met:
   - Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.
   - Redistributions in binary form must reproduce the above copyright
     notice, this list of conditions and the following disclaimer in the
     documentation and/or other materials provided with the distribution.
   - Neither the name of ARM nor the names of its contributors may be used
     to endorse or promote products derived from this software without
     specific prior written permission.
   *
   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
   AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
   IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
   ARE DISCLAIMED. IN NO EVENT SHALL COPYRIGHT HOLDERS AND CONTRIBUTORS BE
   LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
   CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
   SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
   INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
   CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
   ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
   POSSIBILITY OF SUCH DAMAGE.
   ---------------------------------------------------------------------------*/


#include <stdint.h>
#include "fm15f3xx.h"
#include "fm15f3xx_ll_cmu.h"
#include "fm15f3xx_ll_pmu.h"

/*----------------------------------------------------------------------------
  DEFINES
 *----------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------
  Clock Variable definitions
 *----------------------------------------------------------------------------*/
/* ToDo: initialize SystemCoreClock with the system core clock frequency value
         achieved after system intitialization.
         This means system core clock frequency after call to SystemInit()    */
uint32_t system_clk = 180000000;

void SystemClock_Config(void)
{
    LL_CMU_InitTypeDef CMU_InitStruct;
    /*OSC Select: Xtal and IRC16M*/
    CMU_InitStruct.OscType       = LL_CMU_OSCTYPE_IRC16M;
    /*Xtal Value, if select Xtal*/
    CMU_InitStruct.XtalHz        = 18000000;
    /*PLL Clock: On or Off*/
    CMU_InitStruct.PLL.PLLState  = LL_CMU_PLL_ON;
    /*PLL Clock Source select*/
    CMU_InitStruct.PLL.PLLSource = LL_CMU_PLLCLK_IRC16M;
    /*
    CMU_InitStruct.PLL.PLLFreqHz可以设置的频率（MHz）：
    PLL参考频率选16MHz:
    90,92,94,96,100,104,108,112,116,120,124,128,132,136,140,144,148,152,156,160,164,168,172,176,180
    PLL参考频率选12MHz:
    90,92,93,94,96,99,102,105,108,111,114,117,120,123,126,129,132,135,138,141,144,150,156,162,168,174,180
    */
    CMU_InitStruct.PLL.PLLFreqHz = system_clk;

    /*Main Clock(Pre-Clock of Sys_clk) Source select*/
    CMU_InitStruct.MainClkSrc    = LL_CMU_MCGMAINCLK_PLLCLK;
    /*Main Clock(Sys_clk) Prescaler */
    CMU_InitStruct.MainClkDiv    = LL_CMU_MAINCLK_DIV001;
    /*Bus Clock Prescaler */
    CMU_InitStruct.BusClkDiv     = LL_CMU_REUSEDIV3_DIV3;//LL_CMU_REUSEDIV3_DIV3

    LL_CMU_SysClkInit(&CMU_InitStruct);
}


void SystemClock_Config_cmt2310A(void)
{
    LL_CMU_InitTypeDef CMU_InitStruct;
    /*OSC Select: Xtal and IRC16M*/
    CMU_InitStruct.OscType       = LL_CMU_OSCTYPE_IRC16M;
    /*Xtal Value, if select Xtal*/
    CMU_InitStruct.XtalHz        = 18000000;
    /*PLL Clock: On or Off*/
    CMU_InitStruct.PLL.PLLState  = LL_CMU_PLL_ON;
    /*PLL Clock Source select*/
    CMU_InitStruct.PLL.PLLSource = LL_CMU_PLLCLK_IRC16M;
    /*
    CMU_InitStruct.PLL.PLLFreqHz可以设置的频率（MHz）：
    PLL参考频率选16MHz:
    90,92,94,96,100,104,108,112,116,120,124,128,132,136,140,144,148,152,156,160,164,168,172,176,180
    PLL参考频率选12MHz:
    90,92,93,94,96,99,102,105,108,111,114,117,120,123,126,129,132,135,138,141,144,150,156,162,168,174,180
    */
    CMU_InitStruct.PLL.PLLFreqHz = 180000000;

    /*Main Clock(Pre-Clock of Sys_clk) Source select*/
    CMU_InitStruct.MainClkSrc    = LL_CMU_MCGMAINCLK_PLLCLK;
    /*Main Clock(Sys_clk) Prescaler */
    CMU_InitStruct.MainClkDiv    = LL_CMU_MAINCLK_DIV010;
    /*Bus Clock Prescaler */
    CMU_InitStruct.BusClkDiv     = LL_CMU_REUSEDIV3_DIV3;//LL_CMU_REUSEDIV3_DIV3

    LL_CMU_SysClkInit(&CMU_InitStruct);
}

/*----------------------------------------------------------------------------
  Clock functions
 *
 * @param  none
 * @return none
 *
 * @brief  Setup the microcontroller system.
 *         Initialize the System.
 */
void SystemInit (void)
{
    /* ToDo: add code to initialize the system
         do not use global variables because this function is called before
         reaching pre-main. RW section maybe overwritten afterwards.          */
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_0);

}
