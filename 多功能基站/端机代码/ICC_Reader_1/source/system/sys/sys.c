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
#include "function.h"
#include "board.h"
#include "sys.h"


//THUMB指令不支持汇编内联
//采用如下方法实现执行汇编指令WFI
void WFI_SET(void)
{
    __WFI();
}
//关闭所有中断(但是不包括fault和NMI中断)
void INTX_DISABLE(void)
{
    __disable_irq();
}
//开启所有中断
void INTX_ENABLE(void)
{
    __enable_irq();
}
//设置栈顶地址
//addr:栈顶地址
void MSR_MSP(uint32_t addr)
{
    __set_MSP(addr);
}

void IRC4M_config_at_stop(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_STOP_DisableIRC4M();
    else
        LL_CMU_STOP_EnableIRC4M();
}

void IRC16M_config_at_stop(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_STOP_DisableIRC16M();
    else
        LL_CMU_STOP_EnableIRC16M();
}

void OSC_config_at_stop(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_STOP_DisableOSC();
    else
        LL_CMU_STOP_EnableOSC();
}


void PLL_config_at_stop(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_STOP_DisablePLL();
    else
        LL_CMU_STOP_EnablePLL();
}

void IRC16M_config_at_wait(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_IDLE_DisableIRC16M();
    else
        LL_CMU_IDLE_EnableIRC16M();
}

void OSC_config_at_wait(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_IDLE_DisableOSC();
    else
        LL_CMU_IDLE_EnableOSC();
}

void PLL_config_at_wait(FunctionalState newstats)
{
    if(DISABLE==newstats)
        LL_CMU_IDLE_DisablePLL();
    else
        LL_CMU_IDLE_EnablePLL();
}

void STOP_WKUP_CFG(void)
{
    LL_PMU_InitTypeDef PMU_InitStruct;

	SET_BIT(USB_PHY->PHYCFG,USB_PHY_PHYCFG_PD);
	
	LL_CMU_STOP_CloseAllModuleClk();
	LL_CMU_STOP_OpenModuleClk(LL_CMU_MDCLK_UART );
	
//	LL_Cache_Enable();
	
//<h>Stop mode config
//<o.0>IRC4M config
//<0=> 	Disable
//<1=>	Enable
#define IRC4M_STOP_CFG ((uint32_t)0x00000000U)
    IRC4M_config_at_stop(IRC4M_STOP_CFG?ENABLE:DISABLE);

//<o.0>IRC16M config
//<0=>	Disable
//<1=>	Enable
#define IRC16M_STOP_CFG ((uint32_t)0x00000001U)
    IRC16M_config_at_stop(IRC16M_STOP_CFG?ENABLE:DISABLE);

//<o.0>OSC config
//<0=>	Disable
//<1=>	Enable
#define OSC_STOP_CFG ((uint32_t)0x00000000U)
    OSC_config_at_stop(OSC_STOP_CFG?ENABLE:DISABLE);

//<o.0>PLL config
//<0=>	Disable
//<1=>	Enable
#define PLL_STOP_CFG ((uint32_t)0x00000001U)
    PLL_config_at_stop(PLL_STOP_CFG?ENABLE:DISABLE);

//	PMU_InitStruct.LLWUINTFSource=LL_LLWU_WKUP_LPTM|LL_LLWU_WKUP_CMPOUT;
//	PMU_InitStruct.INTFEdgeSel=LL_LLWU_WKUP_FALL;

//<o.0>LDO12 config
//<0=>	Normal
//<1=>	Lowpower
#define LDO12_STOP_CFG ((uint32_t)0x00000001U)
    PMU_InitStruct.STOP.LDO12En=LDO12_STOP_CFG?LL_PSTOP_LDO12ENLP_LOWPOWER:LL_PSTOP_LDO12ENLP_NORMAL;

//<o.8..9>LDO12 voltage config
//<0=>	1.0V
//<1=>	1.1V
//<2=>	1.2V
//<3=>	1.3V
#define LDO12_STOP_VTCFG ((uint32_t)0x00000000U)
    PMU_InitStruct.STOP.LDO12CFG=LDO12_STOP_VTCFG;

    PMU_InitStruct.STOP.LDO16En=LL_PSTOP_LDO16ENLP_NORMAL;
//</h>

    PMU_InitStruct.LP_mode=LL_PMU_SLP_STOP;

//WEC WAKEUP CONFIG
	LL_WEC_DisableAllWakeupA();
    LL_WEC_EnableWakeupA(LL_WEC_WKUPA_UART1_INT);	//uart1 ble
	LL_WEC_EnableWakeupA(LL_WEC_WKUPA_STIMER3_INT);	//Timer4
	LL_WEC_EnableWakeupA(LL_WEC_WKUPA_STIMER4_INT);	//Timer4

	LL_WEC_DisableAllWakeupB();
    LL_WEC_EnableWakeupB(LL_WEC_WKUPB_GPIOA);	//key raw col
    LL_WEC_EnableWakeupB(LL_WEC_WKUPB_GPIOE);	//shut powerdown

    LL_PMU_Init(&PMU_InitStruct);
    LL_PMU_DisableiLoad();
}


void EnterLowpowerMode(void)
{
	LL_PMU_DisableiLoad();

    LL_LLWU_Enable();
//    LL_PMU_SetSleepMode(LL_PMU_SLP_WAIT);
    LL_PMU_SetSleepMode(LL_PMU_SLP_STOP);
    LL_LPM_EnableSleep();
    LL_PMU_SetLDOReadyCnt();
    NVIC_EnableIRQ(PM_Int_IRQn);
    __WFI();
}













