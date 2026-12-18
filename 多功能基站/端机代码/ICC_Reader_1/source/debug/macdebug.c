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
#include <mac.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <delay.h>
#include "SEGGER_RTT.h"
#include "SEGGER_RTT_Conf.h"

#include "logConfig.h"

#if MACDBG_VCP==1
#include "usbd_cdc_vcp.h"

#include "usb_bsp.h"
#include "usbd_usr.h"
#include "usbd_cdc_core.h"
#include "usbd_cdc_desc.h"
#include "usbd_cdc_vcp.h"
#else
#include "uart.h"
#endif

/* LOCAL funciton prototypes */
static int macdbg_prser(const char* fmt,...);
static int macdbg_wrser(const char* buff, int num);

#ifndef BOOT_LOADER
static int macdbg_rdser(char* buff, int num);
static int macdbg_toggleled(const char* fmt,...);
static int macdbg_dmphex(const char* buff, int len);
static int macdbg_is_rd_avail(void);
static int macdbg_output_enable(int enable);
static int macdbg_is_output_enable(void);
static int macdbg_rdline_ser(char* linebuff, unsigned int* outlen);
static int macdbg_prompt_hexint_ser(const char* prompt, unsigned int* intbuf);
static int macdbg_prompt_string_ser(const char* prompt,
                                    char* stringbuff, unsigned int* num);
#endif

/* globals for this module */
//static char macdbg_txbuff[256];
static int outputenable = 1; /* output enabled by default */



#ifndef BOOT_LOADER

/* map of led values */
//static unsigned int ledidarr[3] = {CPUIO_LED0, CPUIO_LED1,CPUIO_LED2};
/* define the formatter precision width to use on hex formats for MAC FW */
//static const char *format_x = "%.2X";
//static const char *format_X = "%.8X";
//static const char *format_y = "%.4X";
#else
/* define the formatter precision width to use on hex formats BootLoader
   FW.  Since we use TinyPrintf lib in BL, can't specify width flags
*/
static const char *format_x = "%X";
static const char *format_X = "%X";
static const char *format_y = "%X";
#endif // BOOT_LOADER



/*
  macdbg_tx_char_ser

  Description:
  Transmit a *SINGLE CHAR* over the debug serial port
  This function includes processor / serial port specific code

  Returns on Success:
  Nothing

  Returns on Failure:
  Nothing
*/
static inline
void macdbg_tx_char_ser(const char c)
{
#ifdef EN_FM15F366_DBGU
    u8 tmp = c;
	
#if MACDBG_VCP==1
	VCP_SendBytes(&tmp,1);
	DelayMs(2);
#else	
    UART_SendBytes_DMA(UART_DBG,UART_DBG_TX_DMA_CH,&tmp, 1,LL_DMA_IT_DISABLE);
#endif
	 
#endif //EN_FM15F366_DBGU
}

/*
  macdbg_rx_char_ser

  Description:
  Recieve a *SINGLE CHAR* from the debug serial port
  This function includes processor / serial port specific code

  Returns on Success:
  character
*/
static inline
char macdbg_rx_char_ser(void)
{
#ifdef EN_FM15F366_DBGU
    u8 ch[100];
	
#if MACDBG_VCP==1
	while(!VCP_RecvData(ch,1));	
#else
    while(!Uart_Dbg_RecvData(0,ch,1));	//�������ݣ��建��
#endif	
	
    return (char)ch[0];
#endif //EN_FM15F366_DBGU
}

/*
  macdbg_tx_str_ser

  Description:
  Transmit a *NULL TERMINATED* string to the serial port

  Optimization todo - mod this function to use the periph. DMA controller
  instead of char by char - this will reduce wait time for caller

  Returns on Success:
  Nothing

  Returns on Failure:
  Nothing
*/
inline
void macdbg_tx_str_ser(const char* str)
{
#if MACDBG_VCP==1
	VCP_SendBytes((uint8_t*)str, strlen(str));
#else	
    UART_SendBytes_DMA(UART_DBG,UART_DBG_TX_DMA_CH,(uint8_t*)str, strlen(str),LL_DMA_IT_DISABLE);
#endif
}

