/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_usb.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-07-19
* Description:
*******************************************************************************/


#ifndef __HOST_USB_H_
#define __HOST_USB_H_


#define USBRXMAX 			RX_BUFFER_LENGTH
#define USBTXMAX 			TX_BUFFER_LENGTH


extern int hostusb_init(struct macops* themacops);
extern void hostusb_lowlevel_init(struct macops* themacops);

extern int hostusb_tx(unsigned char* buff, unsigned int* bufflen);
extern int hostusb_comm_detected (void);


#endif




