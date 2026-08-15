/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : board.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-03-17
* Description:
*******************************************************************************/

#include "board.h"
#include "delay.h"
#include "function.h"
#include "uart.h"

#if APP_MODE
#include "antiplug.h"
#endif


#define iRED		0
#define iGREEN		1
#define iBLUE		2

#define TIMER_STOPBIT		0x80000000
#define TIMER_STOP			(present_count&led_count[iRED]&led_count[iGREEN]&led_count[iBLUE]&TIMER_STOPBIT)

u32 present_count = TIMER_STOPBIT;		//在场检测计时
u32 led_count[3] = {TIMER_STOPBIT,TIMER_STOPBIT,TIMER_STOPBIT};	//计时标识,10ms单位，开启后，定时器计时关闭,最高位1表示停止

u16 g_nLED_Timer[3] = {0,0,0};
u8 g_bLED_Toggle[3] = {OFF,OFF,OFF};




void LED_GPIO_Init(void);
void CTL_GPIO_Init(void);
void CT_GPIO_Init(void);
void Beep_Init(void);
void CommSel_Init(void);
void USBPlug_GPIO_Init(void);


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
//    LED_GPIO_Init();
//    CTL_GPIO_Init();
//    CT_GPIO_Init();
//    Beep_Init();
//    CommSel_Init();
//    USBPlug_GPIO_Init();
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
//    GPIOPinxConfig(USB_PLUG_GPIO,USB_PLUG_PIN,Mode_Out_Up);	//nopull

//    LL_GPIO_ResetOutputPin(USB_PLUG_GPIO,USB_PLUG_PIN);
//    DelayMs(10);
//    LL_GPIO_SetOutputPin(USB_PLUG_GPIO,USB_PLUG_PIN);

//    GPIOPinxConfig(USB_PLUG_GPIO,USB_PLUG_PIN,Mode_In_No);	//nopull
}

/*********************************************************************************************************
** 函数名称:	Beep_Init
** 函数功能:	蜂鸣器IO初始化
** 输入参数:  无
** 输出参数:  无
** 返回值:		无
*********************************************************************************************************/
void Beep_Init(void)
{
    GPIOPinxConfig(BEEP_GPIO,BEEP_PIN,Mode_Out_Up);
    LL_GPIO_ResetOutputPin(BEEP_GPIO,BEEP_PIN);		//拉低
}

/*********************************************************************************************************
** 函数名称: CommSel_Init
** 函数功能: 蜂鸣器IO初始化
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void CommSel_Init(void)
{
    GPIOPinxConfig(PCSC_HID_GPIO,PCSC_HID_PIN,Mode_In_Up);
}

/*********************************************************************************************************
** 函数名称: LED_GPIO_Init
** 函数功能: LED初始化
** 输入参数: 无
** 输出参数: 无
** 返回值:	 无
*********************************************************************************************************/
void LED_GPIO_Init(void)
{
    GPIOPinxConfig(LED1_GPIO,LED1_PIN,Mode_Out_Up);
    GPIOPinxConfig(LED2_GPIO,LED2_PIN,Mode_Out_Up);
    GPIOPinxConfig(LED3_GPIO,LED3_PIN,Mode_Out_Up);

    LED_RED_OFF;
    LED_BLUE_OFF;
    LED_GREEN_OFF;
}


/*********************************************************************************************************
** 函数名称: CTL_GPIO_Init
** 函数功能: RF初始化
** 输入参数: 无
** 输出参数: 无
** 返回值:	 无
*********************************************************************************************************/
void CTL_GPIO_Init(void)
{
    GPIOPinxConfig(FM17_NRST_GPIO,FM17_NRST_PIN,Mode_Out_Up);
    GPIOPinxConfig(FM17_CS_GPIO,FM17_CS_PIN,Mode_Out_Up);

    LL_GPIO_ResetOutputPin(FM17_NRST_GPIO,FM17_NRST_PIN);
    LL_GPIO_ResetOutputPin(FM17_CS_GPIO,FM17_CS_PIN);
}

