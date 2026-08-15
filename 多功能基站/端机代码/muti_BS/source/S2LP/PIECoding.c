#include "PIECoding.h"
#include "board.h"

void PIECoding(uint8_t* data,uint8_t bytelen,uint8_t bitlen){
	
	
	
	
	
	int TXData,temp,k;
	//di 150us
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(240);//520
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(240);//800
	
	//delimiter
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(750);//1300
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(240);//delay_time(1495);//
	
	while(bytelen--)
	{
		TXData = *(data++);
		k = 0x80;
		//1
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);//133  105
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);//270  240
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		//2
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//3
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//4
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//5
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//6
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//7
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);
			k = k>>1;
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		
		//8
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}
		else
		{
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(480);//271
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time(240);
		}	
	}
	if(bitlen!=0)
	{
		TXData = *(data++);
		while(bitlen--)
		{
			k = 0x01<<bitlen;
			temp = TXData&k;
			if(temp==0x00)
			{
				SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
				delay_time(240);
				CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
				delay_time(240);
			}
			else
			{
				SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
				delay_time(480);//271
				CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
				delay_time(240);
			}
		}
	}
	
	
	delay_time(1710);//500us
	
}


void Tx_zw_test(uint8_t* data,uint8_t bytelen,uint8_t bitlen)
{
	int TXData,temp,k;
	//di 150us
	SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
	delay_time(510);
	CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
	delay_time(790);
	
	//delimiter
	SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
	delay_time(1290);//853
	CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
	delay_time(1290);//856
	
	while(bytelen--)
	{
		TXData = *(data++);
		k = 0x80;
		//1
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);//133  105
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);//270  240
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		//2
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//3
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//4
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//5
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//6
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//7
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);
			k = k>>1;
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		
		//8
		temp = TXData&k;
		if(temp==0x00)
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}
		else
		{
			SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(400);//271
			CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
			delay_time(200);
		}	
	}
	if(bitlen!=0)
	{
		TXData = *(data++);
		while(bitlen--)
		{
			k = 0x01<<bitlen;
			temp = TXData&k;
			if(temp==0x00)
			{
				SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
				delay_time(200);
				CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
				delay_time(200);
			}
			else
			{
				SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
				delay_time(400);//271
				CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_13);
				delay_time(200);
			}
		}
	}
	
	
	delay_time(1710);//500us
	
}




