/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_uart.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-04-27
* Description:
*******************************************************************************/

#include <mac.h>

#include "usb_bsp.h"
#include "usbd_usr.h"
#include "usbd_cdc_core.h"
#include "usbd_cdc_desc.h"
#include "usbd_cdc_vcp.h"


__ALIGN_BEGIN USB_OTG_CORE_HANDLE USB_OTG_dev __ALIGN_END;


static unsigned int cancelstate;        // Holds the Cancel setting.
static unsigned int abortstate;         // Holds the Abort  setting.

/* low level interface functions */
static int hostusb_linkmgr(void);
static int hostusb_flush(void);
void hostusb_lowlevel_init(struct macops* themacops);

int hostusb_rx(unsigned char* buff, unsigned int* bufflen);
int hostusb_tx(unsigned char* buff, unsigned int* bufflen);

/* low level interface CANCEL related functions */
static  int hostusb_isCANCEL(void);
static void hostusb_clrCANCEL(void);
static void hostusb_setCANCEL(void);

/* low level interface ABORT related functions */
static int  hostusb_isABORT(void);
static void hostusb_clrABORT(void);
static void hostusb_setABORT(void);


/* flag to let bootloader know if uart communication has been detected */
static int host_comm_detected;

/* local copy of mac operations pointer */
static struct macops* hostusb_macops;

/*
  hostusb_init

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int hostusb_init(struct macops* themacops)
{
    int retval = HOSTIF_IO_OK;

    /* Setup the low level interface pointers for the USART in the MACOPS structure. */
    hostusb_macops = themacops;
    hostusb_macops->hostif.llif.linkmgr    = hostusb_linkmgr;
    hostusb_macops->hostif.llif.rx         = hostusb_rx;
    hostusb_macops->hostif.llif.tx         = hostusb_tx;
    hostusb_macops->hostif.llif.flush      = hostusb_flush;
    hostusb_macops->hostif.llif.isCANCEL   = hostusb_isCANCEL;
    hostusb_macops->hostif.llif.clrCANCEL  = hostusb_clrCANCEL;
    hostusb_macops->hostif.llif.setCANCEL  = hostusb_setCANCEL;
    hostusb_macops->hostif.llif.isABORT    = hostusb_isABORT;
    hostusb_macops->hostif.llif.clrABORT   = hostusb_clrABORT;
    hostusb_macops->hostif.llif.setABORT   = hostusb_setABORT;
    hostusb_macops->hostif.llif.rxmax      = USBRXMAX;
    hostusb_macops->hostif.llif.txmax      = USBTXMAX;

    hostusb_lowlevel_init(hostusb_macops);

    return retval;
}

/*
  hostusb_flush

  Description:
  Flush all remaining tx buffers. Flush all remaining rx data to the bit bucket.

  Returns on success:
  HOSTIF_IO_OK

  Returns otherwise:
  HOSTIF_IO_CRITERR
*/
static int hostusb_flush(void)
{
    return HOSTIF_IO_OK;
}

/* low level interface CANCEL related functions */
static int hostusb_isCANCEL(void)
{
    return cancelstate;
}

static void hostusb_clrCANCEL(void)
{
    cancelstate = 0;
}

static void hostusb_setCANCEL(void)
{
    cancelstate = 1;
}

/* low level interface ABORT related functions */
static int hostusb_isABORT(void)
{
    return abortstate;
}

static void hostusb_clrABORT(void)
{
    abortstate = 0;
}

static void hostusb_setABORT(void)
{
    abortstate = 1;
}

static void InitBuffers(void)
{
}


/*
    hostusb_lowlevel_init

    Description:
    Programs the UART registers

*/
void hostusb_lowlevel_init(struct macops* themacops)
{
    hostusb_macops = themacops;

    InitBuffers();

    USBD_Init(&USB_OTG_dev,
              USB_OTG_FS_CORE_ID,
              &USR_CDC_desc,
              &USBD_CDC_cb,
              &USR_cb);
}

static int32_t hostcdc_rx_ptr=0;
int hostusb_rx(unsigned char* buff, unsigned int* bufflen)
{
    int32_t packet_len;

    hostcmd_idle_process(Usbcdc_Host_ReSize);

    if(Usbcdc_Host_ReSize == 0)
    {
        *bufflen = 0;
        return HOSTIF_IO_OK;
    }

    if(!host_comm_detected)
    {
        host_comm_detected = 1;
    }

    if( HostCmdData.interface != CMD_CH_HOSTUSB)
    {
        hostusb_macops->hostif.llif.tx         = hostusb_tx;
        hostusb_macops->hostif.llif.rxmax      = USBRXMAX;
        hostusb_macops->hostif.llif.txmax      = USBTXMAX;
    }

    *bufflen = Usbcdc_Host_ReSize;
    if(buff)	//确保buff地址不为空
    {
        memcpy(buff,Usbcdc_Host_DataBuf,Usbcdc_Host_ReSize);
    }

    packet_len = hostcmd_datarecv( CMD_CH_HOSTUSB, &Usbcdc_Host_DataBuf[hostcdc_rx_ptr], (Usbcdc_Host_ReSize-hostcdc_rx_ptr) );
    if(packet_len == RX_DATA_INCOMPLETE)
    {
        return HOSTIF_IO_OK;
    }
    else if( packet_len == RX_DATA_COMPLETE )
    {
        packet_len = 1;
    }

    if( packet_len == RX_DATA_ERROR || (hostcdc_rx_ptr+packet_len) >= Usbcdc_Host_ReSize )
    {
        ClrLongBuf(Usbcdc_Host_DataBuf,sizeof(Usbcdc_Host_DataBuf));	//清串口缓存
        Usbcdc_Host_ReSize = 0;
        hostcdc_rx_ptr = 0;
    }
    else if( (hostcdc_rx_ptr+packet_len) < Usbcdc_Host_ReSize )
    {
        hostcdc_rx_ptr += packet_len;
    }

    return HOSTIF_IO_OK;
}

int hostusb_tx(unsigned char* buff, unsigned int* bufflen)
{
    VCP_SendBytes(buff, *bufflen);

    return HOSTIF_IO_OK;
}

/*
  hostusb_linkmgr

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
static int hostusb_linkmgr(void)
{
    // Ask the DMA engine to service any tx/rx changes.

    return HOSTIF_IO_OK;
}

/*
    hostusb_comm_detected

    Description:
    Once a setup packet has been detected the host_comm_detected flag
    will be set. This function is intended to only be called as part of the
    auto host detect feature of the bootloader.

    Returns on true:  1
    Returns on false: 0
*/
int hostusb_comm_detected(void)
{
    return host_comm_detected;
}



