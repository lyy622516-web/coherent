#ifndef _S2LP_SPI_H_ 
#define _S2LP_SPI_H_ 

#include <string.h>
#include "delay.h"
#include "board.h"
//===============S2_LP===============//
#define S2_LP_CS				LL_GPIO_PIN_5
#define S2_LP_CS_PORT			GPIOE

#define S2_LP_SCLK				LL_GPIO_PIN_4
#define S2_LP_SCLK_PORT			GPIOA

#define S2_LP_SDO				LL_GPIO_PIN_5
#define S2_LP_SDO_PORT			GPIOA


#define S2_LP_SDI				LL_GPIO_PIN_6
#define S2_LP_SDI_PORT			GPIOA


//===============S2_LP===============//


void S2_LP_SPI_Init(void);
void S2_LP_SPI_write_sequence(uint8_t addr,uint8_t data);
uint8_t S2LP_SPI_send_16bits(uint16_t send_16data, uint8_t write_flag);
uint8_t S2_LP_SPI_read_sequence(uint8_t addr);
uint16_t S2_LP_SPI_command_sequence(uint8_t cmdCode);
void S2LPSpiWriteRegisters(uint8_t addr, uint8_t regNum, uint8_t* arrayData);

void S2LP_Net_work_function(uint8_t helperID,uint8_t helperFreq);
void S2LP_Net_work_init(uint8_t helperID, uint8_t helperFreq);
void S2LP_send_net_8bits(uint8_t send_data, uint8_t crc_flag);





#endif 

