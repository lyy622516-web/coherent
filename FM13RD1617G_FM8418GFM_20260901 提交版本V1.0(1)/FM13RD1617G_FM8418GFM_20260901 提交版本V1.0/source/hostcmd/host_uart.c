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
#include <host_usb.h>


static unsigned char tx_data_buffer[TX_BUFFER_LENGTH];
static unsigned int tx_data_lenth;

static unsigned int cancelstate;        // Holds the Cancel setting.
static unsigned int abortstate;         // Holds the Abort  setting.

/* low level interface functions */
static int hostuart_linkmgr(void);
static int hostuart_flush(void);
void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);

int hostuart_rx(unsigned char* buff, unsigned int* bufflen);
int hostuart_tx(unsigned char* buff, unsigned int* bufflen);

/* low level interface CANCEL related functions */
static  int hostuart_isCANCEL(void);
static void hostuart_clrCANCEL(void);
static void hostuart_setCANCEL(void);

/* low level interface ABORT related functions */
static int  hostuart_isABORT(void);
static void hostuart_clrABORT(void);
static void hostuart_setABORT(void);


/* flag to let bootloader know if uart communication has been detected */
static int host_comm_detected;

/* local copy of mac operations pointer */
static struct macops* hostuart_macops;

uint16_t uart_last_len = 0;
uint8_t uart_idle_active = 0;
uint8_t uart_idle_timeout = 0;

/*
  hostuart_init

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int hostuart_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    int retval = HOSTIF_IO_OK;

    /* Setup the low level interface pointers for the USART in the MACOPS structure. */
    hostuart_macops = themacops;
    hostuart_macops->hostif.llif.linkmgr    = hostuart_linkmgr;
    hostuart_macops->hostif.llif.rx         = hostuart_rx;
    hostuart_macops->hostif.llif.tx         = hostuart_tx;
    hostuart_macops->hostif.llif.flush      = hostuart_flush;
    hostuart_macops->hostif.llif.isCANCEL   = hostuart_isCANCEL;
    hostuart_macops->hostif.llif.clrCANCEL  = hostuart_clrCANCEL;
    hostuart_macops->hostif.llif.setCANCEL  = hostuart_setCANCEL;
    hostuart_macops->hostif.llif.isABORT    = hostuart_isABORT;
    hostuart_macops->hostif.llif.clrABORT   = hostuart_clrABORT;
    hostuart_macops->hostif.llif.setABORT   = hostuart_setABORT;
    hostuart_macops->hostif.llif.rxmax      = UARTRXMAX;
    hostuart_macops->hostif.llif.txmax      = UARTTXMAX;

    hostuart_lowlevel_init(hostuart_macops, baud_rate, stopbit, parity);

    return retval;
}

/*
  hostuart_flush

  Description:
  Flush all remaining tx buffers. Flush all remaining rx data to the bit bucket.

  Returns on success:
  HOSTIF_IO_OK

  Returns otherwise:
  HOSTIF_IO_CRITERR
*/
static int hostuart_flush(void)
{
    return HOSTIF_IO_OK;
}

/* low level interface CANCEL related functions */
static int hostuart_isCANCEL(void)
{
    return cancelstate;
}

static void hostuart_clrCANCEL(void)
{
    cancelstate = 0;
}

static void hostuart_setCANCEL(void)
{
    cancelstate = 1;
}

/* low level interface ABORT related functions */
static int hostuart_isABORT(void)
{
    return abortstate;
}

static void hostuart_clrABORT(void)
{
    abortstate = 0;
}

static void hostuart_setABORT(void)
{
    abortstate = 1;
}

static void InitBuffers(void)
{
    ClrLongBuf(tx_data_buffer,sizeof(tx_data_buffer));
    tx_data_lenth = 0;

    ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
    Uart_Host_ReSize = 0;
}


