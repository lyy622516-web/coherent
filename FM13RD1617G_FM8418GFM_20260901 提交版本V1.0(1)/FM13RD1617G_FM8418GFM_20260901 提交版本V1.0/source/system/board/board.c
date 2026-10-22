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
#include <mac.h>

#include "board.h"
#include "function.h"
#include "uart.h"
#include "delay.h"

void LED_GPIO_Init(void);
void SYS_GPIO_Init(void);
void USBPlug_GPIO_Init(void);
void GPIO_NVIC_Init(void);

/*******************************************************************************
* Function Name  	: GPIOPinxConfig
* Description    	: Configures one GPIO pin used by MCU.
* Input          	: GPIOx    : GPIO port.
					: GPIOPinx : GPIO pin.
					: Mode : 0-output,1-input
* Return         	: None.
*******************************************************************************/
void GPIOPinxConfig(GPIO_TypeDef *GPIOx,uint32_t GPIOPinx, eGPIOMode Mode)
{
    LL_GPIO_SetPinMux(GPIOx,GPIOPinx,LL_GPIO_ALT_GPIO);

    switch(Mode)
    {
    case Mode_In_Up:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_IN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_UP);
        break;

    case Mode_In_No:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_IN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_NO);
        break;

    case Mode_In_Down:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_IN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_DOWN);
        break;

    case Mode_Out_Up:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_OUT);
        LL_GPIO_SetPinOD(GPIOx,GPIOPinx,LL_GPIO_OUTPUT_NOOPENDRAIN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_UP);
        break;

    case Mode_Out_No:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_OUT);
        LL_GPIO_SetPinOD(GPIOx,GPIOPinx,LL_GPIO_OUTPUT_NOOPENDRAIN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_NO);

    case Mode_Out_Down:
        LL_GPIO_SetPinDir(GPIOx,GPIOPinx,LL_GPIO_DIRECTION_OUT);
        LL_GPIO_SetPinOD(GPIOx,GPIOPinx,LL_GPIO_OUTPUT_NOOPENDRAIN);
        LL_GPIO_SetPinSlewRate(GPIOx,GPIOPinx,LL_GPIO_SLEWRATE_HIGH);
        LL_GPIO_SetPinPull(GPIOx,GPIOPinx,LL_GPIO_PULL_DOWN);
        break;
    }
}

/*******************************************************************************
* Function Name  : GPIO_Config
* Description    : Configures GPIOs used by MCU.
* Input          : None.
* Return         : None.
*******************************************************************************/
void GPIO_Config(void)
{
    LED_GPIO_Init();
    GPIO_NVIC_Init();
}

/*******************************************************************************
* Function Name  : bsp_gpio_init
* Description    : Configures GPIOs used by MCU.
* Input          : None.
* Return         : None.
*******************************************************************************/
void bsp_gpio_init(void)
{

}


/*********************************************************************************************************
** 函数名称:	LED_GPIO_Init
** 函数功能:	LED初始化
** 输入参数:  无
** 输出参数:  无
** 返回值:		无
*********************************************************************************************************/
void LED_GPIO_Init(void)
{
}

/*********************************************************************************************************
** 函数名称:	USBPlug_GPIO_Init
** 函数功能:	USB DP+拉低在拉高，保证usb重新枚举
** 输入参数:  无
** 输出参数:  无
** 返回值:		无
*********************************************************************************************************/
void USBPlug_GPIO_Init(void)
{
}


/*********************************************************************************************************
** 函数名称:	GPIO_NVIC_Init
** 函数功能:	部分引脚的中断配置
** 输入参数:	无
** 输出参数:	无
** 返回值:		无
*********************************************************************************************************/
void GPIO_NVIC_Init(void)
{
    //关机键的中断配置
//    LL_GPIO_SetPinINT(POWER_OFF_GPIO,POWER_OFF_PIN,LL_GPIO_INTonFALL);	//IRQ
//    NVIC_SetPriority(PWROFF_IRQ, 0);
//    NVIC_EnableIRQ(PWROFF_IRQ);
}


