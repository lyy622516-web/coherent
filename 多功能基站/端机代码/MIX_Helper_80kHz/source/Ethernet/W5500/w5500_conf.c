/*
**************************************************************************************************
* @file    		w5500_conf.c
* @author  		WIZnet Software Team 
* @version 		V1.0
* @date    		2015-02-14
* @brief  		配置MCU，移植W5500程序需要修改的文件，配置W5500的MAC和IP地址
**************************************************************************************************
*/
#include <stdio.h> 
#include <string.h>

#include "w5500_conf.h"
#include "w5500.h"
#include "w5500_spi.h"
#include "function.h"

typedef struct _DHCP_GET
{
  uint8 mac[6];
  uint8 lip[4];
  uint8 sub[4];
  uint8 gw[4];
  uint8 dns[4];	
}DHCP_Get;

DHCP_Get DHCP_GET;

CONFIG_MSG  ConfigMsg;																	/*配置结构体*/
EEPROM_MSG_STR EEPROM_MSG;															/*EEPROM存储信息结构体*/

/*定义MAC地址,如果多块W5500网络适配板在同一现场工作，请使用不同的MAC地址*/
uint8_t mac[6]={0x00,0x08,0xdc,0x11,0x11,0x08};

/*定义默认IP信息*/
static uint8_t W5500RevData = 0;

uint8_t local_ip[4]  ={192,168,1,22};											/*定义W5500默认IP地址*/
uint8_t subnet[4]    ={255,255,255,0};										/*定义W5500默认子网掩码*/
uint8_t gateway[4]   ={192,168,1,1};											/*定义W5500默认网关*/
uint8_t dns_server[4]={192,168,1,1};									/*定义W5500默认DNS*/

uint16_t local_port=1000;	                       					/*定义本地端口*/

/*定义远端IP信息*/
uint8_t  remote_ip[4]={192,168,1,101};											/*远端IP地址*/
uint16_t remote_port=1000;																/*远端端口号*/

/*IP配置方法选择，请自行选择*/
uint8_t	ip_from=IP_FROM_DEFINE;				

uint8_t   dhcp_ok   = 0;													   			/*dhcp成功获取IP*/
uint32_t	ms        = 0;															  	/*毫秒计数*/
uint32_t	dhcp_time = 0;															  	/*DHCP运行计数*/
vu8	    ntptimer  = 0;															  	/*NPT秒计数*/

/**
*@brief		配置W5500的IP地址
*@param		无
*@return	无
*/
void set_w5500_ip(void)
{	
		
   /*复制定义的配置信息到配置结构体*/
	memcpy(ConfigMsg.mac, mac, 6);
	memcpy(ConfigMsg.lip,local_ip,4);
	memcpy(ConfigMsg.sub,subnet,4);
	memcpy(ConfigMsg.gw,gateway,4);
	memcpy(ConfigMsg.dns,dns_server,4);
//	if(ip_from==IP_FROM_DEFINE)	
//		printf(" 使用定义的IP信息配置W5500\r\n");
	
//	/*使用EEPROM存储的IP参数*/	
//	if(ip_from==IP_FROM_EEPROM)
//	{
//    
//		/*从EEPROM中读取IP配置信息*/
//		read_config_from_eeprom();		
//		
//		/*如果读取EEPROM中MAC信息,如果已配置，则可使用*/		
//		if( *(EEPROM_MSG.mac)==0x00&& *(EEPROM_MSG.mac+1)==0x08&&*(EEPROM_MSG.mac+2)==0xdc)		
//		{
//			printf(" IP from EEPROM\r\n");
//			/*复制EEPROM配置信息到配置的结构体变量*/
//			memcpy(ConfigMsg.lip,EEPROM_MSG.lip, 4);				
//			memcpy(ConfigMsg.sub,EEPROM_MSG.sub, 4);
//			memcpy(ConfigMsg.gw, EEPROM_MSG.gw, 4);
//		}
//		else
//		{
//			printf(" EEPROM未配置,使用定义的IP信息配置W5500,并写入EEPROM\r\n");
//			write_config_to_eeprom();	/*使用默认的IP信息，并初始化EEPROM中数据*/
//		}			
//	}

	/*使用DHCP获取IP参数，需调用DHCP子函数*/		
//	if(ip_from==IP_FROM_DHCP)								
//	{
//		/*复制DHCP获取的配置信息到配置结构体*/
//		if(dhcp_ok==1)
//		{
//			printf(" IP from DHCP\r\n");		 
//			memcpy(ConfigMsg.lip,DHCP_GET.lip, 4);
//			memcpy(ConfigMsg.sub,DHCP_GET.sub, 4);
//			memcpy(ConfigMsg.gw,DHCP_GET.gw, 4);
//			memcpy(ConfigMsg.dns,DHCP_GET.dns,4);
//		}
//		else
//		{
//			printf(" DHCP子程序未运行,或者不成功\r\n");
//			printf(" 使用定义的IP信息配置W5500\r\n");
//		}
//	}
		
	/*以下配置信息，根据需要选用*/	
	ConfigMsg.sw_ver[0]=FW_VER_HIGH;
	ConfigMsg.sw_ver[1]=FW_VER_LOW;	

	/*将IP配置信息写入W5500相应寄存器*/	
	setSUBR(ConfigMsg.sub);
	setGAR(ConfigMsg.gw);
	setSIPR(ConfigMsg.lip);
	W5500RevData = IINCHIP_READ(0x003900);
	getSIPR (local_ip);			
//	printf(" W5500 IP地址   : %d.%d.%d.%d\r\n", local_ip[0],local_ip[1],local_ip[2],local_ip[3]);
	getSUBR(subnet);
//	printf(" W5500 子网掩码 : %d.%d.%d.%d\r\n", subnet[0],subnet[1],subnet[2],subnet[3]);
	getGAR(gateway);
//	printf(" W5500 网关     : %d.%d.%d.%d\r\n", gateway[0],gateway[1],gateway[2],gateway[3]);
}


