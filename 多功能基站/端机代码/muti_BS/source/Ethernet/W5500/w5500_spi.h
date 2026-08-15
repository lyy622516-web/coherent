#ifndef __W5500_SPI_H_
#define __W5500_SPI_H_

#include "function.h"

#define SPI_SSN_PIN		GPIO_PIN_7
#define SPI_MOSI_PIN	GPIO_PIN_6
#define SPI_MISO_PIN	GPIO_PIN_5
#define SPI_SCK_PIN		GPIO_PIN_4
#define SPI_PORT		GPIOA
#define SPIx			SPI0


void W5500_SPI_Init(void);
uint8_t W5500_SPI_RW_Byte(uint8_t cmd_addr);
uint8_t W5500_SPI_RW_3Byte(uint32_t cmd_addr);



#endif

