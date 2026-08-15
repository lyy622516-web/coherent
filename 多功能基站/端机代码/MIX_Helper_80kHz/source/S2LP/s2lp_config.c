#include "s2lp_config.h"
#include "s2lp_spi.h"

#include <stdint.h>

/**

The SPI interface is platform dependent, this means that it should be implemented according to the used hardware.

The function S2LPSpiWriteRegisters(uint8_t address, uint8_t n_regs, uint8_t* buffer) must be implemented.

An example of implementation (for the SDK_EVAL motherboards of the S2-LP kit) can be found into the file: Projects/Drivers/BSP/SDK_Eval_STM32L/Src/SDK_EVAL_Spi_Driver.c
It is advisable to implement also the read registers, the command strobe and the 2 FIFO functions to read and write (no reference in this template code but needed in applications using the FIFO of the S2-LP).


**/



uint8_t configArray[124][2] = {0X00,0X0A,0X01,0XA2,0X02,0XA2,0X03,0XA2,0X05,0X74,0X06,0X35,0X07,0XC2,0X08,0X8F,0X09,0X2F,0X0A,0XC2,0X0C,0X3F,0X0D,0X00,0X0E,0XA3,0X0F,0X6E,0X10,0X77,0X11,0X06,0X12,0X06,0X13,0X13,0X14,0XC8,0X15,0X18,0X16,0X25,0X17,0XE3,0X18,0X28,0X19,0X80,0X1A,0X54,0X1B,0X10,0X1C,0X22,0X1D,0X59,0X1E,0X8C,0X1F,0X55,0X20,0XC0,0X21,0X58,0X2B,0X80,0X2C,0X10,0X2D,0X00,0X2E,0X00,0X2F,0X01,0X30,0X3C,0X31,0X00,0X32,0X14,0X33,0X88,0X34,0X88,0X35,0X88,0X36,0X88,0X37,0X01,0X38,0X00,0X39,0X40,0X3A,0X01,0X3B,0X08,0X3C,0X40,0X3D,0X40,0X3E,0X40,0X3F,0X40,0X40,0X41,0X41,0X00,0X42,0X00,0X43,0X00,0X44,0X00,0X45,0X00,0X46,0X01,0X47,0X00,0X48,0X01,0X49,0X00,0X4A,0X01,0X4B,0X00,0X4C,0XFF,0X4D,0X00,0X4E,0X04,0X4F,0X00,0X50,0X00,0X51,0X00,0X52,0X00,0X53,0X00,0X54,0X28,0X5A,0X13,0X5B,0X0C,0X5C,0X18,0X5D,0X24,0X5E,0X30,0X5F,0X48,0X60,0X60,0X61,0X00,0X62,0X07,0X63,0X01,0X64,0X8A,0X65,0XD0,0X68,0X03,0X69,0X88,0X6A,0X40,0X6B,0X40,0X6C,0X45,0X6D,0X30,0X6E,0X70,0X6F,0X4D,0X75,0X17,0X76,0X9B,0X77,0XF4,0X78,0X39,0X79,0X42,0X8D,0X52,0X8E,0X29,0X8F,0X00,0X90,0X00,0X94,0X70,0X95,0X00,0X99,0X04,0X9A,0X00,0X9C,0X00,0X9D,0X00,0X9E,0X00,0X9F,0X00,0XA0,0X00,0XA2,0X00,0XA4,0X00,0XA5,0X00,0XA6,0X00,0XA7,0X00,0XA8,0X00,0XA9,0X00,0XAA,0X00,0XAB,0X00,0XEF,0X00,0XF0,0X03,0XF1,0XC1};

