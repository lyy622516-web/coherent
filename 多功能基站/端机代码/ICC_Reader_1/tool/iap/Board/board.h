/**
************************************* Copyright ******************************
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : board.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2020-03-17
* Description:
*******************************************************************************/


#ifndef __BOARD_H_
#define __BOARD_H_


#include "function.h"

#define BEEP_TIME_START		200
#define BEEP_TIME_CARD		20

#define BEEP_LV_L		1
#define BEEP_LV_M		2
#define BEEP_LV_H		3

typedef enum
{
    Mode_In_Up = 0,	//高速，pullup
    Mode_In_No,		//高速，nopull
    Mode_In_Down,		//高速，pulldown
    Mode_Out_Up,		//高速，推挽，pullup
    Mode_Out_No,		//高速，推挽，nopull
    Mode_Out_Down,		//高速，推挽，pulldown
} eGPIOMode;

typedef enum
{
    Mode_normal = 1,			//正常
    Mode_short,					//短鸣
    Mode_long,					//长鸣
    Mode_double					//双响
} eBeepMode;


#define LED_RED			0x10
#define LED_GREEN		0x20
#define LED_BLUE		0x40
#define LED_NULL		0x00

#define LED_LIGHT_OFF	0x00
#define LED_LIGHT_ON	0x01
#define LED_TOGGLE		0x02

#define LED_SHOW_START		0
#define LED_SHOW_POLL		1
#define LED_SHOW_PRES_3		2
#define LED_SHOW_PRES_4		3
#define LED_SHOW_CMD		5



//硬件资源分配
#define CLKIN_ST			ST0		//大卡槽CLK PWM
#define CARDCLK_ST			ST1		//小卡槽CLK PWM
#define BEEP_ST				ST3		//蜂鸣器PWM

#define TIMER_ANTPLG		ST2		//防插拔计时
#define TIMER_10MS			ST5		//10ms系统总计时

#define TIMER_ANTPLG_IRQ	STIMER2_IRQn
#define TIMER_10MS_IRQ		STIMER5_IRQn

//SPI0
#define SPI0_CLK_PIN		GPIO_PIN_4
#define SPI0_CLK_GPIO		GPIOA

#define SPI0_MISO_PIN		GPIO_PIN_5
#define SPI0_MISO_GPIO		GPIOA

#define SPI0_MOSI_PIN		GPIO_PIN_6
#define SPI0_MOSI_GPIO		GPIOA

//SPI1
#define SPI1_CLK_PIN		GPIO_PIN_8
#define SPI1_CLK_GPIO		GPIOC

#define SPI1_MISO_PIN		GPIO_PIN_9
#define SPI1_MISO_GPIO		GPIOC

#define SPI1_MOSI_PIN		GPIO_PIN_10
#define SPI1_MOSI_GPIO		GPIOC


//SPI2
#define SPI2_CLK_PIN		GPIO_PIN_0
#define SPI2_CLK_GPIO		GPIOC

#define SPI2_MISO_PIN		GPIO_PIN_1
#define SPI2_MISO_GPIO		GPIOC

#define SPI2_MOSI_PIN		GPIO_PIN_2
#define SPI2_MOSI_GPIO		GPIOC


//SPI3
#define SPI3_CLK_PIN		GPIO_PIN_8
#define SPI3_CLK_GPIO		GPIOA

#define SPI3_MISO_PIN		GPIO_PIN_9
#define SPI3_MISO_GPIO		GPIOA

#define SPI3_MOSI_PIN		GPIO_PIN_10
#define SPI3_MOSI_GPIO		GPIOA


//UART0
#define UART0_TX_PIN	GPIO_PIN_0
#define UART0_TX_GPIO	GPIOF

#define UART0_RX_PIN	GPIO_PIN_1
#define UART0_RX_GPIO	GPIOF

//UART1
#define UART1_TX_PIN	GPIO_PIN_14
#define UART1_TX_GPIO	GPIOB

#define UART1_RX_PIN	GPIO_PIN_15
#define UART1_RX_GPIO	GPIOB

//UART2
#define UART2_TX_PIN	GPIO_PIN_2
#define UART2_TX_GPIO	GPIOD

#define UART2_RX_PIN	GPIO_PIN_3
#define UART2_RX_GPIO	GPIOD



//LED GPIO定义

#define LED1_PIN		GPIO_PIN_2
#define LED1_GPIO		GPIOE

#define LED2_PIN		GPIO_PIN_1
#define LED2_GPIO		GPIOE

#define LED3_PIN		GPIO_PIN_0
#define LED3_GPIO		GPIOE