/*********************************************************************************************************
** 函数名称:	STIM_Us_Int_Init
** 函数功能:	通用定时器 用于us单位的计时
** 输入参数:  	u32 us, STn_Type STn, IRQn_Type IRQn
** 输出参数:  	无
** 返回值:		无
** 备注：定时器溢出时间计算方法:Tout=mod0*(2^psc)/sysclk
*********************************************************************************************************/
void STIM_Us_Int_Init(u32 us, STn_Type STn, IRQn_Type IRQn)
{
    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);

    LL_STIM_Reset(STn);								//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_MODCNT);		//定时器

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,LL_TIM_PSC_DIV16);
    LL_STIM_SetMod0Value(STn,us);		//1us*n

    LL_STIM_EnableINT(STn);
    LL_STIM_Enable(STn);

    // 设置中断号优先级及开启中断
    NVIC_SetPriority(IRQn, 0);
    NVIC_EnableIRQ(IRQn);
}

/*********************************************************************************************************
** 函数名称:	STIM3_Disable
** 函数功能:	通用定时器关闭
** 输入参数:  	STn_Type STn, IRQn_Type IRQn
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void STIM_Us_Disable(STn_Type STn, IRQn_Type IRQn)
{
    NVIC_DisableIRQ(IRQn);

    LL_STIM_ClearFlag(STn);		//清中断标志
    LL_STIM_Disable(STn);			//关中断
}

/*********************************************************************************************************
** 函数名称:	STIM3_Disable
** 函数功能:	通用定时器3 重载计数值
** 输入参数:  	无
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void STIM_Us_Reload(STn_Type STn)
{
    LL_STIM_Reset(STn);
}


/*********************************************************************************************************
** 函数名称:	STIM4_Int_Init
** 函数功能:	通用定时器4中断初始化,ns中断
** 输入参数:  	无
** 输出参数:  	无
** 返回值:		无
** 备注：定时器溢出时间计算方法:Tout=mod0*(2^psc)/sysclk
*********************************************************************************************************/
void STIM4_Int_Init(uint16_t ms_count)
{
    STn_Type STn = ST4;
    IRQn_Type IRQn = STIMER4_IRQn;

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);

    LL_STIM_Reset(STn);								//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_MODCNT);	//定时器

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,LL_TIM_PSC_DIV16);
    //LL_STIM_SetMod0Value(STn,31250*5);		//1s*n
    LL_STIM_SetMod0Value(STn,1000*ms_count);		//1s*n

    LL_STIM_EnableINT(STn);
    LL_STIM_Enable(STn);

    // 设置中断号优先级及开启中断
    NVIC_SetPriority(IRQn, 0);
    NVIC_EnableIRQ(IRQn);
}

/*********************************************************************************************************
** 函数名称:	STIM4_Disable
** 函数功能:	通用定时器4关闭
** 输入参数:  	无
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void STIM4_Disable(void)
{
    STn_Type STn = ST4;
    IRQn_Type IRQn = STIMER4_IRQn;

    NVIC_DisableIRQ(IRQn);

    LL_STIM_ClearFlag(STn);		//清中断标志
    LL_STIM_Disable(STn);			//关中断
}


/*********************************************************************************************************
** 函数名称:	STIM5_Int_Init
** 函数功能:	通用定时器3中断初始化,10ms中断
** 输入参数:  wu
** 输出参数:  无
** 返回值:		无
** 备注：定时器溢出时间计算方法:Tout=mod0*(2^psc)/sysclk
*********************************************************************************************************/
void STIM5_Int_Init(void)
{
    STn_Type STn = ST5;
    IRQn_Type IRQn = STIMER5_IRQn;

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);

    LL_STIM_Reset(STn);								//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_MODCNT);	//定时器

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,LL_TIM_PSC_DIV16);		//16M/16=1M
    LL_STIM_SetMod0Value(STn,10000);		//10ms

    LL_STIM_EnableINT(STn);
    LL_STIM_Enable(STn);

    // 设置中断号优先级及开启中断
    NVIC_SetPriority(IRQn, 0);
    NVIC_EnableIRQ(IRQn);
}