/*
  dbg_init

  Description:
  Initializes debug facilities - specifically debug serial and LED access

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int dbg_init(struct macops* themacops)
{
    int retval;
    retval = 0;

    /* ����ͨ��0����������*/
    SEGGER_RTT_ConfigUpBuffer( 0, "RTTUP", NULL, 0, SEGGER_RTT_MODE_NO_BLOCK_SKIP );
    /* ����ͨ��0����������*/
    SEGGER_RTT_ConfigDownBuffer( 0, "RTTDOWN", NULL, 0, SEGGER_RTT_MODE_NO_BLOCK_SKIP );
    SEGGER_RTT_SetTerminal( 0 );
    /*setup the debug operations struct in themacops
      Note that these are always set even if debug serial is disabled - because
      code could still have calls to these functions */
    themacops->dbg.pr_ser = macdbg_prser;
    themacops->dbg.wr_ser = macdbg_wrser;

#ifndef BOOT_LOADER
    themacops->dbg.rd_ser = macdbg_rdser;
    themacops->dbg.tog_led = macdbg_toggleled;
    themacops->dbg.dmphex = macdbg_dmphex;
    themacops->dbg.is_rd_avail = macdbg_is_rd_avail;
    themacops->dbg.output_enable = macdbg_output_enable;
    themacops->dbg.is_output_enable = macdbg_is_output_enable;
    themacops->dbg.rdline_ser = macdbg_rdline_ser;
    themacops->dbg.prompt_hexint_ser = macdbg_prompt_hexint_ser;
    themacops->dbg.prompt_string_ser = macdbg_prompt_string_ser;
#endif
    themacops->dbg.dbgShellActive = 0;

#if MACDBG_VCP!=1
    /* AFH实验日志通过UART2输出到USB转TTL，串口参数115200-8-N-1。 */
    UART_DMA_COMM_Init(UART_DBG, 115200,
                       LL_UART_STOPSEL_1BIT, LL_UART_PDSEL_N_8);
#endif
		
#ifdef EN_MACDBGSER
    #if MACDBG_VCP==1
		USBD_Init(&USB_OTG_dev,
						USB_OTG_FS_CORE_ID,
						&USR_CDC_desc,
						&USBD_CDC_cb,
						&USR_cb);
		#else	
    /* intialize the DEBUG serial port*/
    //UART_DMA_COMM_Init(UART_DBG,1000000,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8);
		#endif
#endif //EN_MACDBGSER

    return retval;
}


/*
  macdbg_prser

  Description:
  This function prints formatted ASCII string to the debug serial port.

  The following formatters are currently supported:
  %d, %x, %s, %c

  MAX chars for each %s is 256 !!!

  Note: if you want string output, include the string text to be output
  in the format string. Example:
  macdbg_printser("string text + interger %d\r\n", 5);


  Note that many mac modules will access this function indirectly
  via the macops->dbgops.pr_ser function pointer!

  Returns on Success:
  0
  Returns on Failure:
  -1 and macerrno set appropriately
*/

