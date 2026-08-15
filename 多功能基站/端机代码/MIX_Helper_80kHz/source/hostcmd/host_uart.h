/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_uart.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-04-27
* Description:
*******************************************************************************/


#ifndef __HOST_UART_H_
#define __HOST_UART_H_


#define UARTRXMAX 			RX_BUFFER_LENGTH
#define UARTTXMAX 			TX_BUFFER_LENGTH

#define DEFAULT_BAUD_RATE   115200
#define DEFAULT_PARITY   	LL_UART_PDSEL_N_8
#define DEFAULT_STOPBIT   	LL_UART_STOPSEL_1BIT

extern int hostuart_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);
extern void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);

extern int hostuart_tx(unsigned char* buff, unsigned int* bufflen);
extern int hostuart_comm_detected (void);





#endif