/*********************************************************************************************************
** 函数名称: CT_GPIO_Init
** 函数功能: 接触卡初始化
** 输入参数: 无
** 输出参数: 无
** 返回值:	 无
*********************************************************************************************************/
void CT_GPIO_Init(void)
{
    GPIOPinxConfig(TDA_OFFN_GPIO,TDA_OFFN_PIN,Mode_In_Up);

    GPIOPinxConfig(TDA_CLKIN_GPIO,TDA_CLKIN_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_CS_GPIO,TDA_CS_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_RSTIN_GPIO,TDA_RSTIN_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_1V8N_GPIO,TDA_1V8N_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_5V3VN_GPIO,TDA_5V3VN_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_CLKDIV1_GPIO,TDA_CLKDIV1_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_CLKDIV2_GPIO,TDA_CLKDIV2_PIN,Mode_Out_Up);
    GPIOPinxConfig(TDA_CMDVCCN_GPIO,TDA_CMDVCCN_PIN,Mode_Out_Up);

    LL_GPIO_ResetOutputPin(TDA_CLKIN_GPIO,TDA_CLKIN_PIN);
    LL_GPIO_ResetOutputPin(TDA_CS_GPIO,TDA_CS_PIN);
    LL_GPIO_ResetOutputPin(TDA_RSTIN_GPIO,TDA_RSTIN_PIN);
    LL_GPIO_ResetOutputPin(TDA_1V8N_GPIO,TDA_1V8N_PIN);
    LL_GPIO_ResetOutputPin(TDA_5V3VN_GPIO,TDA_5V3VN_PIN);
    LL_GPIO_ResetOutputPin(TDA_CLKDIV1_GPIO,TDA_CLKDIV1_PIN);
    LL_GPIO_ResetOutputPin(TDA_CLKDIV2_GPIO,TDA_CLKDIV2_PIN);
    LL_GPIO_ResetOutputPin(TDA_CMDVCCN_GPIO,TDA_CMDVCCN_PIN);

    GPIOPinxConfig(CARD_CTRL_GPIO,CARD_CTRL_PIN,Mode_Out_Up);	//IN=0;NC=COM;SAM
    GPIOPinxConfig(CARD_CLK_GPIO,CARD_CLK_PIN,Mode_Out_Up);
    GPIOPinxConfig(SIM_CTRL_GPIO,SIM_CTRL_PIN,Mode_Out_Up);		//0-VCC高
    GPIOPinxConfig(SAM_CTRL_GPIO,SAM_CTRL_PIN,Mode_Out_Up);
    GPIOPinxConfig(SIM_RST_GPIO,SIM_RST_PIN,Mode_Out_Up);
    GPIOPinxConfig(SAM_RST_GPIO,SAM_RST_PIN,Mode_Out_Up);

    LL_GPIO_ResetOutputPin(CARD_CTRL_GPIO,CARD_CTRL_PIN);
    LL_GPIO_ResetOutputPin(CARD_CLK_GPIO,CARD_CLK_PIN);
    LL_GPIO_SetOutputPin(SIM_CTRL_GPIO,SIM_CTRL_PIN);
    LL_GPIO_SetOutputPin(SAM_CTRL_GPIO,SAM_CTRL_PIN);
    LL_GPIO_ResetOutputPin(SIM_RST_GPIO,SIM_RST_PIN);
    LL_GPIO_ResetOutputPin(SAM_RST_GPIO,SAM_RST_PIN);
}

/*********************************************************************************************************
** 函数名称: LED_Ctrl
** 函数功能: 灯圈控制命令
** 输入参数: u8 ctrl,u8 time（100ms单位）
** 输出参数: 无
** 返回值:	 无
*********************************************************************************************************/
void LED_Ctrl(u8 ctrl,u8 time)
{
    u8 mode = ctrl&0x0F;
    u8 ledmap =ctrl>>4;

    for(u8 i=0; i<=iBLUE; i++)
    {
        if(ledmap&(1<<i))
        {
            if(mode != LED_LIGHT_OFF)	//点亮或者闪烁
            {
                if(i==iRED)			LED_RED_ON;
                else if(i==iGREEN)	LED_GREEN_ON;
                else if(i==iBLUE)	LED_BLUE_ON;

                if(time==0)
                {
                    led_count[i] = TIMER_STOPBIT;
                    g_nLED_Timer[i] = 0;
                }
                else
                    led_count[i] = g_nLED_Timer[i] = time*10;	//100ms->10ms;

                if(mode==LED_TOGGLE)
                    g_bLED_Toggle[i] = ON;
                else
                    g_bLED_Toggle[i] = OFF;
            }
            else	//关灯
            {
                if(i==iRED)			LED_RED_OFF;
                else if(i==iGREEN)	LED_GREEN_OFF;
                else if(i==iBLUE)	LED_BLUE_OFF;

                led_count[i] = TIMER_STOPBIT;
                g_bLED_Toggle[i] = OFF;
                g_nLED_Timer[i] = 0;
            }
        }
    }
}