static int macdbg_prser(const char* fmt, ...)
{
    int retval = 0;

#ifdef EN_MACDBGSER

    /* check output enable state */
    if(!outputenable)
    {
        goto done_exit;
    }

#ifndef EN_FM15F366_DBGU
#warning EN_MACDBGSER enabled but no CPU debug serial port enabled - look at macfeat.h
#endif //EN_FM15F366_DBGU
//    va_list arglist;
//    int idx;
//    char ch0, ch1;
//    //char * strarg;
//    int intarg;
//    int fnd;
//    char* stringarg;
//    char chararg;

//    retval = 0;
//    idx = 0;
//    intarg = 0;
//    stringarg = 0;
//    fnd = 0;
//    ch0 = 0;
//    ch1 = 0;
//    va_start(arglist, fmt);

//    /* now, look through our formatting string */
//    ch0 = *(fmt + idx);
//    while( ch0 != 0x00)
//    {
//        fnd = 0;
//        switch(ch0)
//        {
//        case '%':
//            /* now, look at the next char, if it's a valid
//               formatting char, then we get the arg and output
//               correct data, otherwise we just output a "%" char*/
//            ch1 = *(fmt + idx + 1);
//            switch(ch1)
//            {
//            /* %d == decimal integer */
//            case 'd':
//                fnd = 1;
//                intarg = va_arg(arglist, int);
//                sprintf(macdbg_txbuff, "%d", intarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            /* %u == unsigned decimal integer */
//            case 'u':
//                fnd = 1;
//                intarg = va_arg(arglist, int);
//                sprintf(macdbg_txbuff, "%u", intarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            /* %x == hex integer */
//            case 'x':
//                fnd = 1;
//                intarg = va_arg(arglist, int);
//                sprintf(macdbg_txbuff, format_x, intarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            /* %X == hex integer left padded with 0s to 32bits*/
//            case 'X':
//                fnd = 1;
//                intarg = va_arg(arglist, int);
//                sprintf(macdbg_txbuff, format_X, intarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            case 'y':
//                fnd = 1;
//                intarg = va_arg(arglist, int);
//                sprintf(macdbg_txbuff, format_y, intarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            case 's':
//                fnd = 1;
//                stringarg = va_arg(arglist, char*);
//                sprintf(macdbg_txbuff, "%s", stringarg);
//                macdbg_tx_str_ser(macdbg_txbuff);
//                break;

//            case 'c':
//                fnd = 1;
//                //chararg = va_arg(arglist, char);
//                chararg = va_arg(arglist, int);
//                /* this lines isn't needed */
//                //sprintf(macdbg_txbuff, "%c", chararg);
//                macdbg_tx_char_ser(chararg);
//                break;

//            case ' ':
//            default:
//                /* just print a % character */
//                macdbg_tx_char_ser(ch0);
//                break;
//            }
//            break;

//        default:
//            /* regular character to output */
//            macdbg_tx_char_ser(ch0);
//            break;
//        }
//        /* increment index */
//        idx += fnd == 0 ? 1 : 2;
//        ch0 = *(fmt + idx);
//    }
//    va_end(arglist);
    int		r;
    va_list ParamList;
    va_start( ParamList, fmt );
    r = SEGGER_RTT_vprintf( 0, fmt, &ParamList );
    va_end( ParamList );
    return (r);


done_exit:
#endif //EN_MACDBGSER
    return retval;
}


/*
  macdbg_wrser

  Description:
  This function writes 'num' bytes from the caller supplied buffer
  to the serial port

  Note that mac modules will access this function indirectly
  via the macops->dbgops.wr_ser function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int macdbg_wrser(const char* buff, int num)
{
    int retval = 0;

#ifdef EN_MACDBGSER
    /* check output enable state */
    if(!outputenable)
    {
        goto done_exit;
    }
	
#if MACDBG_VCP==1
	VCP_SendBytes((u8*)buff,num);
#else	
    //UART_SendBytes_DMA(UART_DBG,UART_DBG_TX_DMA_CH,(u8*)buff,num,LL_DMA_IT_DISABLE);
#endif
	


done_exit:
#endif //EN_MACDBGSER	
    return retval;
}

#ifndef BOOT_LOADER
/*
  macdbg_rdser

  Description:
  This function reads 'num' bytes from the serial port into
  the caller supplied buffer.

  Note - no error checking is done in this funtion and no timeout
  is currently implemented

  Note that many mac modules will access this function indirectly
  via the macops->dbgops.rd_ser function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int macdbg_rdser(char* buff, int num)
{
    int retval = 0;
#ifdef EN_MACDBGSER	
    int rxcnt = 0;

    for(rxcnt = 0; rxcnt < num; rxcnt++)
    {
        *(buff+rxcnt) = macdbg_rx_char_ser();
    }
#endif //EN_MACDBGSER
    return retval;
}

/*
  macdbg_is_rd_avail

  Description:
  This function simply checks to see if a byte has been recieved
  and is available in the underlying RHR

  Note that mac modules will access this function indirectly
  via the macops->dbgops.is_rd_avail function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int macdbg_is_rd_avail(void)
{
#ifdef EN_FM15F366_DBGU

#if MACDBG_VCP==1
	if(VCP_RecvData(NULL,0))	
#else	
    if(Uart_Dbg_RecvData(0,NULL,0)>0)
#endif	
	
#endif //EN_FM15F366_DBGU
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/*
  macdbg_output_enable

  Description:
  Enable  / disable serial port output
  enable = 1 to enable
  enable = 0 to disable

  Returns always:
  0
*/
static int macdbg_output_enable(int enable)
{
    outputenable = enable;
    return 0;
}