void HW_set_w5500_ip(uint8_t helperID)
{	
	static uint8_t  tmp_remote_ip[4]={192,168,1,123};
	tmp_remote_ip[3] = helperID;
	memcpy(ConfigMsg.mac, mac, 6);
	memcpy(ConfigMsg.lip,tmp_remote_ip,4);
	memcpy(ConfigMsg.sub,subnet,4);
	memcpy(ConfigMsg.gw,gateway,4);
	memcpy(ConfigMsg.dns,dns_server,4);

		
	/*以下配置信息，根据需要选用*/	
	ConfigMsg.sw_ver[0]=FW_VER_HIGH;
	ConfigMsg.sw_ver[1]=FW_VER_LOW;	

	/*将IP配置信息写入W5500相应寄存器*/	
	setSUBR(ConfigMsg.sub);
	setGAR(ConfigMsg.gw);
	setSIPR(ConfigMsg.lip);
	W5500RevData = IINCHIP_READ(0x003900);
	getSIPR (tmp_remote_ip);			
//	printf(" W5500 IP地址   : %d.%d.%d.%d\r\n", local_ip[0],local_ip[1],local_ip[2],local_ip[3]);
	getSUBR(subnet);
//	printf(" W5500 子网掩码 : %d.%d.%d.%d\r\n", subnet[0],subnet[1],subnet[2],subnet[3]);
	getGAR(gateway);
//	printf(" W5500 网关     : %d.%d.%d.%d\r\n", gateway[0],gateway[1],gateway[2],gateway[3]);
}


/**
*@brief		配置W5500的MAC地址
*@param		无
*@return	无
*/
void set_w5500_mac(void)
{
	memcpy(ConfigMsg.mac, mac, 6);
	setSHAR(ConfigMsg.mac);	/**/
	memcpy(DHCP_GET.mac, mac, 6);
}

/**
*@brief		配置W5500的GPIO接口
*@param		无
*@return	无
*/
void gpio_for_w5500_config(void)
{
  W5500_SPI_Init();
}

/**
*@brief		W5500片选信号设置函数
*@param		val: 为“0”表示片选端口为低，为“1”表示片选端口为高
*@return	无
*/
void wiz_cs(uint8_t val)
{
	if (val == LOW) 
	{
	  CLEAR_BIT(WIZ_SPIx_SCS_PORT->PDOR, WIZ_SPIx_SCS); 
	}
	else if (val == HIGH)
	{
	  SET_BIT(WIZ_SPIx_SCS_PORT->PDOR, WIZ_SPIx_SCS); 
	}
}

