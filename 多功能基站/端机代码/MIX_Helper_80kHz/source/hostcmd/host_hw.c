#include "host_hw.h"
#include <mac.h>
/*********************************************************************************************************
** ????: ApMagic_Resp
** ????: ????
** ????: u8 *data, u16 len
** ????: ?
** ???:   ?
*********************************************************************************************************/
void ApMagic_Resp(void)
{
	static   unsigned short ap_rec_info[38];
	static unsigned int  ap_rec_info_len = 75;
	static unsigned char USB_uart_data[80];
	static unsigned short hw_data_crc16=0;	

	unsigned short i_ap;

	//Magic	
	ap_rec_info[0]=0x5748;  
	ap_rec_info[1]=0x7265;
	//Seq
	ap_rec_info[2]=0x0020;
	//OP
	ap_rec_info[3]=0x0100;	
	//TYPE
	ap_rec_info[4]=0x0210;	
	//Length
	ap_rec_info[5]=0x3D00;	
						

	for(i_ap=0;i_ap<31;i_ap++)
	{
		ap_rec_info[i_ap+6]=i_ap;
	}

	hw_data_crc16=hwcrc16(ap_rec_info,73);

	ap_rec_info[36]=((hw_data_crc16) & 0xFF00) | (ap_rec_info[36] & 0x00FF);
	ap_rec_info[37]=((hw_data_crc16) & 0x00FF);		

	memcpy(USB_uart_data,ap_rec_info,ap_rec_info_len);
	hostuart_tx(USB_uart_data, &ap_rec_info_len);			
		
}


void ApMagic_data(unsigned char HelperID,unsigned char status)
{
	static   unsigned short ap_rec_info[38];
	static unsigned int  ap_rec_info_len = 75;
	static unsigned char USB_uart_data[80];
	static unsigned short hw_data_crc16=0;	

	unsigned short i_ap;

	//Magic	
	ap_rec_info[0]=0x5748;  
	ap_rec_info[1]=0x7265;
	//Seq
	ap_rec_info[2]=0x0020;
	//OP
	ap_rec_info[3]=0x0200;	
	//TYPE
	ap_rec_info[4]=0x0080;	
	//Length
	ap_rec_info[5]=0x3D00;	
						
	ap_rec_info[6] = RECEIVERID<<8; //0xA100;
	ap_rec_info[7]=HelperID | status<<8;

	for(i_ap=0;i_ap<29;i_ap++)
	{
		ap_rec_info[i_ap+8]=0xCE;
	}

	hw_data_crc16=hwcrc16(ap_rec_info,73);

	ap_rec_info[36]=((hw_data_crc16) & 0xFF00) | (ap_rec_info[36] & 0x00FF);
	ap_rec_info[37]=((hw_data_crc16) & 0x00FF);		

	memcpy(USB_uart_data,ap_rec_info,ap_rec_info_len);
	hostuart_tx(USB_uart_data, &ap_rec_info_len);			
            
}

void delay_time(uint32_t n)
{

    while(n--);
	
		__NOP();
		__NOP();
		__NOP();
		__NOP();
}

void delay_time_1nop(uint32_t n)
{
	
    while(n--);

}