/*
  macdbg_is_output_enable

  Description:
  Returns the current serial output enable / disable state
  Returns:
  1 = output is enabled
  0 = output is disabled
*/
static int macdbg_is_output_enable(void)
{
    return outputenable;
}

/*
  macdbg_dmphex

  Description:
  This function outputs the callers buffer in ASCII + HEX format to
  the serial port.

  Note that many mac modules will access this function indirectly
  via the macops->dbgops.dmphex function pointer!

  Returns on Success:
  0
  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int macdbg_dmphex(const char* buff, int len)
{
    int retval = 0;
#ifdef EN_MACDBGSER
    int x, y, tot, lineoff;
    const char* curr;

    /* check output enable state */
    if(!outputenable)
    {
        goto done_exit;
    }

    lineoff = 0;
    curr = buff;
    tot = 0;
    for(x = 0; (x+16) < len;)
    {
        macdbg_prser("%d\t", lineoff);
        for(y = 0; y < 16; y++)
        {
            macdbg_prser("%x", (unsigned char)*(curr + y));
        }
        macdbg_prser(" ");
        for(y = 0; y < 16; y++)
        {
            char c;
            c = *(curr + y);
            if(c >31 && c < 127)
            {
                macdbg_prser("%c", c);
            }
            else
            {
                macdbg_prser("%c", '.');
            }
            tot++;
        }
        curr += 16;
        x += 16;
        lineoff+=16;
        macdbg_prser("\r\n");
    }

    /* do last line*/
    if(tot < len)
    {
        curr = (buff + tot);
        macdbg_prser("%d\t", lineoff);
        for(y = 0; y < (len - tot); y++)
        {
            macdbg_prser("%x", (unsigned int)*(curr + y));
        }
        /* padding with spaces*/
        if((len - tot) < 16)
        {
            for(y = 0; y < (32 - ((len - tot)*2)); y++)
            {
                macdbg_prser(" ");
            }
        }
        macdbg_prser(" ");
        for(y = 0; y < (len - tot); y++)
        {
            char c;
            c = *(curr + y);
            if(c >31 && c < 127)
            {
                macdbg_prser("%c", c);
            }
            else
            {
                macdbg_prser("%c", '.');
            }
        }
    }
    macdbg_prser("\r\n");

done_exit:
#endif //EN_MACDBGSER
    return retval;
}

/*
  macdbg_toggleled

  Description:
  This function toggles the LEDs specified in the formatting
  using %<n> where <n> is the led number to toggle, and the arg value
  is an unsigned int with 0 indicating the LED should be turned off,
  and >0 indicating the LED should be turned on.

  Note that many mac modules will access this function indirectly
  via the macops->dbgops.tog_led function pointer!

  Returns on Success:
  0
  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int macdbg_toggleled(const char* fmt, ...)
{
    int retval = 0;
#ifdef EN_FM15F366
    va_list arglist;
    int idx;
    char ch0, ch1;
    int ledval;
    int fnd;

    idx = 0;
    ledval = 0;
    fnd = 0;
    ch0 = 0;
    ch1 = 0;
    va_start(arglist, fmt);

    /* now, look through our formatting string */
    ch0 = *(fmt + idx);
    while( ch0 != 0x00)
    {
        fnd = 0;
        switch(ch0)
        {
        case '%':
            /* now, look at the next char, if it's a valid
               formatting char, then we get the arg and output
               correct data, otherwise we just output a "%" char*/
            ch1 = *(fmt + idx + 1);

            /* 0-2 are valid LEDs*/
            if(ch1 >= 0x30 && ch1 <= 0x32)
            {
                fnd = 1;
                ledval = va_arg(arglist, int);
                if(ledval)
                {
                    if((ch1-0x30)== 0)
                    {
                        //LL_GPIO_SetOutputPin(GPIOD,ledidarr[(ch1-0x30)]);;
                    }
                    else
                    {
                        //LL_GPIO_SetOutputPin(GPIOB,ledidarr[(ch1-0x30)]);
                    }
                }
                else
                {
                    if((ch1-0x30)== 0)
                    {
                        //LL_GPIO_ResetOutputPin(GPIOD,ledidarr[(ch1-0x30)]);
                    }
                    else
                    {
                        //LL_GPIO_ResetOutputPin(GPIOB,ledidarr[(ch1-0x30)]);
                    }
                }
            }
            break;

        default:
            /* we ignore non-format chars */
            break;
        }
        /* increment index */
        idx += fnd == 0 ? 1 : 2;
        ch0 = *(fmt + idx);
    }
    va_end(arglist);