/*********************************************************************************************************
** 函数名称: DevShow_Status
** 函数功能: LED组合指示状态	
** 输入参数: status: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void DevShow_Status(u8 status)
{
    switch(status)
    {
    case LED_SHOW_START:
        LED_Ctrl(LED_RED|LED_LIGHT_ON,0);
        LED_Ctrl(LED_BLUE|LED_TOGGLE,5);
        LED_Ctrl(LED_GREEN|LED_LIGHT_OFF,0);
	
		BeepCtrl(BEEP_LV_M, BEEP_TIME_START);
        break;
	
    case LED_SHOW_POLL:
        LED_Ctrl(LED_RED|LED_LIGHT_ON,0);
        LED_Ctrl(LED_BLUE|LED_TOGGLE,5);
        LED_Ctrl(LED_GREEN|LED_LIGHT_OFF,0);
        break;

    case LED_SHOW_PRES_3:
        LED_Ctrl(LED_RED|LED_LIGHT_ON,0);
        LED_Ctrl(LED_BLUE|LED_LIGHT_ON,0);
        LED_Ctrl(LED_GREEN|LED_LIGHT_OFF,0);
	
		BeepCtrl(BEEP_LV_M, BEEP_TIME_CARD);
        break;

    case LED_SHOW_PRES_4:
        LED_Ctrl(LED_RED|LED_LIGHT_ON,0);
        LED_Ctrl(LED_BLUE|LED_LIGHT_ON,0);
        LED_Ctrl(LED_GREEN|LED_LIGHT_ON,0);
	
		BeepCtrl(BEEP_LV_M, BEEP_TIME_CARD);
        break;
		
    case LED_SHOW_CMD:
        LED_Ctrl(LED_RED|LED_LIGHT_ON,0);
        LED_Ctrl(LED_BLUE|LED_LIGHT_OFF,0);
        LED_Ctrl(LED_GREEN|LED_LIGHT_OFF,0);
        break;

    default:
        break;
    }
}

/*********************************************************************************************************
** 函数名称: Beep_PWM_Init
** 函数功能: Beep_PWM_Init部分初始化(用于蜂鸣器开启)
** 输入参数: psc：时钟预分频数;mod0:低电平时钟数；mod1:高电平时钟数
** 输出参数: 无
** 返回值:	 无
** 备注：定时器溢出时间计算方法:Tout=((mod0+1)+(mod1+1))(2^psc)/sysclk
*********************************************************************************************************/
void Beep_PWM_Init(u32 psc,u16 mod0,u16 mod1)
{
    STn_Type STn = BEEP_ST;

    LL_GPIO_SetPinMux(BEEP_GPIO,BEEP_PIN,LL_GPIO_ALT_6);	//配置PWM输出
    LL_GPIO_SetPinSlewRate(BEEP_GPIO,BEEP_PIN,LL_GPIO_SLEWRATE_HIGH);
    LL_GPIO_SetPinOD(BEEP_GPIO,BEEP_PIN,LL_GPIO_OUTPUT_NOOPENDRAIN);
    LL_GPIO_SetPinPull(BEEP_GPIO,BEEP_PIN,LL_GPIO_PULL_UP);

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);		//16M

    LL_STIM_Reset(STn);						//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_PWM);	//pwm

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,psc);
    LL_STIM_SetMod0Value(STn,mod0);
    LL_STIM_SetMod1Value(STn,mod1);

    LL_STIM_Enable(STn);
}

