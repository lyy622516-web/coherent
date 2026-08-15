/**
************************************* Copyright ****************************** 
* (C) Copyright 2019,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : delay.c   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2019-08-12         
* Description:    
*******************************************************************************/

#include "delay.h"
#include "core_cm3.h"

static u8  fac_us=0;							//us延时倍乘数			   

/** @defgroup SysTick_clock_source 
  * @{
  */

#define SysTick_CLKSource_HCLK_Div8    ((uint32_t)0xFFFFFFFB)
#define SysTick_CLKSource_HCLK         ((uint32_t)0x00000004)
#define IS_SYSTICK_CLK_SOURCE(SOURCE) (((SOURCE) == SysTick_CLKSource_HCLK) || \
                                       ((SOURCE) == SysTick_CLKSource_HCLK_Div8))


/**
  * @brief  Configures the SysTick clock source.
  * @param  SysTick_CLKSource: specifies the SysTick clock source.
  *   This parameter can be one of the following values:
  *     @arg SysTick_CLKSource_HCLK_Div8: AHB clock divided by 8 selected as SysTick clock source.
  *     @arg SysTick_CLKSource_HCLK: AHB clock selected as SysTick clock source.
  * @retval None
  */
void SysTick_CLKSourceConfig(uint32_t SysTick_CLKSource)
{
  /* Check the parameters */
  assert_param(IS_SYSTICK_CLK_SOURCE(SysTick_CLKSource));
  if (SysTick_CLKSource == SysTick_CLKSource_HCLK)
  {
    SysTick->CTRL |= SysTick_CLKSource_HCLK;
  }
  else
  {
    SysTick->CTRL &= SysTick_CLKSource_HCLK_Div8;
  }
}
	
			   
//初始化延迟函数
//当使用OS的时候,此函数会初始化OS的时钟节拍
//SYSTICK的时钟固定为AHB时钟的1/8
//SYSCLK:系统时钟频率
void DelayInit(u32 SYSCLK)
{
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);

    SysTick->LOAD=16777215; //重载值设置为最大 2^24=16777216
    SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk; //开启 SYSTICK
    fac_us=SYSCLK;						//不论是否使用OS,fac_us都需要使用
}


//延时 nus
//nus 为要延时的 us 数.
//nus:0~204522252(最大值即 2^32/fac_us@fac_us=48)
void DelayUs(u32 nus)
{
    u32 ticks;
    u32 told,tnow,tcnt=0;
    u32 reload=SysTick->LOAD; //LOAD 的值
    ticks=nus*fac_us; //需要的节拍数
    told=SysTick->VAL; //刚进入时的计数器值
    while(1)
    {
        tnow=SysTick->VAL;

        if(tnow!=told)
        {
            if(tnow<told)
                tcnt+=told-tnow;//这里注意 SYSTICK 是递减的计数器就可以.
            else
                tcnt+=reload-tnow+told;
            told=tnow;
            if(tcnt>=ticks)break; //时间超过/等于要延迟的时间,则退出.
        }
    };
}

//延时 nms
//nms:要延时的 ms 数
void DelayMs(u16 nms)
{
    u32 i;
    for(i=0; i< nms; i++) DelayUs(1000);
}