#define LED_RED_OFF 	LL_GPIO_SetOutputPin(LED1_GPIO,LED1_PIN)
#define LED_RED_ON 		LL_GPIO_ResetOutputPin(LED1_GPIO,LED1_PIN)

#define LED_BLUE_OFF 	LL_GPIO_SetOutputPin(LED2_GPIO,LED2_PIN)
#define LED_BLUE_ON 	LL_GPIO_ResetOutputPin(LED2_GPIO,LED2_PIN)

#define LED_GREEN_OFF 	LL_GPIO_SetOutputPin(LED3_GPIO,LED3_PIN)
#define LED_GREEN_ON 	LL_GPIO_ResetOutputPin(LED3_GPIO,LED3_PIN)

#define LED_RED_Toggle		LL_GPIO_TogglePin(LED1_GPIO,LED1_PIN)
#define LED_BLUE_Toggle 	LL_GPIO_TogglePin(LED2_GPIO,LED2_PIN)
#define LED_GREEN_Toggle	LL_GPIO_TogglePin(LED3_GPIO,LED3_PIN)


//FM17
#define FM17_IRQ_GPIO	GPIOA
#define FM17_IRQ_PIN	GPIO_PIN_12

#define FM17_CS_GPIO	GPIOA
#define FM17_CS_PIN		GPIO_PIN_11

#define FM17_NRST_GPIO	GPIOA
#define FM17_NRST_PIN	GPIO_PIN_13

//usb plug
#define USB_PLUG_GPIO	GPIOE
#define USB_PLUG_PIN	GPIO_PIN_5

//beep
#define BEEP_GPIO		GPIOE
#define BEEP_PIN		GPIO_PIN_3

//sel
#define PCSC_HID_GPIO	GPIOA
#define PCSC_HID_PIN	GPIO_PIN_14


//小卡槽

#define CARD_CTRL_GPIO		GPIOF
#define CARD_CTRL_PIN		GPIO_PIN_0

#define CARD_CLK_GPIO		GPIOF
#define CARD_CLK_PIN		GPIO_PIN_4

#define SIM_CTRL_GPIO    	GPIOF
#define SIM_CTRL_PIN    	GPIO_PIN_1

#define SIM_RST_GPIO		GPIOD
#define SIM_RST_PIN			GPIO_PIN_4

#define SAM_CTRL_GPIO    	GPIOF
#define SAM_CTRL_PIN    	GPIO_PIN_2

#define SAM_RST_GPIO		GPIOF
#define SAM_RST_PIN			GPIO_PIN_3


//大卡槽 TDA8035
#define TDA_CLKIN_GPIO      GPIOC
#define TDA_CLKIN_PIN      	GPIO_PIN_7

#define TDA_CS_GPIO      	GPIOC
#define TDA_CS_PIN       	GPIO_PIN_11

#define TDA_OFFN_GPIO      	GPIOA
#define TDA_OFFN_PIN    	GPIO_PIN_15

#define TDA_RSTIN_GPIO		GPIOB
#define TDA_RSTIN_PIN       GPIO_PIN_11

#define TDA_1V8N_GPIO    	GPIOB
#define TDA_1V8N_PIN    	GPIO_PIN_12

#define TDA_5V3VN_GPIO    	GPIOB
#define TDA_5V3VN_PIN    	GPIO_PIN_13

#define TDA_CLKDIV1_GPIO   	GPIOC
#define TDA_CLKDIV1_PIN    	GPIO_PIN_3

#define TDA_CLKDIV2_GPIO   	GPIOC
#define TDA_CLKDIV2_PIN    	GPIO_PIN_2

#define TDA_CMDVCCN_GPIO    GPIOC
#define TDA_CMDVCCN_PIN    	GPIO_PIN_6




extern u32 present_count;


void GPIOPinxConfig(GPIO_TypeDef *GPIOx,uint32_t GPIOPinx, eGPIOMode Mode);
void GPIO_Config(void);

void USBPlug_GPIO_Init(void);

void LED_Ctrl(u8 ledmap,u8 time);
void BeepCtrl(u8 level, u8 t);
void DevShow_Status(u8 status);
void ClkInOut(u32 clk);
void CardClkOut(u32 clk);

void STIM5_Int_Init(void);

void STIM_Us_Int_Init(u32 us, STn_Type STn, IRQn_Type IRQn);
void STIM_Disable(STn_Type STn, IRQn_Type IRQn);
void STIM_Reload(STn_Type STn);

void TIMER_STIMER2_Handler(void);
void TIMER_STIMER5_Handler(void);

#endif