/*********************************************************************************************************
** 函数名称: ClkIn_PWM_Init
** 函数功能: ClkIn_PWM_Init部分初始化
** 输入参数: psc：时钟预分频数;mod0:低电平时钟数；mod1:高电平时钟数
** 输出参数: 无
** 返回值:	 无
** 备注：定时器溢出时间计算方法:Tout=((mod0+1)+(mod1+1))(2^psc)/sysclk
*********************************************************************************************************/
void ClkIn_PWM_Init(u32 psc,u16 mod0,u16 mod1)
{
    STn_Type STn = CLKIN_ST;

    LL_GPIO_SetPinMux(TDA_CLKIN_GPIO,TDA_CLKIN_PIN,LL_GPIO_ALT_6);	//配置PWM输出
    LL_GPIO_SetPinSlewRate(TDA_CLKIN_GPIO,TDA_CLKIN_PIN,LL_GPIO_SLEWRATE_HIGH);
    LL_GPIO_SetPinOD(TDA_CLKIN_GPIO,TDA_CLKIN_PIN,LL_GPIO_OUTPUT_NOOPENDRAIN);
    LL_GPIO_SetPinPull(TDA_CLKIN_GPIO,TDA_CLKIN_PIN,LL_GPIO_PULL_UP);

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);		//16M

    LL_STIM_Reset(STn);						//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_PWM);	//pwm

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,psc);
    LL_STIM_SetMod0Value(STn,mod0);
    LL_STIM_SetMod1Value(STn,mod1);

    LL_STIM_Enable(STn);
}


/*********************************************************************************************************
** 函数名称: CardClk_PWM_Init
** 函数功能: CardClk_PWM_Init部分初始化
** 输入参数: psc：时钟预分频数;mod0:低电平时钟数；mod1:高电平时钟数
** 输出参数: 无
** 返回值:	 无
** 备注：定时器溢出时间计算方法:Tout=((mod0+1)+(mod1+1))(2^psc)/sysclk
*********************************************************************************************************/
void CardClk_PWM_Init(u32 psc,u16 mod0,u16 mod1)
{
    STn_Type STn = CARDCLK_ST;

    LL_GPIO_SetPinMux(CARD_CLK_GPIO,CARD_CLK_PIN,LL_GPIO_ALT_6);	//配置PWM输出
    LL_GPIO_SetPinSlewRate(CARD_CLK_GPIO,CARD_CLK_PIN,LL_GPIO_SLEWRATE_HIGH);
    LL_GPIO_SetPinOD(CARD_CLK_GPIO,CARD_CLK_PIN,LL_GPIO_OUTPUT_NOOPENDRAIN);
    LL_GPIO_SetPinPull(CARD_CLK_GPIO,CARD_CLK_PIN,LL_GPIO_PULL_UP);

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);		//16M

    LL_STIM_Reset(STn);						//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_PWM);	//pwm

    LL_STIM_EnablePrescaler(STn);
    LL_STIM_SetPrescaler(STn,psc);
    LL_STIM_SetMod0Value(STn,mod0);
    LL_STIM_SetMod1Value(STn,mod1);

    LL_STIM_Enable(STn);
}

/*********************************************************************************************************
** 函数名称: BeepCtrl
** 函数功能: 蜂鸣器控制
** 输入参数: level:亮度;t时间ms
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void BeepCtrl(u8 level, u8 t)
{
    u32 psc;
    u16 mod0,mod1;

    if((level==0)||(t==0))
        return;

    switch(level)
    {
    case 1:		//2k-50
        psc = 3;
        mod0 = 500;
        mod1 = 500;
        break;

    case 2:		//4k-50
        psc = 2;
        mod0 = 500;
        mod1 = 500;
        break;

    case 3:		//3k-40
        psc = 0;
        mod0 = 600*5;
        mod1 = 400*5;
        break;

    default:
        return;
    }

    Beep_PWM_Init(psc,mod0,mod1);

    DelayMs(t);

    LL_STIM_Disable(BEEP_ST);
    Beep_Init();		//IO拉低
}

/*********************************************************************************************************
** 函数名称: ClkInOut
** 函数功能: 大卡槽clk输出控制
** 输入参数: clk
** 输出参数: 无
** 返回值:   无
** 备注：定时器溢出时间计算方法:Tout=((mod0+1)+(mod1+1))(2^psc)/sysclk
*********************************************************************************************************/
void ClkInOut(u32 clk)
{
    if(clk == 0)
    {
        LL_STIM_Disable(CARDCLK_ST);
        GPIOPinxConfig(CARD_CLK_GPIO,CARD_CLK_PIN,Mode_Out_Up);
        LL_GPIO_ResetOutputPin(CARD_CLK_GPIO,CARD_CLK_PIN);
    }

    ClkIn_PWM_Init(0,1,1);
}