/**
*@brief		设置W5500的片选端口SCSn为低
*@param		无
*@return	无
*/
void iinchip_csoff(void)
{
	wiz_cs(LOW);
}

/**
*@brief		设置W5500的片选端口SCSn为高
*@param		无
*@return	无
*/
void iinchip_cson(void)
{	
   wiz_cs(HIGH);
}

//软件SPI
void W5500_reset_gpio_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_14;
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
	SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_14);
	
}

/**
*@brief		W5500复位设置函数
*@param		无
*@return	无
*/
void reset_w5500(void)
{
	CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_4); 
	delay_time(3000);  //2us
	SET_BIT(GPIOF->PDOR, LL_GPIO_PIN_4);
	delay_time(6950);//1600ms
}

uint8_t SPI_SendByte(uint8_t byte)
{
	W5500_SPI_RW_Byte(byte);
}

void SPI_Send3Byte(uint32_t addr)
{
	W5500_SPI_RW_3Byte(addr);
}

/**
*@brief		STM32 SPI1读写8位数据
*@param		dat：写入的8位数据
*@return	无
*/
uint8_t  IINCHIP_SpiSendData(uint8_t dat)
{
   return(SPI_SendByte(dat));
}

uint8_t  IINCHIP_SpiSend3Data(uint32_t addr)
{
   SPI_Send3Byte(addr);
}

/**
*@brief		写入一个8位数据到W5500
*@param		addrbsb: 写入数据的地址
*@param   data：写入的8位数据
*@return	无
*/
void IINCHIP_WRITE( uint32_t addrbsb,  uint8_t data)
{
//   iinchip_csoff();                              		
//   IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);	
//   IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
//   IINCHIP_SpiSendData( (addrbsb & 0x000000F8) + 4);  
//   IINCHIP_SpiSendData(data);                   
//   iinchip_cson();       


	if(1)
	{
//	if(data_one_flag)
//	{
	WRITE_REG(SPIx->SPCR3, 0x0001);
	LL_SPI_SetBit(SPIx, 0xF00);
	
   iinchip_csoff();                               
//   IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);
//   IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
//   IINCHIP_SpiSendData( (addrbsb & 0x000000F8) + 4); 
   IINCHIP_SpiSend3Data( (((addrbsb & 0x00FFFFF8) + 4 )<<8) |data); 
  // data_one_flag=0;
//	} 
	
	
	//IINCHIP_SpiSend3Data(data);
	
	
	delay_time(120);
	
	
//	
//	for(idx = 0; idx < len; idx++)
//   {
//     IINCHIP_SpiSendData(buf[idx]);
//   }
   iinchip_cson();   
   
   WRITE_REG(SPIx->SPCR3, 0x000);
   LL_SPI_ResetBit(SPIx, 0xF00);
   }


	
}

/**
*@brief		从W5500读出一个8位数据
*@param		addrbsb: 写入数据的地址
*@param   data：从写入的地址处读取到的8位数据
*@return	无
*/
uint8_t IINCHIP_READ(uint32_t addrbsb)
{
   uint8_t data = 0;
   iinchip_csoff();                            
   IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);
   IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
   IINCHIP_SpiSendData( (addrbsb & 0x000000F8))    ;
   data = IINCHIP_SpiSendData(0x00);            
   iinchip_cson();                               
   return data;    
}

/**
*@brief		向W5500写入len字节数据
*@param		addrbsb: 写入数据的地址
*@param   buf：写入字符串
*@param   len：字符串长度
*@return	len：返回字符串长度
*/
uint16_t wiz_write_buf(uint32_t addrbsb,uint8_t* buf,uint16_t len)
{
   uint16_t idx = 0;

   iinchip_csoff();                               
   IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);
   IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
   IINCHIP_SpiSendData( (addrbsb & 0x000000F8) + 4); 

	for(idx = 0; idx < len; idx++)
   {
     IINCHIP_SpiSendData(buf[idx]);
   }
   iinchip_cson();                           
   return len;  
}

inline uint32_t reverse32(uint32_t x)
{
	return (x << 24) + ((x & 0xff00) << 8) + ((x & 0xff0000) >> 8) + (x >> 24);
}