#endif //EN_FM15F366
    return retval;
}

/*
   macdbg_rdline_ser

  Description:
  reads a single line of input from the user on the debug serial port
  until a CR (0x0D) character is detected. the CR is NOT included in the line
  returned to the caller.
  Line returned to caller IS null terminated.

  NOTE: this blocks forever until a CR (0x0D) is read

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
static int macdbg_rdline_ser(char* linebuff, unsigned int* outlen)
{
    int retval = 0;
    char userIn[2];
    unsigned int chcnt, max;

    userIn[0] = '\0';
    userIn[1] = '\0';
    chcnt = 0;
    max = *outlen;
    max -= 1; /* for NULL */

    while(1)
    {
        /* parse input, character by character
        waiting for a carriage return, no timeout */
        userIn[0] = macdbg_rx_char_ser();

        if(userIn[0] == 0x0D)
        {
            /* print what the user typed */
            macdbg_tx_char_ser(userIn[0]);

            /* we got a carriage return, set the outlen value and return*/
            *outlen = chcnt;
            /* set NULL */
            *(linebuff+chcnt) = 0x0;
            break; /* get out of while(1) and return */
        }
        /* handle backspace as backspace + delete */
        else if(userIn[0] == 0x08 || userIn[0] == 0x10)
        {
            /* we only need to do this logic if there
            has already been something typed ..we don't
            want to delete the command prompt! */
            if(chcnt > 0)
            {
                /* print backspace*/
                userIn[0] = 0x08;
                macdbg_tx_char_ser(userIn[0]);
                /* print space*/
                userIn[0] = 0x20;
                macdbg_tx_char_ser(userIn[0]);
                /* print backspace*/
                userIn[0] = 0x08;
                macdbg_tx_char_ser(userIn[0]);
                userIn[0] = 0x0;

                /* for backspace and delete keystrokes decrement the
                character counter and delete the prev char */
                chcnt--;
                *(linebuff + chcnt) = 0x0;
            }
        }
        else
        {
            /* first, check to see if we're over the caller's limit*/
            if(chcnt >= max )
            {
                macdbg_prser("%s: max line input length (%d) reached without"
                             " <CR>, try again!\r\n", __FUNCTION__,max);
                chcnt = 0;

                /* clear the buffer */
                memset(linebuff, '\0', max);
            }
            else
            {
                /* print what the user typed */
                macdbg_tx_char_ser(userIn[0]);

                /* filter out any undesired chars here */
                if(userIn[0] == 0x0A)
                {
                    /* nothing really to do with these filtered out chars*/
                }
                else
                {
                    /* we got a valid char - copy line buffer */
                    *(linebuff + chcnt) = userIn[0];
                    /* increment counter for next char and continue */
                    chcnt++;
                }
            }
        }
    } /* while(1)*/

    return retval;
}