/*
    hostuart_lowlevel_init

    Description:
    Programs the UART registers

*/
void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    hostuart_macops = themacops;

    InitBuffers();

    UART_Init(UART_HOST,baud_rate,stopbit,parity);		//初始化dma uart

    __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
    __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_HOST_SIZE);

    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);

    NVIC_SetPriority(UART_HOST_RX_DMA_CH_IRQ,NVIC_EncodePriority(NVIC_GetPriorityGrouping(),2,1));
    NVIC_EnableIRQ(UART_HOST_RX_DMA_CH_IRQ);
}


int hostuart_rx(unsigned char* buff, unsigned int* bufflen)
{
    int32_t packet_len,buffer_len;

    buffer_len = RX_BUFFER_LENGTH - LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH);
    hostcmd_idle_process(buffer_len);

    if(buffer_len == 0)
    {
        *bufflen = 0;
        return HOSTIF_IO_OK;
    }

    if( !uart_idle_active ) //收到数据后开启计时
    {
        UART_Timer_Start();
    }
    if(uart_last_len > buffer_len ) //收到数据增加了,重置计时
    {
        UART_Timer_Relaod();
    }
    uart_last_len = buffer_len;

    if(!host_comm_detected)
    {
        host_comm_detected = 1;
    }

    if( HostCmdData.interface != CMD_CH_HOSTUART )
    {
        hostuart_macops->hostif.llif.tx         = hostuart_tx;
        hostuart_macops->hostif.llif.rxmax      = UARTRXMAX;
        hostuart_macops->hostif.llif.txmax      = UARTTXMAX;
    }

    *bufflen = buffer_len;
    if(buff)	//确保buff地址不为空
    {
        memcpy(buff,Uart_Host_DataBuf,buffer_len);
    }

    packet_len = hostcmd_datarecv( CMD_CH_HOSTUART, &Uart_Host_DataBuf[Uart_Host_ReSize], buffer_len);
    if(packet_len == RX_DATA_INCOMPLETE)
    {
        if(uart_idle_timeout)   //若数据不完整且idle计时到了，则清空接收区
        {
            uart_idle_timeout = 0;

            ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
            Uart_Host_ReSize = 0;

            UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
            LL_UART_ClearAllFlag(DMA_UART_HOST);
        }

        return HOSTIF_IO_OK;
    }
    else if( packet_len == RX_DATA_ERROR || packet_len == RX_DATA_COMPLETE || (Uart_Host_ReSize+packet_len) >= buffer_len )
    {
        UART_Timer_Stop();

        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
        Uart_Host_ReSize = 0;

        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
        LL_UART_ClearAllFlag(DMA_UART_HOST);
    }
    else if( (Uart_Host_ReSize+packet_len) < buffer_len )
    {
        Uart_Host_ReSize += packet_len;
    }

    return HOSTIF_IO_OK;
}

int hostuart_tx(unsigned char* buff, unsigned int* bufflen)
{
    while ((LL_DMA_GetMajorLoopCiter(UART_HOST_TX_DMA_CH)>0) || (LL_UART_GetLengthTxFifo(UART_HOST)>0))
        ;	//等待发送FIFO空

    tx_data_lenth = *bufflen;
    memcpy(tx_data_buffer,buff,tx_data_lenth);
    UART_SendBytes_DMA(UART_HOST, UART_HOST_TX_DMA_CH, tx_data_buffer, tx_data_lenth, LL_DMA_IT_DISABLE);

    return HOSTIF_IO_OK;
}

/*
  hostuart_linkmgr

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
static int hostuart_linkmgr(void)
{
    // Ask the DMA engine to service any tx/rx changes.

    return HOSTIF_IO_OK;
}

/*
    hostuart_comm_detected

    Description:
    Once a setup packet has been detected the host_comm_detected flag
    will be set. This function is intended to only be called as part of the
    auto host detect feature of the bootloader.

    Returns on true:  1
    Returns on false: 0
*/
int hostuart_comm_detected(void)
{
    return host_comm_detected;
}

void UART_HOST_RX_DMA_Handler(void)
{
    LL_DMA_CLEAR_FLAG_IT(UART_HOST_RX_DMA_CH);
    LL_DMA_CLEAR_DONE(UART_HOST_RX_DMA_CH);
    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
}