/*********************************************************************************************************
** 函数名称:	PWROFF_IRQ_Handler
** 函数功能:	外部中断GPIOC服务程序
** 输入参数:  	无
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void PWROFF_IRQ_Handler(void)
{
//    u8 i=0;
//    if(LL_GPIO_GetFlagPin_IT(POWER_OFF_GPIO,POWER_OFF_PIN))
//    {
//        NVIC_DisableIRQ(PWROFF_IRQ);
//        LL_GPIO_ClearFlagPin_IT(POWER_OFF_GPIO,POWER_OFF_PIN) ;
//        NVIC_EnableIRQ(PWROFF_IRQ);
//    }
}


/*********************************************************************************************************
** 函数名称:	TIMER_PowerOff_Handler
** 函数功能:	定时器4中断服务函数,用于自动关机
** 输入参数:	无
** 输出参数:	无
** 返回值:		无
*********************************************************************************************************/
void TIMER_PowerOff_Handler(void)
{
//    if(LL_STIM_IsActiveFlag(TIMER_PWROFF)==SET) //溢出中断
//    {
//        STIM4_Disable();
//        SYS_Power_Off(0);
//    }
}


#define BEEP_ST2		  ST2
#define BEEP_ST4		  ST2
#define BEEP_PORT     GPIOE
#define BEEP_GPIO_PE1     LL_GPIO_PIN_1
#define BEEP_GPIO_PE5     LL_GPIO_PIN_5
#define TIMER_10MS	ST5
#define TIMER_STOPBIT		0x80000000
#define TIMER_STOP		(beep_count&TIMER_STOPBIT)
u32 beep_count = TIMER_STOPBIT;	//BEEP计时标识,10ms单位，开启后，定时器计时关闭,最高位1表示停止

/*********************************************************************************************************
** 函数名称:	Beep_Init
** 函数功能:	蜂鸣器IO初始化
** 输入参数:  无
** 输出参数:  无
** 返回值:		无
*********************************************************************************************************/
void Beep_Init(void)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct;

    if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
    {
        GPIO_InitStruct.Pin                     = BEEP_GPIO_PE5;
    }
    else {
        GPIO_InitStruct.Pin                     = BEEP_GPIO_PE1;
    }
    GPIO_InitStruct.PuPd                     = LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed                    = LL_GPIO_SLEWRATE_LOW;
    GPIO_InitStruct.DigitFiltEn              = LL_GPIO_DIGITFILTE_NO;
    GPIO_InitStruct.OType                    = LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.DriveStrength            = LL_GPIO_DRIVES_WEEK;
    GPIO_InitStruct.Alt                      = LL_GPIO_ALT_1;
    GPIO_InitStruct.Lock                     = LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.Irq                      = LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.WECconfig                = LL_GPIO_WKUP_CLOSED;

    LL_GPIO_Init(BEEP_PORT,&GPIO_InitStruct);		//Beep-PE1-gpio
    if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
    {
        LL_GPIO_SetPinDir(BEEP_PORT, BEEP_GPIO_PE5, LL_GPIO_DIRECTION_OUT);
        LL_GPIO_ResetOutputPin(BEEP_PORT,BEEP_GPIO_PE5);//拉低
    }
    else {
        LL_GPIO_SetPinDir(BEEP_PORT, BEEP_GPIO_PE1, LL_GPIO_DIRECTION_OUT);
        LL_GPIO_ResetOutputPin(BEEP_PORT,BEEP_GPIO_PE1);//拉低
    }

}