/*
  macdbg_prompt_hexint_ser

  Description:
  Prompt the user for a 32bit hexadecimal integer on the debug serial
  port - useful for shells / user input (duh)

  Returns on Success:
  0 - successfully recieved and converted user input.
  1 - user aborted with Q key

  Returns on Failure:
  -1
*/
static int macdbg_prompt_hexint_ser(const char* prompt, unsigned int* intbuf)
{
    int retval = 0;
    unsigned int x;
    char ascbuff[8];
    char userIn[2];

    userIn[0] = ' ';
    userIn[1] = '\0';

start_getinput:
    /* ask for input */
    macdbg_prser("%s\r\n", prompt);
    macdbg_prser("32 hex format NNNNNNNN, q to abort->", prompt);

    for(x = 0; x < 8; x++)
    {
        userIn[0] = macdbg_rx_char_ser();

        /* print back what was typed */
        macdbg_tx_char_ser(userIn[0]);

        if(userIn[0] == 'q' || userIn[0] == 'Q')
        {
            /* set the shell abort operation flag */
            retval = 1;

            /* break from loop,  getting more input */
            goto done_exit;
        }

        ascbuff[x] = userIn[0];

        if((ascbuff[x] >= 0x30) && (ascbuff[x] <= 0x39))
        {
            ascbuff[x] = (ascbuff[x] - 0x30);
        }
        else if((ascbuff[x] >= 0x41) && (ascbuff[x] <=0x46) )
        {
            ascbuff[x] = (ascbuff[x] - 0x41 + 0xA);
        }
        else if((ascbuff[x] >= 0x61) && (ascbuff[x] <= 0x66))
        {
            ascbuff[x] = (ascbuff[x] - 0x61 + 0xA);
        }
        else
        {
            macdbg_prser("\r\ndetected non-hex input, try again please.\r\n");
            goto start_getinput;
        }
    }

    /* convert user input to integer */
    *intbuf  = (ascbuff[0] << 28);
    *intbuf |= (ascbuff[1] << 24);
    *intbuf |= (ascbuff[2] << 20);
    *intbuf |= (ascbuff[3] << 16);
    *intbuf |= (ascbuff[4] << 12);
    *intbuf |= (ascbuff[5] << 8);
    *intbuf |= (ascbuff[6] << 4);
    *intbuf |= (ascbuff[7]);

done_exit:
    /* new line so screen doesn't get goofed up */
    macdbg_prser("\r\n");
    return retval;
}

/*
  macdbg_prompt_hexint_ser

  Description:
  Prompt the user for a string on the debug serial port
  - useful for shells / user input (duh)

  Returns on Success:
  0 - successfully recieved <= stringmax user input.
      On return, the 'num' arg is updated to indicate how many
      characters were actually input by the user

  Returns on Failure:
  -1
*/
static int macdbg_prompt_string_ser(const char* prompt,
                                    char* stringbuff, unsigned int* num)
{
    int retval = 0;

    /* output the prompt text */
    macdbg_prser("%s\r\n->", prompt);
    retval = macdbg_rdline_ser(stringbuff, num);
    /* output CRLF so screen doesn't goof */
    macdbg_prser("\r\n");

    return retval;
}


/*
  dbg_init_oem
  Initialization done one the oem module is available
*/
int dbg_init_oem(struct macops* themacops)
{
//  AT91PS_PIO pPIOA  = AT91C_BASE_PIOA;
    int retval = 0;
    if(themacops->oemcfg.local_read(OEMCFGADDR_LED_BEEP_AVAIL,
                                    &themacops->dbg.oem_led_avail) != 0)
    {
        retval = -1;
        goto done_exit;
    }

    /* configure pins for LED output:
       controlled by PIOA unit (PER),
       internal pull up disabled (PUDR),
       in output mode (OER),
       input glitch filter enabled (IFER)
       - ONLY TOUCHED IF OEM INDICATES PIN IS ENABLED*/
#ifdef EN_FM15F366
    if(OEMCFG_IS_LED_AVAIL(themacops->dbg.oem_led_avail, 0))
    {

    }

    if(OEMCFG_IS_LED_AVAIL(themacops->dbg.oem_led_avail, 1))
    {

    }

    if(OEMCFG_IS_LED_AVAIL(themacops->dbg.oem_led_avail, 2))
    {

    }


#endif //EN_FM15F366

done_exit:
    return retval;
}

int SEGGER_RTT_printf0(const char * sFormat, ... )
{
    int		r;
#ifdef EN_MACDBGSER	
    va_list ParamList;

    va_start( ParamList, sFormat );
    r = SEGGER_RTT_vprintf( 0, sFormat, &ParamList );
    va_end( ParamList );
#endif	
    return (r);
}
#endif // BOOT_LOADER
