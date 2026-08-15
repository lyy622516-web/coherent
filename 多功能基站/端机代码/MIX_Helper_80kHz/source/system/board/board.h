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


#ifndef __BOARD_H_
#define __BOARD_H_

#include "function.h"
/* note - the idea is to replicate these for the supported MCU type and board type */

/* write sizes are flash specific flash can be internal to CPU or
   on the board itself - and hence the "BOARD" names
   - our code currently supports simplified full page erase/program
     logic */
typedef unsigned int T_BOARD_NV_WR_WORD;
#define BOARD_NV_WR_WORD_SIZE (sizeof(T_BOARD_NV_WR_WORD))
#define BOARD_NV_WR_SIZE_BYTES    2048
#define BOARD_NV_WR_SIZE_WORDS    512
#define BOARD_NV_PAGES_PER_SECTOR 1
#define BOARD_NV_SECTORS          320		//一共640kflash，最后20个扇区最好保留

//#define BOARD_NV_PAGE_MASK        0xFFFFFF00
//#define BOARD_NV_BYTE_MASK        0x000000FF

/* read sizes - you can read as small as 1 byte on Atmel*/
typedef unsigned char T_BOARD_NV_RD_WORD;
#define BOARD_NV_RD_WORD_SIZE (sizeof(T_BOARD_NV_RD_WORD))
#define BOARD_NV_RD_SIZE_BYTES BOARD_NV_RD_WORD_SIZE

/* RAM and Flash base address + size defines
   - potentially both board AND cpu specific especially if external ram
     is involved */
#define BOARD_NV_BASEADDR  0x00000000
#define BOARD_NV_SIZE      0x000A0000

/* The bootloader occupies the first sector of flash */
#define BOARD_NV_BOOT_BASEADDR    BOARD_NV_BASEADDR
#define BOARD_NV_BOOT_SECTOR_SIZE 0x00004000 /* one 16K sector */
#define BOARD_NV_BOOT_SECTOR      0

#ifdef RAMEXEC_BUILD
#define BOARD_RAM_BASEADDR 0x00000000
#else /* flash exec */
#define BOARD_RAM_BASEADDR 0x1FFF8000
#endif /* RAMEXEC_BUILD, flash exec */
#define BOARD_RAM_SIZE     0x00020000

#define CPUPORT_LED0       GPIOC
#define CPUIO_LED0         GPIO_PIN_9//JT_J01 LED1
#define CPUPORT_LED3       GPIOD
#define CPUIO_LED3         GPIO_PIN_4//CH01 04 16通道LED1

#define CPUPORT_FM13RD_RESET GPIOA
#define CPUIO_FM13RD_RESET   GPIO_PIN_15

#define CPUPORT_PA_PWREN     GPIOD
#define CPUIO_PA_PWREN       GPIO_PIN_3

#define CPUPORT_P33_EN       GPIOA
#define CPUIO_P33_EN         GPIO_PIN_7

#define CPUPORT_P18_EN       GPIOC
#define CPUIO_P18_EN         GPIO_PIN_7 | GPIO_PIN_5

#define CPUPORT_VDDIO_EN       GPIOC
#define CPUIO_VDDIO_EN         GPIO_PIN_8

#define CPUPORT_RESERV0_EN       GPIOC
#define CPUIO_RESERV0_EN         GPIO_PIN_9

#define CPUPORT_TCXO_EN      GPIOC
#define CPUIO_TCXO_EN        GPIO_PIN_2

#define CPUPORT_NIRQ0      GPIOC
#define CPUIO_NIRQ0        GPIO_PIN_3


//4通道
#define CPUPORT_ANT_V1    GPIOC
#define CPUIO_ANT_V1     GPIO_PIN_1

#define CPUPORT_ANT_V2    GPIOC
#define CPUIO_ANT_V2     GPIO_PIN_0

#define CPUPORT_ANT_V3    GPIOB
#define CPUIO_ANT_V3     GPIO_PIN_13


//16通道
#define CPUPORT_ANT_A_EN    GPIOC
#define CPUIO_ANT_A_EN      GPIO_PIN_1
#define CPUPORT_ANT_B_EN    GPIOA
#define CPUIO_ANT_B_EN      GPIO_PIN_14

#define CPUPORT_ANT_VCTL1    GPIOF
#define CPUIO_ANT_VCTL1      GPIO_PIN_2

#define CPUPORT_ANT_VCTL2    GPIOD
#define CPUIO_ANT_VCTL2      GPIO_PIN_2

#define CPUPORT_ANT_A_V1    GPIOA
#define CPUIO_ANT_A_V1     GPIO_PIN_6
#define CPUPORT_ANT_A_V2    GPIOA
#define CPUIO_ANT_A_V2     GPIO_PIN_2
#define CPUPORT_ANT_A_V3    GPIOC
#define CPUIO_ANT_A_V3     GPIO_PIN_0