uint16_t wiz_write_buf_eth(uint32_t addrbsb,uint8_t* buf,uint16_t len, uint8_t cmd)
{
   uint16_t idx = 0;
	static uint8_t data_one_flag=1;
	addrbsb = (( (addrbsb & 0x00FFFFF8) + 4  ) << 8) | cmd;

//	if(data_one_flag)
//	{
	WRITE_REG(SPIx->SPCR3, 0x0001);
	LL_SPI_SetBit(SPIx, 0xF00);
	
   iinchip_csoff();                               
//   IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);
//   IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
//   IINCHIP_SpiSendData( (addrbsb & 0x000000F8) + 4); 
   IINCHIP_SpiSend3Data( addrbsb ) ; 
  // data_one_flag=0;
//	}
//	
//	buf[0];
//	buf[1];
//	buf[2];
//	buf[3];
	IINCHIP_SpiSend3Data(reverse32(*(uint32_t*)buf));
	
	
	delay_time(120);
	
	
//	
//	for(idx = 0; idx < len; idx++)
//   {
//     IINCHIP_SpiSendData(buf[idx]);
//   }
   iinchip_cson();   
   
//   WRITE_REG(SPIx->SPCR3, 0x000);
//   LL_SPI_ResetBit(SPIx, 0xE00);
   
   return len;  
}

/**
*@brief		从W5500读出len字节数据
*@param		addrbsb: 读取数据的地址
*@param 	buf：存放读取数据
*@param		len：字符串长度
*@return	len：返回字符串长度
*/
uint16_t wiz_read_buf(uint32_t addrbsb, uint8_t* buf,uint16_t len)
{
  uint16_t idx = 0;
  if(len == 0)
  {
//    printf("Unexpected2 length 0\r\n");
  }
  iinchip_csoff();                                
  IINCHIP_SpiSendData( (addrbsb & 0x00FF0000)>>16);
  IINCHIP_SpiSendData( (addrbsb & 0x0000FF00)>> 8);
  IINCHIP_SpiSendData( (addrbsb & 0x000000F8));    
  for(idx = 0; idx < len; idx++)                   
  {
    buf[idx] = IINCHIP_SpiSendData(0x00);
  }
  iinchip_cson();                                  
  return len;
}

///**
//*@brief		写配置信息到EEPROM
//*@param		无
//*@return	无
//*/
//void write_config_to_eeprom(void)
//{
//	uint16_t dAddr=0;
//	ee_WriteBytes(ConfigMsg.mac,dAddr,(uint8_t)EEPROM_MSG_LEN);				
//	delay_ms(10);																							
//}

///**
//*@brief		从EEPROM读配置信息
//*@param		无
//*@return	无
//*/
//void read_config_from_eeprom(void)
//{
//	ee_ReadBytes(EEPROM_MSG.mac,0,EEPROM_MSG_LEN);
//	delay_us(10);
//}

/**
*@brief		STM32定时器2初始化
*@param		无
*@return	无
*/
//void timer2_init(void)
//{
//	TIM2_Configuration();																		/* TIM2 定时配置 */
//	TIM2_NVIC_Configuration();															/* 定时器的中断优先级 */
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2 , ENABLE);		/* TIM2 重新开时钟，开始计时 */
//}

/**
*@brief		dhcp用到的定时器初始化
*@param		无
*@return	无
*/
//void dhcp_timer_init(void)
//{
//  timer2_init();																	
//}

/**
*@brief		ntp用到的定时器初始化
*@param		无
*@return	无
*/
//void ntp_timer_init(void)
//{
//  timer2_init();																	
//}

/**
*@brief		定时器2中断函数
*@param		无
*@return	无
*/
//void timer2_isr(void)
//{
//  ms++;	
//  if(ms>=1000)
//  {  
//    ms=0;
//    dhcp_time++;																					/*DHCP定时加1S*/
//	  #ifndef	__NTP_H__
//	  ntptimer++;																						/*NTP重试时间加1S*/
//	  #endif
//  }

//}
/**
*@brief		STM32系统软复位函数
*@param		无
*@return	无
*/
//void reboot(void)
//{
//  pFunction Jump_To_Application;
//  uint32_t JumpAddress;
//  printf(" 系统重启中……\r\n");
//  JumpAddress = *(vu32*) (0x00000004);
//  Jump_To_Application = (pFunction) JumpAddress;
//  Jump_To_Application();
//}