/*********************************************************************************************************
** 函数名称:	Backlight_PWM_Init
** 函数功能:	Beep_PWM_Init
** 输入参数:  psc：时钟预分频数;mod0:低电平时钟数；mod1:高电平时钟数
** 输出参数:  无
** 返回值:		无
** 备注：定时器溢出时间计算方法:Tout=((mod0-1)+(mod1-1))(2^psc)/sysclk
*********************************************************************************************************/
void Beep_PWM_Init(u32 psc,u16 mod0,u16 mod1)
{
    LL_GPIO_InitTypeDef GPIO_InitStruct;
    if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
    {
        GPIO_InitStruct.Pin                     = BEEP_GPIO_PE5;
    }
    else {
        GPIO_InitStruct.Pin                     = BEEP_GPIO_PE1;
    }


    GPIO_InitStruct.PuPd                    = LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed                   = LL_GPIO_SLEWRATE_LOW;
    GPIO_InitStruct.DigitFiltEn             = LL_GPIO_DIGITFILTE_NO;
    GPIO_InitStruct.OType                   = LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.DriveStrength           = LL_GPIO_DRIVES_WEEK;
    GPIO_InitStruct.Alt                     = LL_GPIO_ALT_6;
    GPIO_InitStruct.Lock                    = LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.Irq                     = LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.WECconfig               = LL_GPIO_WKUP_CLOSED;

    LL_GPIO_Init(BEEP_PORT,&GPIO_InitStruct);		//beep Timer
    
		uint8_t BEEP_ST;
		if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
		{
		   BEEP_ST = BEEP_ST4;
		}
		else
		{
		   BEEP_ST = BEEP_ST2;
		}
		
    LL_CMU_SetStimerClkSrc(BEEP_ST,LL_CMU_STCLK_SYSCLK);		//sys_clk
    
    LL_STIM_Reset((STn_Type)BEEP_ST);						//复位模块
    LL_STIM_SetRunMode((STn_Type)BEEP_ST,LL_TIM_MODE_PWM);	//pwm

    LL_STIM_EnablePrescaler((STn_Type)BEEP_ST);
    LL_STIM_SetPrescaler((STn_Type)BEEP_ST,psc);
    LL_STIM_SetMod0Value((STn_Type)BEEP_ST,mod0);
    LL_STIM_SetMod1Value((STn_Type)BEEP_ST,mod1);

    LL_STIM_Enable((STn_Type)BEEP_ST);
}

/*********************************************************************************************************
** 函数名称:	cpu_beep_ctrl
** 函数功能:	蜂鸣器控制
** 输入参数:  sw:开关; level:亮度;t时间10ms
** 输出参数:  无
** 返回值:		无
*********************************************************************************************************/
int cpu_beep_ctrl(unsigned int sw, unsigned int level, unsigned int t)
{
    int retval = 0;
    u32 psc;
    u16 mod0,mod1;
		uint8_t BEEP_ST;
		if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
		{
		   BEEP_ST = BEEP_ST4;
		}
		else
		{
		   BEEP_ST = BEEP_ST2;
		}
    if(sw == OFF)	//关闭蜂鸣器不需要bit位判定，保证关闭能正常执行
    {
        if(led_beep_flag&0x10)
        {
            LL_STIM_Disable((STn_Type)BEEP_ST);
        }

        Beep_Init();		//IO拉低
        beep_count = 	TIMER_STOPBIT;
        return retval;
    }

    if(led_beep_flag&0x08)
    {
        if(led_beep_flag&0x10)
        {
            switch(level)
            {
            case 1:		//2k-50
                psc = 6;
                mod0 = 750;
                mod1 = 750;
                break;

            case 2:		//4k-50
                psc = 5;
                mod0 = 750;
                mod1 = 750;
                break;

            case 3:		//3k-40
                psc = 6;
                mod0 = 600;
                mod1 = 400;
                break;

            default:
                return retval;
            }
        }
        if(TIMER_STOP)
            STIM5_Int_Init();

        if(led_beep_flag&0x10)
        {
            Beep_PWM_Init(psc,mod0,mod1);
        }
        else
        {
            if( (hw_ver_flag&0x00FF0000)>>16==0x01 && (hw_ver_flag&0x0FFF) == 0x02)
            {
                LL_GPIO_SetOutputPin(BEEP_PORT,BEEP_GPIO_PE5);//拉ga
            }
            else {
                LL_GPIO_SetOutputPin(BEEP_PORT,BEEP_GPIO_PE1);//拉ga
            }
        }
        beep_count = t;
    }

    return retval;
}

/*********************************************************************************************************
** 函数名称:	STIMER5_Handler
** 函数功能:	定时器5中断服务函数
** 输入参数:  	无
** 输出参数: 	无
** 返回值:		无
*********************************************************************************************************/
void STIMER5_Handler(void)
{
    if(LL_STIM_IsActiveFlag(TIMER_10MS)==SET) //溢出中断
    {
        if(beep_count!=TIMER_STOPBIT)
        {
            if(beep_count > 0)
                beep_count--;
            else
            {
                cpu_beep_ctrl(OFF,0,0);
                beep_count = 	TIMER_STOPBIT;
            }
        }

        LL_STIM_ClearFlag(TIMER_10MS);//清除中断标志位

        if(TIMER_STOP)
        {
            LL_STIM_Disable(TIMER_10MS);//没有计时关闭定时器
        }
    }
}

