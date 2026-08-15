#include "s2lp_spi.h"
#include <mac.h>
#include <string.h>
#include "delay.h"
#include "board.h"
#include "rftc_comm.h"

/**
 * @brief write data to registers, whose length is regNum Byte.
 *
 * @param {uint8_t} addr Address to write 
 * @param {uint8_t} regNum The length of data written to s2lp
 * @param {uint8_t*} arrayData Pointer pointed to the array of data
 * @return {none} none
 */
void S2LPSpiWriteRegisters(uint8_t addr, uint8_t regNum, uint8_t* arrayData){
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);  
	CLEAR_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);	   
	delay_time(2);
	
	//transmit header byte
	for(uint8_t i = 0; i < 8; i++){
		CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		
	}
	
	//transmit s2-lp memory map address byte
	for(uint8_t i = 0; i < 8; i++){
		if((addr & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		addr = addr << 1;
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	//transmit data
	for(uint8_t i = 0; i < regNum; i++){
		for(uint8_t j = 0; j < 8; j++){
		if(((arrayData[i]) & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		arrayData[i] = arrayData[i] << 1;
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		}
	}
	
	//Pull up the CS signal
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
}

/**
 * @brief write data to registers, whose length is 1 Byte.
 *
 * @param {uint8_t} addr Address to write 
 * @param {uint8_t} regNum The length of data written to s2lp
 * @return {none} none
 */
void S2_LP_SPI_write_sequence(uint8_t addr,uint8_t data){
	
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);  
	CLEAR_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);	   
	delay_time(2);
	
	//transmit header byte
	for(uint8_t i = 0; i < 8; i++){
		CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		
	}
	
	//transmit s2-lp memory map address byte
	for(uint8_t i = 0; i < 8; i++){
		if((addr & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		addr = addr << 1;
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	//transmit data
	for(uint8_t i = 0; i < 8; i++){
		if((data & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		data = data << 1;
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	//Pull up the CS signal
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	
	
}

/**
 * @brief read data from registers.
 *
 * @param {uint8_t} addr Address to read 
 * @return {revData} received data
 */
uint8_t S2_LP_SPI_read_sequence(uint8_t addr){
	
	uint8_t revData = 0;
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);  
	CLEAR_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);	   
	delay_time(2);
	
	//transmit header byte
	for(uint8_t i = 0; i < 7; i++){
		CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
	delay_time(1);		
	SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	
	
	//transmit s2-lp memory map address byte
	for(uint8_t i = 0; i < 8; i++){
		delay_time(1);		
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		if((addr & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		addr = addr << 1;
		delay_time(1);
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	//receive data
	for(uint8_t i = 0; i < 8; i++){
		delay_time(1);		
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		if ((S2_LP_SDI_PORT->PDIR & S2_LP_SDI) != 0) revData=(revData<<1) +1;	
		else revData=revData<<1;
	}
	//Pull up the CS signal
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	
	return revData;
}

/**
 * @brief send command to S2LP.
 *
 * @param {uint8_t} addr Address to read 
 * @return {status} status
 */
uint16_t S2_LP_SPI_command_sequence(uint8_t cmdCode){
	
	uint16_t status = 0;
	uint8_t currentState = 0;
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);  
	CLEAR_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);	   
	delay_time(2);
	
	//transmit header byte
	SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
	delay_time(1);		
	SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	if ((S2_LP_SDI_PORT->PDIR & S2_LP_SDI) != 0) status=(status<<1) +1;	
	else status=status<<1;
	delay_time(1);
	CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	for(uint8_t i = 0; i < 7; i++){
		CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		delay_time(1);		
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		if ((S2_LP_SDI_PORT->PDIR & S2_LP_SDI) != 0) status=(status<<1) +1;	
		else status=status<<1;
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	
	//transmit s2-lp memory map address byte
	for(uint8_t i = 0; i < 8; i++){
		delay_time(1);
		if((cmdCode & 0x80) == 0) 
			CLEAR_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		else
			SET_BIT(S2_LP_SDO_PORT->PDOR, S2_LP_SDO);
		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
		if ((S2_LP_SDI_PORT->PDIR & S2_LP_SDI) != 0) status=(status<<1) +1;	
		else status=status<<1;
		cmdCode = cmdCode << 1;
		delay_time(1);
		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
	}
	
	//receive data
//	for(uint8_t i = 0; i < 8; i++){
//		delay_time(1);		
//		CLEAR_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
//		delay_time(1);		
//		SET_BIT(S2_LP_SCLK_PORT->PDOR, S2_LP_SCLK);
//		if ((S2_LP_SDI_PORT->PDIR & S2_LP_SDI) != 0) revData=(revData<<1) +1;	
//		else revData=revData<<1;
//	}
	//Pull up the CS signal
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);
	
	currentState = ((status & 0xFF00) >> 8) & 0xFE;
	return status;
}



//软件SPI
void S2_LP_SPI_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_5;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOE,&GPIO_InitStruct);
		
	LL_GPIO_InitTypeDef GPIO_InitStruct4 = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_4|LL_GPIO_PIN_5;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	LL_GPIO_InitTypeDef GPIO_InitStruct6 = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_6;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_IN;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	SET_BIT(S2_LP_CS_PORT->PDOR, S2_LP_CS);//Pull up the CS signal
	
//	SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);
//	SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);
//	CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);//CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);
//	
//	SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_9);//某个开关
	
}


void S2LP_Net_work_function(uint8_t helperID,uint8_t helperFreq){
	uint8_t  SPI_RData  = 0;		
	uint16_t  RW_Data;	
			
//	RW_Data=0x057F;//GPIO0 input
//	SPI_RData=SPI_send_16bits(RW_Data,1); ///< 主机向从机发送数据			
//	
//	RW_Data=0x063D;//GPIO0 input
//	SPI_RData=SPI_send_16bits(RW_Data,1); ///< 主机向从机发送数据
	
	//S2_LP_SPI_write_sequence(0x00, 0x00);//configure GPIO0 input

//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);		

	//SystemClock_Config();
	
	if(1){
		S2LP_Net_work_init(helperID,helperFreq);
		delay_time(5000);
		S2LP_Net_work_init(helperID,helperFreq);
		delay_time(5000);
//		SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	}
	//Net_work_init(helperID,helperFreq);
	//delay_time(5000);		

#if 0 //选择放大器读写器芯片调制S2_LP
		S2_LP_SPI_write_sequence(0x00, 0x00);//configure GPIO0 output
		S2_LP_SPI_write_sequence(0x01, 0x11);//configure GPIO1 input
#endif


#if 0   //选择MCU调制S2_LP
		S2_LP_SPI_write_sequence(0x01, 0x00);//configure GPIO1 output
		S2_LP_SPI_write_sequence(0x00, 0x11);//configure GPIO0 input
#endif

}


void S2LP_Net_work_init(uint8_t helperID, uint8_t helperFreq)
{
	//===Preamble=====

	unsigned char NetworkCmd[3];
    unsigned char crc;
		
	NetworkCmd[0] = helperID;

	NetworkCmd[1] = helperFreq;//0x12;
	NetworkCmd[2] = 0;
	crc = crc5(NetworkCmd,17);
	NetworkCmd[2] = NetworkCmd[2] | (crc<<2);
		
    //delimiter
////	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//    delay_time(550);  //12.5us
//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);		
//		
//	//data0
//	delay_time(600);
//	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//    delay_time(550);
//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);			
//	//R->T cal
//	delay_time(2200);
//	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//    delay_time(550);
//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);	
//	//T->R cal
//	delay_time(5300);
//	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//    delay_time(550);
//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);	
//		
//	//tx data0
//	S2LP_send_net_8bits(NetworkCmd[0],0);
//	//tx data1		
//	S2LP_send_net_8bits(NetworkCmd[1],0);
//	//tx data2 crc		
//    S2LP_send_net_8bits(NetworkCmd[2],0);
//    delay_time(1000);


}

void S2LP_send_net_8bits(uint8_t send_data, uint8_t crc_flag){
	int i;
//	for(i = 0; i < 8; i++){
//		if((crc_flag == 1) && (i == 6)){
//		  break;
//		}
//		if((send_data & 0x80) == 0){
//			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(600);
//			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(550);
//		}
//		else{
//			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(1200);
//			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(550);
//		}
//		send_data=send_data<<1;
//		
//	}
//	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);	
}

