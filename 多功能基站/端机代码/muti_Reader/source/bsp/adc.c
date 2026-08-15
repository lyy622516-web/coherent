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
#include "adc.h"


void ADCChx_Pin_Init(GPIO_TypeDef *GPIOx,uint32_t gpio_pin)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
    GPIO_InitStruct.Pin		= gpio_pin;
    GPIO_InitStruct.Alt		= LL_GPIO_ALT_0;
    GPIO_InitStruct.PuPd	= LL_GPIO_PULL_UP;
    LL_GPIO_Init(GPIOx,&GPIO_InitStruct);
}


void ADC_Init(void)
{
    LL_ADC_InitTypeDef ADC_InitStruct = { 0 };

    ADC_InitStruct.ADCEN = LL_ADC_DISABLE;

    ADC_InitStruct.WorkClkSel	= LL_ADC_WORKCLKSEL_16M;
    ADC_InitStruct.WorkClkDiv	= LL_ADC_WORKCLKDIV_1;
    ADC_InitStruct.ClkSel		= LL_ADC_CLKSEL_WORKCLKDIV1;

    ADC_InitStruct.WorkMode		= LL_ADC_WORKMODE_SINGLE;
    ADC_InitStruct.OneShot		= LL_ADC_ONESHOT_ENABLE;
    ADC_InitStruct.LowPowerMode = LL_ADC_LOWPOWER_DISABLE;
    ADC_InitStruct.AutoSleep	= LL_ADC_AUTOSLEEP_DISABLE;

    ADC_InitStruct.VrefSel	= LL_ADC_VREFH;
    ADC_InitStruct.VcomEn	= LL_ADC_VCOM_DISABLE;

    ADC_InitStruct.SleepWaitTime = 0x0008U;

    ADC_InitStruct.SampleTime		= 96U;
    ADC_InitStruct.ReadyTime		= 0x0U;
    ADC_InitStruct.ConvertTime		= 0x0AU;
    ADC_InitStruct.SampleHoldTime	= 0x3U;

    LL_ADC_Init(ADC0,&ADC_InitStruct);
    LL_ADC_Enable(ADC0);        //开启ADC

    LL_VREF12_Trim(0xab - 23);  //trim vref12
    LL_VREF12_Enable();         //vref12 enable
}


void ADCChxIn_Init(uint8_t ch,uint32_t chx_in)
{
    LL_ADC_ChannelInitTypeDef ADC_ChannelInitStruct = { 0 };

    ADC_ChannelInitStruct.ChxEn				= LL_ADC_CHx_DISABLE;
    ADC_ChannelInitStruct.ChxDiff			= LL_ADC_CHxDIFF_DISABLE;
    ADC_ChannelInitStruct.ChxIn				= chx_in;
    ADC_ChannelInitStruct.ChxTrigSrc		= LL_ADC_CHxTRIGSRC_SOFTWARE;
    ADC_ChannelInitStruct.ChxTrigInvEn		= LL_ADC_CHxTRIGINV_DISABLE;
    ADC_ChannelInitStruct.ChxTrigEdge		= LL_ADC_CHxTRIGEDGE_RISING;
    ADC_ChannelInitStruct.ChxTrigDly		= 0x0U;
    ADC_ChannelInitStruct.ChxOffsetEn		= LL_ADC_CHxOFFSET_DISABLE;
    ADC_ChannelInitStruct.ChxAverageEn		= LL_ADC_CHxAVERAGE_DISABLE;
    ADC_ChannelInitStruct.ChxAverageNum		= LL_ADC_CHxAVERAGENUM_8;
    ADC_ChannelInitStruct.ChxCompareEn		= LL_ADC_CHxCOMPARE_DISABLE;
    ADC_ChannelInitStruct.ChxCompareMode	= LL_ADC_CHxCOMPAREMODE_LARGER;

    LL_ADC_ChannelInit(ADC0,ch,&ADC_ChannelInitStruct);

    LL_ADC_SetChxEn(ADC0,ch,LL_ADC_CHx_ENABLE);   //ADC转换通道使能
}


uint32_t ADC_VREFH_VALUE = 3300;
//获得ADC值
//ch: 通道值 0~3，取值范围为：ADC_Channel_0~ADC_Channel_3
//返回值:转换结果
uint16_t Get_Adc(uint8_t ch)
{
    uint32_t retval;
    //uint32_t timeout=0;
    LL_ADC_ClearAllStatus(ADC0);
    LL_ADC_SoftTrig(ADC0);

    while ( 1 )                                         //等待转换完成
    {
        retval = LL_ADC_GetStatus(ADC0,(1 << ch) | LL_ADC_FLAG_DONEERR);
        if ( LL_ADC_FLAG_DONEERR & retval )
        {
            LL_ADC_ClearStatus(ADC0,LL_ADC_FLAG_DONEERR);
            systick_delay_ms(5);
            LL_ADC_SoftTrig(ADC0);
            continue;
        }
        if ((1 << ch) & retval )
            break;
//		if (++timeout > 10000)//超时退出，注意限值要根据主频和ADC速率调整
//			break;
    }
    return ((uint16_t) LL_ADC_GetChxResult(ADC0,ch));   //返回最近一次ADC0转换结果
}


void Get_Vrefh(uint32_t ch)
{
    uint32_t val;
    LL_ADC_Disable(ADC0);                               //关闭ADC
    LL_ADC_SetChxIn(ADC0,ch,LL_ADC_CHxIN_VREF);
    LL_ADC_Enable(ADC0);                                //开启ADC
    systick_delay_ms(1);                                //等待ADC稳定
    val				= Get_Adc(ch);
    ADC_VREFH_VALUE = 1200 * 4096 / val;
    //printf("VDDA_VALUE (mV)-> %d \n",ADC_VREFH_VALUE);

    LL_ADC_Disable(ADC0);                               //关闭ADC
    LL_ADC_SetChxIn(ADC0,ch,LL_ADC_CHxIN_TEMPERTURE);
    LL_ADC_Enable(ADC0);                                //开启ADC
    systick_delay_ms(1);
    val = Get_Adc(ch);
}


//获取指定通道的转换值，取times次,然后平均
//times:获取次数
//返回值:通道ch的times次转换结果平均值

uint16_t Get_Adc_Average(uint32_t ch,uint32_t ch_in,uint8_t cnt)
{
    uint32_t	temp_val = 0;
    uint8_t		t;

    if ( LL_ADC_GetChxIn(ADC0,ch) != ch_in )
    {
        //ADC输入源需要切换
        LL_ADC_SetChxIn(ADC0,ch,ch_in); //ADC输入源切换
        Get_Adc(ch);                    //ADC输入源切换需要先转换一次
    }

    for ( t = 0; t < cnt; t++ )
    {
        temp_val += Get_Adc(ch);
    }
    return (temp_val / cnt);
}

