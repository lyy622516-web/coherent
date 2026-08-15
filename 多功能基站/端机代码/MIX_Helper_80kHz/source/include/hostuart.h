/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/
#ifndef __HOSTUART_H__
#define __HOSTUART_H__

#include <mac.h>

/*
  hostuart_state struct
  container for low level uart state
*/
#define UARTSTATE_DISCONN        0
#define UARTSTATE_LINK_SUSPENDED 1
#define UARTSTATE_LINK_RUNNING   2

/* usbsetup
  container for a USB SETUP packet */
struct usbsetup
{
  unsigned char bmRequestType;
  unsigned char bRequest;
  unsigned short wValue;
  unsigned short wIndex;
  unsigned short wLength;
};

struct hostuart_state
{
    unsigned int state;
};

/* external hostuart functions */
extern int  hostuart_init           (struct macops* themacops, unsigned int baud_rate);
extern void hostuart_cleanup        (void);
extern int  hostuart_comm_detected  (void);
extern void hostuart_lowlevel_init  (struct macops* themacops, unsigned int baud_rate);
extern int  hostuart_tx             (unsigned char* buff, unsigned int* bufflen);
void extern_hostuart_setABORT(void);
void extern_hostuart_setRESET(void);

#define UARTRXMAX (512)//1024
#define UARTTXMAX (512)//1024

/* Operation defaults to 115,200 baud. */
#define DEFAULT_BAUD_RATE   115200
#define OVERSAMPLE_RX_16    0
#define OVERSAMPLE_RX_8     1

#define TX_BUFFER_LENGTH    512//1024//128      // Must be a multiple of 8-bits!		128
#define TX_BUFFER_COUNT     4             // Should be >= 2.
#define RX_BUFFER_LENGTH    UARTRXMAX     // Must be a multiple of 8-bits!

#define SERIAL_RESPONSE_LEN 255           // Actual Length is maximum 40*4, 
                                          // however user can input up to 0xFF

#endif
