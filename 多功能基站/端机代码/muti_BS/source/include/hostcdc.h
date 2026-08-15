/**
************************************* Copyright ****************************** 
* (C) Copyright 2022,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : hostcdc.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2022-11-02         
* Description:    
*******************************************************************************/


#ifndef __HOSTCDC_H_
#define __HOSTCDC_H_


/*
  hostcdc_state struct
  container for low level uart state
*/
#define UARTSTATE_DISCONN        0
#define UARTSTATE_LINK_SUSPENDED 1
#define UARTSTATE_LINK_RUNNING   2

struct hostcdc_state
{
    unsigned int state;
};

/* external hostcdc functions */
extern int  hostcdc_init           (struct macops* themacops, unsigned int baud_rate);
extern void hostcdc_cleanup        (void);
extern int  hostcdc_comm_detected  (void);
extern void hostcdc_lowlevel_init  (struct macops* themacops, unsigned int baud_rate);
extern int  hostcdc_tx             (unsigned char* buff, unsigned int* bufflen);


extern void CDC_Rx_Data_Handler(unsigned char* buff, unsigned int bufflen);


/*hostuart中已经声明
#define UARTRXMAX (512)//1024
#define UARTTXMAX (512)//1024

// Operation defaults to 115,200 baud.
#define DEFAULT_BAUD_RATE   115200
#define OVERSAMPLE_RX_16    0
#define OVERSAMPLE_RX_8     1

#define TX_BUFFER_LENGTH    512//1024//128      // Must be a multiple of 8-bits!		128
#define TX_BUFFER_COUNT     4             // Should be >= 2.
#define RX_BUFFER_LENGTH    UARTRXMAX     // Must be a multiple of 8-bits!

#define SERIAL_RESPONSE_LEN 255           // Actual Length is maximum 40*4, 
                                          // however user can input up to 0xFF
*/

#endif