#define CPUPORT_ANT_B_V1    GPIOB
#define CPUIO_ANT_B_V1     GPIO_PIN_13
#define CPUPORT_ANT_B_V2    GPIOB
#define CPUIO_ANT_B_V2     GPIO_PIN_12
#define CPUPORT_ANT_B_V3    GPIOB
#define CPUIO_ANT_B_V3     GPIO_PIN_11


/* high level GPIO lines (exposed via the host interface)*/
#define CPUPORT_GPIO_0    GPIOE
#define CPUIO_GPIO_0    GPIO_PIN_2
#define CPUPORT_GPIO_1    GPIOE
#define CPUIO_GPIO_1    GPIO_PIN_3
#define CPUPORT_GPIO_2    GPIOE
#define CPUIO_GPIO_2    GPIO_PIN_4
#define CPUPORT_GPIO_3    GPIOE
#define CPUIO_GPIO_3    GPIO_PIN_5
#define CPUPORT_GPIO_4    GPIOE
#define CPUIO_GPIO_4    GPIO_PIN_0

/* this is the number of GPIOs exposed at the MAC's host interface
  - not the number of IO lines supported by the given CPU */
#define NUM_MAC_GPIOS 4

#define STM_xUS				ST3
#define STM_xUS_IRQ			STIMER3_IRQn


typedef enum
{
    Mode_In_Up = 0,	//高速，pullup
    Mode_In_No,		//高速，nopull
    Mode_In_Down,		//高速，pulldown
    Mode_Out_Up,		//高速，推挽，pullup
    Mode_Out_No,		//高速，推挽，nopull
    Mode_Out_Down,		//高速，推挽，pulldown
} eGPIOMode;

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
#define UART2_TX_PIN	GPIO_PIN_14
#define UART2_TX_GPIO	GPIOA

#define UART2_RX_PIN	GPIO_PIN_5
#define UART2_RX_GPIO	GPIOE

//SPI0-DIS/FM11专用
#define SPI1_CLK_PIN		GPIO_PIN_8
#define SPI1_CLK_GPIO		GPIOC

#define SPI1_MISO_PIN		GPIO_PIN_9
#define SPI1_MISO_GPIO		GPIOC

#define SPI1_MOSI_PIN		GPIO_PIN_10
#define SPI1_MOSI_GPIO		GPIOC

#define SPI1_CS_FPGA_PIN	GPIO_PIN_11
#define SPI1_CS_FPGA_GPIO	GPIOC


//================HW=================
#define MS2LP_Net_Port		GPIOF
#define MS2LP_Net_PIN		GPIO_PIN_3

#define OPATH_PORT			GPIOD
#define OPATH_PIN			GPIO_PIN_3
#define OPATH_924			CLEAR_BIT
#define OPATH_920			SET_BIT

#define IPATH_PORT	  GPIOC
#define IPATH_PIN			GPIO_PIN_7
#define IPATH_923			CLEAR_BIT
#define IPATH_921			SET_BIT

#define SWIN_EX_PORT		GPIOC
#define SWIN_EX_PIN			GPIO_PIN_4
#define	INTERNAL			SET_BIT
#define EXTERNAL			CLEAR_BIT

#define RXSP4T_PORT			GPIOC
#define RXSP4T_PIN1			GPIO_PIN_8
#define RXSP4T_PIN2			GPIO_PIN_9

#define RECEIVERID			0xA1

#define FDW_MCU_PA14_to_MCU         LL_GPIO_PIN_14  

#define RX_HF_TX_LF   1    //0: base rx 920, tx 924; 1: base rx 924, tx 920

//================HW=================
#define HW_FDW_FLAG   1


#define LED_OFF 		LL_GPIO_SetOutputPin(GPIOB,GPIO_PIN_8)
#define LED_ON			LL_GPIO_ResetOutputPin(GPIOB,GPIO_PIN_8);


void bsp_gpio_init(void);

void GPIOPinxConfig(GPIO_TypeDef *GPIOx,uint32_t GPIOPinx, eGPIOMode Mode);
void GPIO_Config(void);
void USBPlug_GPIO_Init(void);

void STIM_Us_Int_Init(u32 us, STn_Type STn, IRQn_Type IRQn);
void STIM_Us_Disable(STn_Type STn, IRQn_Type IRQn);
void STIM_Us_Reload(STn_Type STn);

void Beep_Init(void);

int cpu_beep_ctrl(unsigned int sw, unsigned int level, unsigned int t);
void STIM4_Int_Init(uint16_t ms_count);
void STIM4_Disable(void);

#endif



