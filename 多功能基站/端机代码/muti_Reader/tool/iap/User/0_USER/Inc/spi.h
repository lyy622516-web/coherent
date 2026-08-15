/**
************************************* Copyright ****************************** 
* (C) Copyright 2021,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : spi.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2021-12-08         
* Description:    
*******************************************************************************/


#ifndef __SPI_H_
#define __SPI_H_

#include "function.h"


typedef enum {
    SPI_MODE0 = 0,
    SPI_MODE1,
	SPI_MODE2,
	SPI_MODE3
} SPI_ModeType;


void SPI_Deinit(SPI_TypeDef *SPIx);
void SPI_Master_Init(SPI_TypeDef *SPIx, SPI_ModeType SpiMode, u32 BaudRate);

void SPI_WriteByte(SPI_TypeDef *SPIx, u8 value);
void SPI_WriteBytes(SPI_TypeDef *SPIx, u8* data, u32 size);

u8 SPI_ReadByte(SPI_TypeDef *SPIx);



#endif


 