/* This is the function that initializes the S2-LP with the configuration 
that the user has exported using the GUI */
void SpiritBaseConfiguration(void)
{
  uint8_t tmp[6];
  uint8_t GPIO=1;
	uint8_t tx_FSK=0x00; //0x00=2FSK,0x50=ASK
	uint8_t S2_LP_rate=240;
	uint8_t S2_LP_freq_offset=80;
	
	if(GPIO==1)
	{
		tmp[0] = 0x0A; /* reg. GPIO1_CONF (0x01) */
		tmp[1] = 0x11; /* reg. GPIO1_CONF (0x01) */	
		S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
	}
	else
	{
		tmp[0] = 0x11; /* reg. GPIO1_CONF (0x01) */
		tmp[1] = 0xA2; /* reg. GPIO1_CONF (0x01) */	
		S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
	}		
	
  tmp[0] = 0x55; /* reg. (0x6C) */
  tmp[1] = 0x30; /* reg. (0x6D) *///0x30
  S2LPSpiWriteRegisters(0x6C, 2, tmp);//
	
  tmp[0] = 0x35; /* reg. (0x78) */
  tmp[1] = 0x72; /* reg. (0x79) */
  S2LPSpiWriteRegisters(0x78, 2, tmp);//	

	if(RX_HF_TX_LF)
	{
  tmp[0] = 0x44; /* reg. (0x05) */
  tmp[1] = 0x6C; /* reg. (0x06) */
  tmp[2] = 0x76; /* reg. (0x07) */	
  tmp[3] = 0x27; /* reg. (0x08) */ //freq:920.125MHz	
	}
	else
	{
  tmp[0] = 0x44; /* reg. (0x05) */
  tmp[1] = 0x72; /* reg. (0x06) */
  tmp[2] = 0x4E; /* reg. (0x07) */	
  tmp[3] = 0xC4; /* reg. (0x08) */ //freq:924.875MHz			
	}
	
  tmp[4] = 0xB7; /* reg. (0x09) */
  tmp[5] = 0xB7; /* reg. (0x0A) */ 
  S2LPSpiWriteRegisters(0x05, 6, tmp);//
	
	if(S2_LP_rate==80)
	{
  tmp[0] = 0x93; /* reg. (0x0E) */
  tmp[1] = 0x4C; /* reg. (0x0F) */ 
  tmp[2] = 0x08 | tx_FSK; /* reg. (0x10) */ //59:ASK;09:2FSK
	}
	else if(S2_LP_rate==120)
	{
  tmp[0] = 0x2E; /* reg. (0x0E) */
  tmp[1] = 0x79; /* reg. (0x0F) */ 
  tmp[2] = 0x09 | tx_FSK; /* reg. (0x10) */ //59:ASK;09:2FSK		
	}			
	else if(S2_LP_rate==160)
	{
  tmp[0] = 0x93; /* reg. (0x0E) */
  tmp[1] = 0x4C; /* reg. (0x0F) */ 
  tmp[2] = 0x09 | tx_FSK; /* reg. (0x10) */ //59:ASK;09:2FSK		
	}	
	else if(S2_LP_rate==240)
	{
  tmp[0] = 0x2E; /* reg. (0x0E) */
  tmp[1] = 0x79; /* reg. (0x0F) */ 
  tmp[2] = 0x0A | tx_FSK; /* reg. (0x10) */ //59:ASK;09:2FSK		
	}
	
	if(S2_LP_freq_offset==80)
	{
  tmp[3] = 0x06; /* reg. (0x11) */  //
  tmp[4] = 0x93; /* reg. (0x12) */  //
	}
	else if(S2_LP_freq_offset==160)
	{
  tmp[3] = 0x07; /* reg. (0x11) */  //
  tmp[4] = 0x93; /* reg. (0x12) */  //
	}	
  tmp[5] = 0x81; /* reg. (0x12) */  //	
  S2LPSpiWriteRegisters(0x0E, 6, tmp);//
  
  //tmp[0] = 0x80; /* reg. (0x13) */  // 0x19 0x1B 0x1D可以满足ACPR
 // S2LPSpiWriteRegisters(0x13, 1, tmp);//
	
  tmp[0] = 0x00; /* reg. (0x2E) */
  tmp[1] = 0x01; /* reg. (0x2F) */
  tmp[2] = 0x18; /* reg. (0x30) */
  S2LPSpiWriteRegisters(0x2E, 3, tmp);//
  
  tmp[0] = 0x10; /* reg. (0x5A) */  // 0x19 0x1B 0x1D可以满足ACPR   //old 0x3A;   basestation3=0x30
  S2LPSpiWriteRegisters(0x5A, 1, tmp);//
  
  tmp[0] = 0x7F; /* reg. (0x61) */
  tmp[1] = 0xB7; /* reg. (0x62) */
  tmp[2] = 0x07; /* reg. (0x63) */
  tmp[3] = 0x8B; /* reg. (0x64) */
  S2LPSpiWriteRegisters(0x61, 4, tmp);//
	
}


void S2LPConfigFunc(void){
	for(uint8_t i = 0; i < 124; i++){
		S2_LP_SPI_write_sequence(configArray[i][0],configArray[i][1]);
	}
}

void S2LP_init(void){
	
	SpiritBaseConfiguration();//configure regs
	
	delay_time(10000);
//	S2_LP_SPI_command_sequence(COMMAND_SRES);//software reset
//	delay_time(10000);
	S2_LP_SPI_command_sequence(COMMAND_SABORT);//set state sabort
	delay_time(1000);
  S2_LP_SPI_command_sequence(COMMAND_SLEEP);//set state sleep
}


void S2LP_NetWork_GPIOConfig(void){
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin				= MS2LP_Net_PIN;
	GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
	GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
	GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
	GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
	GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
	GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
	GPIO_InitStruct.PuPd			= LL_GPIO_PULL_UP;
	GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
	GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
	LL_GPIO_Init(MS2LP_Net_Port,&GPIO_InitStruct);
}