/*********************************************************************************************************
** 函数名称: CardClkOut
** 函数功能: 小卡槽clk输出控制
** 输入参数: clk
** 输出参数: 无
** 返回值:   无
** 备注：定时器溢出时间计算方法:Tout=((mod0+1)+(mod1+1))(2^psc)/sysclk
*********************************************************************************************************/
void CardClkOut(u32 clk)
{
    if(clk == 0)
    {
        LL_STIM_Disable(CARDCLK_ST);
        GPIOPinxConfig(CARD_CLK_GPIO,CARD_CLK_PIN,Mode_Out_Up);
        LL_GPIO_ResetOutputPin(CARD_CLK_GPIO,CARD_CLK_PIN);
    }

    CardClk_PWM_Init(0,1,1);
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
** 函数名称:	STIM_Disable
** 函数功能:	通用定时器关闭
** 输入参数:  	STn_Type STn, IRQn_Type IRQn
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void STIM_Disable(STn_Type STn, IRQn_Type IRQn)
{
    NVIC_DisableIRQ(IRQn);

    LL_STIM_ClearFlag(STn);		//清中断标志
    LL_STIM_Disable(STn);			//关中断
}


/*********************************************************************************************************
** 函数名称:	STIM_Us_Reload
** 函数功能:	通用定时器3 重载计数值
** 输入参数:  	无
** 输出参数:  	无
** 返回值:		无
*********************************************************************************************************/
void STIM_Reload(STn_Type STn)
{
    LL_STIM_Reset(STn);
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
    STn_Type STn = TIMER_10MS;
    IRQn_Type IRQn = TIMER_10MS_IRQ;

    LL_CMU_SetStimerClkSrc(STn,LL_CMU_STCLK_IRC16M);

    LL_STIM_Reset(STn);								//复位模块
    LL_STIM_SetRunMode(STn,LL_TIM_MODE_MODCNT);		//定时器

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
** 函数名称:	TIMER_STIMER2_Handler
** 函数功能:	定时器5中断服务函数，用作10ms节拍计时器
** 输入参数:  	无
** 输出参数: 	无
** 返回值:		无
*********************************************************************************************************/
void TIMER_STIMER2_Handler(void)
{
    if(LL_STIM_IsActiveFlag(TIMER_ANTPLG)==SET) //溢出中断
    {
        STIM_Disable(TIMER_ANTPLG,TIMER_ANTPLG_IRQ);

#if APP_MODE
        AntiPlug_Proc();
#endif
    }
}


/*********************************************************************************************************
** 函数名称:	TIMER_STIMER5_Handler
** 函数功能:	定时器5中断服务函数，用作10ms节拍计时器
** 输入参数:  	无
** 输出参数: 	无
** 返回值:		无
*********************************************************************************************************/
void TIMER_STIMER5_Handler(void)
{
    if(LL_STIM_IsActiveFlag(TIMER_10MS)==SET) //溢出中断
    {
        //用于再次检查卡在场的计时
        if(present_count!=TIMER_STOPBIT)
        {
            if(present_count)
                present_count--;
        }

        if(led_count[iRED]!=TIMER_STOPBIT)
        {
            if(led_count[iRED] > 0)
                led_count[iRED]--;
            else
            {
                if(g_bLED_Toggle[iRED]==ON)
                {
                    LED_RED_Toggle;
                    led_count[iRED] = g_nLED_Timer[iRED];
                }
                else
                {
                    LED_RED_OFF;
                    led_count[iRED] = TIMER_STOPBIT;
                }
            }
        }

        if(led_count[iGREEN]!=TIMER_STOPBIT)
        {
            if(led_count[iGREEN] > 0)
                led_count[iGREEN]--;
            else
            {
                if(g_bLED_Toggle[iGREEN]==ON)
                {
                    LED_GREEN_Toggle;
                    led_count[iGREEN] = g_nLED_Timer[iGREEN];
                }
                else
                {
                    LED_GREEN_OFF;
                    led_count[iGREEN] = TIMER_STOPBIT;
                }
            }
        }

        if(led_count[iBLUE]!=TIMER_STOPBIT)
        {
            if(led_count[iBLUE] > 0)
                led_count[iBLUE]--;
            else
            {
                if(g_bLED_Toggle[iBLUE]==ON)
                {
                    LED_BLUE_Toggle;
                    led_count[iBLUE] = g_nLED_Timer[iBLUE];
                }
                else
                {
                    LED_BLUE_OFF;
                    led_count[iBLUE] = TIMER_STOPBIT;
                }
            }
        }

        LL_STIM_ClearFlag(TIMER_10MS);  //清除中断标志位
    }
}










