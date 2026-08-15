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
#include <string.h>
#include "uart.h"
#include "cmd.h"
#include "delay.h"
#include <cpuspec.h>

int hostuart_rxarbsize(unsigned char *buff, unsigned int *bufflen, unsigned granularity);

/* low level interface functions */
static int hostuart_linkmgr(void);
static int hostuart_rx(unsigned char* buff, unsigned int* bufflen);
static int hostuart_ioctl(unsigned int code, unsigned int arg);
static int hostuart_flush(void);
static int hostuart_setRawMode( unsigned int mode );

/* low level interface CANCEL related functions */
static  int hostuart_isCANCEL(void);
static void hostuart_clrCANCEL(void);
static void hostuart_setCANCEL(void);

/* low level interface ABORT related functions */
static int  hostuart_isABORT(void);
static void hostuart_clrABORT(void);
static void hostuart_setABORT(void);

/* local copy of mac operations pointer */
static struct macops* hostuart_macops;

/* flag to let bootloader know if uart communication has been detected */
static int host_comm_detected;

/* Definition of the structure of a transmit DMA buffer. */
#define TX_BUFF_FULLLEN (TX_BUFFER_COUNT*TX_BUFFER_LENGTH)

#define TX_DMA_FLUSH_TIMEOUT_MS   50

// Specify __no_init because toolchain wants to treat this as
// DATA_ID/DATA_I, rather than zero init (DATA_Z).
static unsigned char  tx_buffer[TX_BUFF_FULLLEN];
static unsigned char  tx_dma_buffer[TX_BUFF_FULLLEN*2];

static unsigned char *ptx_loadptr;
static unsigned char *ptx_startdma;
static unsigned char *ptx_nextdma;
static unsigned char *ptx_endptr;
static unsigned int tx_tot;
static unsigned int dma_tot;

static int rb_empty(void);
static void service_dma(void);
static void service_txdma(void);
static void service_rxdma(void);
static void getrxcmd(unsigned char *p, unsigned len);
static void queuerxcmd(unsigned char *p, unsigned len);

/* Definition of the structure of a receive DMA buffer. */
typedef struct _RX_DMA_BUFFER
{
    char buffer_data[RX_BUFFER_LENGTH*2];	//128字节做缓冲用
    unsigned int length;
} RX_DMA_BUFFER, *PRX_DMA_BUFFER;

/* Global module variables for RX operation. */
static RX_DMA_BUFFER    rxbuffers[2];
static PRX_DMA_BUFFER   prx_front,prx_back;

static unsigned char swap_occurred;
static unsigned char next_occurred;
static unsigned char last_bytes;

#define CMD_BUFFER_LENGTH   (RX_BUFFER_LENGTH * 2)
static unsigned char cmdbuffer[CMD_BUFFER_LENGTH];
static unsigned short cbhead = 0;
static unsigned short cbtail = 0;
#define CB_INCR(index, val)   index = (index + (val)) & (CMD_BUFFER_LENGTH - 1)
#define CB_HEADPTR()  (&cmdbuffer[cbhead])
#define CB_TAILPTR()  (&cmdbuffer[cbtail])

static inline unsigned cbavail(void);


/* Miscellaneous global variables. */
static unsigned int raw_mode;           // Holds the raw mode setting.
static unsigned int tx_suspended;       // Holds the suspend/resume setting.
static unsigned int cancelstate;        // Holds the Cancel setting.
static unsigned int abortstate;         // Holds the Abort  setting.
static unsigned char init_time;         // Tracks initialization time to flush the buffers.

#define UART_IsDMAIdle()  (1)

/**************** FM15F336 USART Peripheral Control Functions *********************/
/*******************************************************************************/

static inline
void UART_EnableClock(void)
{
    LL_CMU_SetUARTClkSrc(LL_CMU_UARTCLK_IRC16M);
    LL_CMU_SetUARTClkPrescaler(LL_CMU_REUSEDIV1_DIV1);
}

static inline
void UART_DisableClock(void)
{
}

static inline
int UART_SetConfig(unsigned int baud_rate)
{
    baud_rate = (baud_rate == 0) ? DEFAULT_BAUD_RATE : baud_rate;
    UART_Config(UART_HOST,baud_rate,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8);
    return 0;
}

static inline
int UART_SetLoopbackMode(int channel_mode)
{
    return 0;
}

static inline
unsigned short UART_TxBufferBusy(unsigned short buf_num)
{
    if(buf_num == 0)
        return (LL_DMA_GetMajorLoopCiter(UART_HOST_TX_DMA_CH) > 0);
    else
        return (LL_DMA_GetMajorLoopCiter(UART_HOST_TX_DMA_CH) > 0);
}

inline
void UART_SetTxBuffer(int phys_buf_num, unsigned int address, unsigned int length)
{
    if(phys_buf_num == 0)
    {
        UART_DMA_SetBuffer(UART_HOST_TX_DMA_CH,address,(uint32_t) &UART_HOST->TXFIFO,length);
    }
    else
    {
        UART_DMA_SetBuffer(UART_HOST_TX_DMA_CH,address,(uint32_t) &UART_HOST->TXFIFO,length);
    }
}

inline
void UART_StartTxEngine(void)
{
    LL_DMA_MUX_ENABLE(UART_HOST_TX_DMA_CH);
}

inline
void UART_StopTxEngine(void)
{
    LL_DMA_MUX_DISABLE(UART_HOST_TX_DMA_CH);
}

static inline
void UART_EnableTX(void)
{
    LL_UART_EnableTx(UART_HOST);
}

static inline
void UART_DisableTX(void)
{
    LL_UART_DisableTx(UART_HOST);
}

static inline
void UART_ResetTX(void)
{
    LL_UART_ClearFlag(UART_HOST,LL_UART_FLAG_TXDONE | LL_UART_FLAG_TXFIFOE | LL_UART_FLAG_TXFIFOHE |LL_UART_FLAG_TXFIFOERR);
}

static inline
void UART_ResetAllStatus(void)
{
    LL_UART_ClearAllFlag(UART_HOST);
}

static inline
void UART_EnableRX(void)
{
    LL_UART_EnableRx(UART_HOST);
}

static inline
void UART_DisableRX(void)
{
    LL_UART_DisableRx(UART_HOST);
}

static inline
void UART_ResetRX(void)
{
    LL_UART_ClearFlag(UART_HOST,LL_UART_FLAG_RXBUSY | LL_UART_FLAG_RXFIFONE | LL_UART_FLAG_RXFIFOHF |LL_UART_FLAG_RXFIFOERR);
}

static inline
void UART_DisableInterrupts(void)
{
    LL_UART_DisableAllINT(UART_HOST);
}

/**************************** Local Utility Functions ***************************/
/*******************************************************************************/
/*
  BuildResponse
  Description:
    In this function we build the command response packet and ensure that it
  meets the expectations of the host reciever.
*/
static inline
void BuildResponse(short cmd, unsigned char* buffer, char status)
{
    buffer[0] = (cmd & 0xFF00)>>8;
    buffer[1] = (cmd & 0x00FF);
    buffer[2] = buffer[4] = buffer[6] = ~buffer[0];
    buffer[3] = buffer[5] = buffer[7] = ~buffer[1];

    buffer[6] = buffer[6] & (0xFFFE | status);
}

/*
  BuildSerialNumber
  Description:
    This function pulls the device serial number from the non-volatile storage area
  and builds it serially into a buffer. This buffer will be sent back to the host
  containing a properly formatted USB serial number packet.

  Returns on Success:
     0
  Returns on Failure:
    -1
*/
static inline
int BuildSerialNum(unsigned char *buffer, unsigned int *length)
{
//    unsigned char serial[20] = { 20, 0, 'S', 0, 'e', 0, 'r', 0, 'i', 0, 'a', 0, 'l', 0, '0', 0, '0', 0, '1', 0 };
//    memcpy(buffer, serial, sizeof(serial));
    *length = (unsigned int)hostuart_macops->oemcfg.serial_num[0];
    hostuart_macops->cpu.memcpy( buffer, &hostuart_macops->oemcfg.serial_num[0], *length, CPU_MEMCPY_NOCHECK );
    return 0;
}

/*
  SendCommandResponse
  Description:
    This function handles the actual sending of a USB Setup packet command
  response. It calls a subfunction to build the response packet and then sends
  it using the hostif_tx low-level interface.

  Returns on Success/Failure:
    HOSTIF_IO_OK
*/
int SendCommandResponse(unsigned int cmd, unsigned char success_flag)
{
    unsigned char response_buffer[SERIAL_RESPONSE_LEN];
    unsigned int tx_len = 0;
    unsigned int actual = 0;
    unsigned int rc;

    // Handle the special case of the serial number.
    if( cmd == CTLCMD_GETSERIALNUMBER )
    {
        tx_len = SERIAL_RESPONSE_LEN;
        if(BuildSerialNum(response_buffer, &tx_len) != 0)
        {
            // Do something here to indicate that the serial number is not available.
        }
    }
    else
    {
        // Issue a standard control command response.
        BuildResponse(cmd, response_buffer, success_flag);
        tx_len = 8;
    }

    actual = tx_len;

    // Attempt to send the control command response through the TX DMA.
    do
    {
        if(TagStart_Special == 1 && cmd == CTLCMD_ABORT)
        {
            AppCmd_Abort_Send_Build(response_buffer,&actual);
        }
        if(TagStart_Special == 1 && cmd == CTLCMD_SOFTRESET)
        {
            AppCmd_Reset_Send_Build(response_buffer,&actual);
        }

        rc = hostuart_macops->hostif.llif.tx(response_buffer, &actual);

    }
    while (!actual && (rc != HOSTIF_IO_OK));

    // Check that we were able to send all of the bytes.
    if(actual != tx_len)
    {
    }

    return HOSTIF_IO_OK;
}

/*
  InitRxBuffers
  Description:
    Performs an initialization of the RX DMA buffers. This includes programming
  the appropriate peripheral registers and initializing the data buffer structures.
  This function also enables the USART DMA for receiving serial traffic.
*/
static inline
void InitRxBuffers(void)
{
    int i;
    rxbuffers[0].length = 0;
    rxbuffers[1].length = 0;

    /* Explicitly init to 0, since we had to declare it __no_init
     * to get around compiler treating it as DATA_ID/DATA_I instead
     * of DATA_Z.  Can't use memset, since this is a ramfunc.
    */
    for (i=0; i<sizeof(cmdbuffer); i++)
    {
        cmdbuffer[i] = 0;
    }

    prx_front = &rxbuffers[0];
    prx_back  = &rxbuffers[1];

    __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,RX_BUFFER_LENGTH);

    LL_UART_DisableINT(UART_HOST,LL_UART_RXNEIE);                                                   //关rxfifo非空中断
    LL_UART_ClearFlag(UART_HOST,LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
    LL_UART_EnableINT(UART_HOST,LL_UART_RXFNEDE);

    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,(uint8_t*)prx_front->buffer_data,(RX_BUFFER_LENGTH*2));

    NVIC_SetPriority(UART_HOST_RX_DMA_CH_IRQ,NVIC_EncodePriority(NVIC_GetPriorityGrouping(),2,1));
    NVIC_EnableIRQ(UART_HOST_RX_DMA_CH_IRQ);

    // Tracks whether a buffer swap has occurred.
    swap_occurred = 0;
    next_occurred = 0;
    last_bytes = 0;
}

static inline
void SWAP_RX_BUFFERS(void)
{
    prx_back->length=0;
    memset(prx_back->buffer_data,0,sizeof(prx_back->buffer_data));

    PRX_DMA_BUFFER tmp = prx_back;
    prx_back  = prx_front;
    prx_front = tmp;

    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,(uint8_t*)prx_front->buffer_data,(RX_BUFFER_LENGTH*2));

    swap_occurred = 1;
}

/*
  InitTxBuffers
  Description:
    Performs an initialization of the TX DMA buffers. This includes programming
  the appropriate peripheral registers and initializing the data buffer structures.
  This function also enables the USART DMA for transmitting serial traffic.
*/
void InitTxBuffers(void)
{
    int i;

    /* Explicitly init to 0, since we had to declare it __no_init
     * to get around compiler treating it as DATA_ID/DATA_I instead
     * of DATA_Z
    */
    for (i=0; i<sizeof(tx_buffer); i++)
    {
        tx_buffer[i] = 0;
    }

    ptx_loadptr = ptx_startdma = ptx_nextdma = tx_buffer;
    ptx_endptr = tx_buffer + TX_BUFF_FULLLEN;

    __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
}



/*
  TransmitChar
  Description:
    Sends a character over the serial interface using the TXHOLD register.

  Returns on Success:
    0

  Returns on Failure:
    -1
*/
int TransmitChar( char c )
{
    UART_SendByte(UART_HOST,c);
    return 0;
}

/*
  IsSetupPacket
  Description:
    Checks whether the current packet contains a setup command.

  Returns on Success:
    1
  Returns on Failure:
    0
*/
static inline
int IsSetupPacket(char byte)
{
    // Check for a management command.
    if( byte & 0x40 )
        return 1;
    else
        return 0;
}

/*
  handle_SETUP
  Description:
    This function performs the actual processing of any setup packets that are detected
  in the serial data stream.

  Returns on Success:
    HOSTIF_IO_OK
  Returns on Failure:
    misc. HOSTIF_IO_XXX errors.
*/
static int handle_SETUP(struct usbsetup *pSETUP, unsigned int *what)
{
    int retval = HOSTIF_IO_OK;
    unsigned int startTickCnt;

    *what = ((pSETUP->bmRequestType & 0x60) << 8) | pSETUP->bRequest;

    switch(*what)
    {
    case CTLCMD_GETSERIALNUMBER:
        // UART Transport uses this command for enumeration and health
        // check at open time, hence we should never have a bunch of tx
        // data when we see one. If we do see one and we have TX data,
        // the data must be stale and the host must have ab-ended and
        // restarted.
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_GETSERIALNUMBER\r\n");
#endif //HOSTDBG_CTLCMDS

        // Turn off flow control in case the host application bombed out without resuming us.
        tx_suspended = 0;

        retval = SendCommandResponse(CTLCMD_GETSERIALNUMBER, 1);

        break;

    case CTLCMD_CANCEL:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_CANCEL\r\n");
#endif //HOSTDBG_CTLCMDS

        // Turn off flow control in case the host application bombed out without resuming us.
        tx_suspended = 0;
        hostuart_setCANCEL();
        // retval = SendCommandResponse(CTLCMD_CANCEL, 1);
        break;

    case CTLCMD_ABORT:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_ABORT\r\n");
#endif //HOSTDBG_CTLCMDS

        // Turn off flow control in case the host application bombed out without resuming us.
        tx_suspended = 0;

        hostuart_setABORT();

        // Don't do this here! Abort is special and gets handled after the middle MAC layer
        // has processed the abort and called clrAbort!
        // retval = SendCommandResponse(CTLCMD_ABORT, 1);
        break;

    case CTLCMD_RESETTOBOOTLOADER:

#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_RESETTOBOOTLOADER\r\n");
#endif //HOSTDBG_CTLCMDS

    // fall through to CTLCMD_SOFTRESET is intentional.  Need to do all the same processing
    // after we setup the handshake interface appropriately.
    //hostuart_macops->handshakeif.setResetControls(RESET_TO_BOOT_LOADER_KEY, HOST_UART);

    case CTLCMD_SOFTRESET:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_SOFTRESET - hold on to your seat!\r\n");
#endif //HOSTDBG_CTLCMDS

        // Turn off flow control in case the host application bombed out without resuming us.
        tx_suspended = 0;

        // Send the response to the Soft Reset command
        // Need to use *what since CTLCMD_RESETTOBOOTLOADER falls through to this case statement
        retval = SendCommandResponse(*what, 1);

        // Collect start time to be used for timeout
        hostuart_macops->cpu.get_lltimer(&startTickCnt);

        // Wait for the Tx DMA to flush out (with a timeout guard)
        while (!rb_empty() && (hostuart_macops->cpu.diff_ms(startTickCnt) <= TX_DMA_FLUSH_TIMEOUT_MS)) {
            service_txdma();
        }

        // Finally do the reset
        hostuart_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);

        break;


    case CTLCMD_PAUSE:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_PAUSE %X  %X\r\n", tx_tot, dma_tot);
        HOST_UART_DEBUG_LOG(0xfefefefe, tx_tot, dma_tot, ptx_loadptr);
#endif //HOSTDBG_CTLCMDS

        if( (tx_tot - dma_tot) > TX_BUFF_FULLLEN )
        {
#ifdef FULL_DEBUG
            hostuart_macops->dbg.pr_ser("hostuart: Suspend occurred when the TX buffer already overflowed by [%d] bytes!\r\n",
                                        (tx_tot-dma_tot) - TX_BUFF_FULLLEN);
#endif
        }

        // Set the state flag - no harm in setting if already set
        tx_suspended = 1;

        // No response sent to the host on Suspend!

        break;

    case CTLCMD_RESUME:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got a CTLCMD_RESUME\r\n");
        HOST_UART_DEBUG_LOG(0xfefefefe, tx_tot, dma_tot, ptx_loadptr);
#endif //HOSTDBG_CTLCMDS

        // Set the state flag.
        tx_suspended = 0;

        // No response sent to the host on Resume!

        break;

    default:
#ifdef HOSTDBG_CTLCMDS
        hostuart_macops->dbg.pr_ser("hostuart: got unknown setup [%x]\r\n",(unsigned long)*what);
#endif //HOSTDBG_CTLCMDS
        retval    = HOSTIF_IO_CRITERR;
        macerrno  = HOSTIF_ERR_UNKUSBSETUP;
        break;
    }

    return retval;
}


/********************* External Interface Functions ****************************/
/*******************************************************************************/

/*
  hostuart_init

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int hostuart_init(struct macops* themacops, unsigned int baud_rate)
{
    int retval = HOSTIF_IO_OK;

    /* Setup the low level interface pointers for the USART in the MACOPS structure. */
    hostuart_macops = themacops;
    hostuart_macops->hostif.llif.linkmgr    = hostuart_linkmgr;
    hostuart_macops->hostif.llif.rx         = hostuart_rx;
    hostuart_macops->hostif.llif.tx         = hostuart_tx;
    hostuart_macops->hostif.llif.ioctl      = hostuart_ioctl;
    hostuart_macops->hostif.llif.flush      = hostuart_flush;
    hostuart_macops->hostif.llif.isCANCEL   = hostuart_isCANCEL;
    hostuart_macops->hostif.llif.clrCANCEL  = hostuart_clrCANCEL;
    hostuart_macops->hostif.llif.setCANCEL  = hostuart_setCANCEL;
    hostuart_macops->hostif.llif.isABORT    = hostuart_isABORT;
    hostuart_macops->hostif.llif.clrABORT   = hostuart_clrABORT;
    hostuart_macops->hostif.llif.setABORT   = hostuart_setABORT;
    hostuart_macops->hostif.llif.setRawMode = hostuart_setRawMode;
    hostuart_macops->hostif.llif.rxmax      = UARTRXMAX;
    hostuart_macops->hostif.llif.txmax      = UARTTXMAX;
    hostuart_macops->hostif.llif.total_tx   = 0;

    hostuart_lowlevel_init(hostuart_macops, baud_rate);

    return retval;
}

/*
    hostuart_cleanup

    Description:
    Disable peripheral rx/tx, change gpio back to inputs, and shutdown clocks.
    Intended to be called as part of the auto host detect feature of the bootloader.
*/
void hostuart_cleanup(void)
{
    UART_DisableTX();
    UART_DisableRX();
    UART_Deinit(UART_HOST);
    UART_DisableClock();
    return;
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

/*
    hostuart_lowlevel_init

    Description:
    Programs the UART registers

*/
void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate)
{
    init_time = 1;

    hostuart_macops = themacops;

    /* Setup the default raw mode. */
    raw_mode = DEFAULT_RAW_MODE;

    /* Turn on the MCK to the peripheral. */
    UART_EnableClock();

    /* Assign the PIO pins 21/22 to the USART1 peripheral. */
    UART_GPIO_Config(UART_HOST);

    /* Disable all interrupts to the USART1 peripheral. We're going to operate in polling mode. */
    UART_DisableInterrupts();

    /* Configure 8-N-1 Asynchronous Normal operation mode. */
    UART_SetConfig(baud_rate);

    /* Set the loopback mode to normal. */
    UART_SetLoopbackMode(0);

    /* Reset all of the status bits for the USART1. */
    UART_ResetAllStatus();

    /* Setup and initialize the transmit DMA buffers. */
    InitTxBuffers();

    /* Setup and initialize the receive DMA buffer chain. */
    InitRxBuffers();

    /* Enable TX operation. */
    UART_ResetTX();
    UART_EnableTX();
    tx_suspended = 0;
    tx_tot = dma_tot = 0;

    /* Enable RX operation. */
    UART_ResetRX();
    UART_EnableRX();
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

    // Check if this is initialization time. If so, then flush the tx/rx buffers
    // of any stale data. This is to work around a bug where we accumulate CTL commands
    // even though a reset has occurred.
    if( init_time )
    {
        InitRxBuffers();
        InitTxBuffers();
        init_time = 0;
    }

    // Ask the DMA engine to service any tx/rx changes.
    service_dma();

    return HOSTIF_IO_OK;
}



/*
  hostuart_rx

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/

#define PACKET_GRANULARITY  8
#define BYTE_GRANULARITY    1
static int hostuart_rx(unsigned char* buff, unsigned int* bufflen)
{
    unsigned gran;
    gran = raw_mode ?BYTE_GRANULARITY :PACKET_GRANULARITY;
    return hostuart_rxarbsize(buff, bufflen, gran);
}

// Split from function above to allow uart-shell (csmdebug) to read bytes
// from the already enabled UART rx DMA
//
int hostuart_rxarbsize(unsigned char *buff, unsigned int *bufflen, unsigned granularity)
{
    int retval = HOSTIF_IO_OK;
    int bytes_received = 0;
    unsigned space;

    hostuart_linkmgr();
    service_txdma();

    // Check if we got an appropriately sized buffer from the upper layer.
    if(*bufflen < hostuart_macops->hostif.llif.rxmax)
    {
        macerrno = HOSTIF_ERR_UARTRXBUFFSZ;
        retval   = HOSTIF_IO_CRITERR;
        goto done_exit;
    }

    // Default bufflen is 0 in case the RX fails.
    space = *bufflen;
    *bufflen = 0;
    bytes_received = cbavail();
    while (space && (bytes_received >= granularity))
    {
        getrxcmd(&buff[*bufflen], granularity);
        *bufflen += granularity;
        space -= granularity;
        bytes_received = cbavail();
    }
done_exit:
    return retval;
}


static void getrxcmd(unsigned char *p, unsigned len)
{
    unsigned avail;

    // tail before head, no wrap condition
    if (cbtail < cbhead)
    {
        avail = cbhead - cbtail;
        if (avail >= len)
        {
            memcpy(p, &cmdbuffer[cbtail], len);
            cbtail += len;
        }
    }
    else
    {
        // head before tail - tail must wrap to catch head
        avail = (CMD_BUFFER_LENGTH) - cbtail;
        if (avail >= len)
        {
            // still no wrap
            memcpy(p, &cmdbuffer[cbtail], len);
            CB_INCR(cbtail, len);
        }
        else
        {
            unsigned avail2;
            avail2 = cbhead;
            if ((avail + avail2) >= len)
            {
                // it wraps - adjust space 2 for what we need
                avail2 = len - avail;
                // copy 1st chunk to buffer tail
                memcpy(p, &cmdbuffer[cbtail], avail);
                CB_INCR(cbtail, avail);
                // and 2nd chunk to buffer head
                memcpy(&p[avail], cmdbuffer, avail2);
                CB_INCR(cbtail, avail2);
            }
        }
    }
}

static inline unsigned cbavail(void)
{
    unsigned rc;

    if (cbtail < cbhead)
        rc = (unsigned)(cbhead - cbtail);
    else if (cbtail > cbhead)
        rc = (unsigned)(CMD_BUFFER_LENGTH - cbtail + cbhead);
    else
        rc = 0;
    return rc;
}

static void queuerxcmd(unsigned char *p, unsigned len)
{
    unsigned space;

    // head before tail, no wrap condition
    if (cbhead < cbtail)
    {
        space = cbtail - cbhead - 1;
        if (space >= len)
        {
            memcpy(&cmdbuffer[cbhead], p, len);
            cbhead += len;
        }
    }
    else
    {
        // tail before head - head must wrap to catch tail
        space = CMD_BUFFER_LENGTH - cbhead;
        if (space >= len)
        {
            // still no wrap
            memcpy(&cmdbuffer[cbhead], p, len);
            CB_INCR(cbhead, len);
        }
        else
        {
            unsigned space2;
            space2 = cbtail - 1;
            if ((space + space2) >= len)
            {
                // it wraps - adjust space 2 for what we need
                space2 = len - space;
                // copy 1st chunk to buffer tail
                memcpy(&cmdbuffer[cbhead], p, space);
                CB_INCR(cbhead, space);
                // and 2nd chunk to buffer head
                memcpy(cmdbuffer, &p[space], space2);
                CB_INCR(cbhead, space2);
            }
        }
    }
}


static void service_dma(void)
{
    // Always check rx first because it might have a flow-ctl command waiting
    service_rxdma();
    service_txdma();
}

int rxlen_dma(void)
{
    return (RX_BUFFER_LENGTH*2 - LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH));
}

void UART_HOST_RX_DMA_Handler(void)
{
    LL_DMA_CLEAR_FLAG_IT(UART_HOST_RX_DMA_CH);
    LL_DMA_CLEAR_DONE(UART_HOST_RX_DMA_CH);

    //DelayUs(1000);
    if(LL_CMU_GetSysClock()==16000000)
    {
        cpu_delay_ms(8);
    }
    //cpu_delay_ms(1);
    last_bytes = rxlen_dma() - RX_BUFFER_LENGTH;

    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,(uint8_t*)prx_back->buffer_data,(RX_BUFFER_LENGTH*2));
    next_occurred = 1;
}

static inline
void service_rxdma(void)
{
    static int recursion = 0;
    signed locbytes_received = 0;
    struct usbsetup *pPacket;
    unsigned int what_setup = 0;
    unsigned char *pBuf = 0;
    unsigned iter = 0;

    int cmd_len = 0;	//二级通讯协议长度

    if (recursion == 1)
        return;
    recursion = 1;
    // This is a critical failure in the protocol!!! Need to handle this by an infinite loop
    // after an appropriate error message.
    if(LL_UART_GetFlag(UART_HOST, LL_UART_FLAG_RXFIFOERR))
    {
        while(1); // Spin forever.
    }

    // A buffer swap in the DMA engine occurred! Update our pointers!
//   unsigned rcr = LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH);

CHK_NEXT:
    if(next_occurred)
    {
        if(swap_occurred)
        {
            swap_occurred = 0;
            locbytes_received = RX_BUFFER_LENGTH - prx_front->length;
            if (locbytes_received > (RX_BUFFER_LENGTH*2))
                while (1);
        }
        // Only swap back-->front if we have finished with the front buffer processing.
        else if(prx_front->length >= (RX_BUFFER_LENGTH + last_bytes) )
        {
            SWAP_RX_BUFFERS();
            next_occurred = 0;
            swap_occurred = 0;
            last_bytes = 0;
            // any recevied bytes are in the back-now-front buffer - don't leave it
            locbytes_received  = rxlen_dma() ;
            if (locbytes_received > (RX_BUFFER_LENGTH*2))
                while (1);
        }
        else
        {
            locbytes_received = (RX_BUFFER_LENGTH - prx_front->length) + rxlen_dma() + last_bytes;
            if (locbytes_received > (RX_BUFFER_LENGTH*2))
                while (1);
        }
    }
    else
    {
        locbytes_received = rxlen_dma() - prx_front->length;

        if(locbytes_received<0)
            goto CHK_NEXT;
        // any recevied bytes are in the back-now-front buffer - don't leave it
        if (locbytes_received > (RX_BUFFER_LENGTH*2))
            while (1);
    }

    while (locbytes_received)
    {
        ++iter;
        if (prx_front->length >= (RX_BUFFER_LENGTH + last_bytes) )
        {
            SWAP_RX_BUFFERS();
            next_occurred = 0;
            swap_occurred = 0;
            last_bytes = 0;
            locbytes_received  = rxlen_dma() ;
        }
        if (locbytes_received > (RX_BUFFER_LENGTH*2))
            while (1);

        pBuf = (unsigned char *)&prx_front->buffer_data[prx_front->length];
        if(next_occurred)
        {
//            pBuf = (unsigned char *)&prx_front->buffer_data[prx_front->length];
            memcpy(&pBuf[RX_BUFFER_LENGTH-prx_front->length], &prx_back->buffer_data, rxlen_dma() );
        }

        if (!raw_mode)  //RAW_MODE_DISABLED
        {
            /* If we get at least 8 bytes then host communication has been detected */
            if(!host_comm_detected)
            {
                host_comm_detected = 1;
            }

            if(pBuf[0]==CMD_PROT)	//二级协议
            {
                if (locbytes_received < CMD_MIN_LEN)
                    break;

                if(!next_occurred)
                {
                    locbytes_received = rxlen_dma() - prx_front->length;
                }
                else
                {
                    locbytes_received = (RX_BUFFER_LENGTH - prx_front->length) + rxlen_dma() ;
                }

                cmd_len = AppCmd_Recv(pBuf,locbytes_received);
                if(cmd_len>0)	//指令正确，若cmd_len==0 数据格式正确，但不完整
                {
                    AppCmd_Proc(hostuart_macops,pBuf,cmd_len);
                    AppCmd_Resp();

                    if(cmd_prot_length)
                    {
                        queuerxcmd(cmd_prot_buf, cmd_prot_length);
                        cmd_prot_length = 0;
                    }

                    prx_front->length += cmd_len;
                    locbytes_received -= cmd_len;
                }
                else if(cmd_len==-1)	//错误指令，需要纠错处理数据缓存
                {
                    DelayMs(1);	//延时保证所有错误数据全部收到
                    locbytes_received = rxlen_dma() - prx_front->length;

                    prx_front->length += locbytes_received;
                    locbytes_received = 0;
                }
            }
            /* not raw mode, 1st byte says its a setup */
            else if (IsSetupPacket(*pBuf))
            {
                if (locbytes_received < 8)
                    break;

                pPacket = (struct usbsetup *)pBuf;

                // Need to handle error conditions!
                handle_SETUP(pPacket, &what_setup );
                locbytes_received -= 8;
                prx_front->length += 8;
            }
            else
            {
                if (locbytes_received < 8)
                    break;

                queuerxcmd(pBuf, 8);
                prx_front->length += 8;
                locbytes_received -= 8;
            }
        }
        else    //RAW_MODE_RAW_NOCTLCMD
        {
            if (locbytes_received < 8)
                break;

            queuerxcmd(pBuf, locbytes_received);
            prx_front->length += locbytes_received;
            locbytes_received = 0;
        }
    }
    recursion = 0;
}

static void service_txdma(void)
{
    // See if last op has completed - update ptrs if so.
    if (UART_IsDMAIdle())
    {
        if ((ptx_startdma != ptx_nextdma))
        {
            ptx_startdma = ptx_nextdma;
        }
        // See if we can start another
        if (!tx_suspended)
        {
            // ptx_startdma chases and can catch ptx_loadptr.  when equal,
            // the ringbuffer is empty and there is nothing to do.
            if (ptx_loadptr != ptx_startdma)
            {
                unsigned int count1, count2 = 0;
                unsigned int addr1, addr2 = 0;

                if (ptx_loadptr > ptx_startdma)
                {
                    // no wrap case
                    count1 = ptx_loadptr - ptx_startdma;
                    addr1 = (unsigned int)ptx_startdma;
                }
                else
                {
                    // wrap case
                    count1 = (unsigned int)ptx_endptr - (unsigned int)ptx_startdma;
                    count2 = (unsigned int)ptx_loadptr - (unsigned int)tx_buffer;
                    addr1 = (unsigned int)ptx_startdma;
                    addr2 = (unsigned int)tx_buffer;
                }
                // now apply burst limit
                if (UARTTXMAX < count1)
                {
                    count1 = UARTTXMAX;
                    addr2 = count2 = 0;
                    ptx_nextdma = (unsigned char *)(addr1 + count1);
                }
                else if (UARTTXMAX < (count1 + count2))
                {
                    count2 = UARTTXMAX - count1;
                    if (!count2)
                    {
                        addr2 = 0;
                        ptx_nextdma = (unsigned char *)(addr1 + count1);
                    }
                    else
                    {
                        ptx_nextdma = (unsigned char *)(addr2 + count2);
                    }
                }
                else
                {
                    // no limit applied - rb is empty
                    ptx_nextdma = ptx_loadptr;
                }
                if (ptx_nextdma == ptx_endptr)
                    ptx_nextdma = tx_buffer;

                while(UART_TxBufferBusy(0));
                memcpy(tx_dma_buffer,(unsigned char *)addr1,count1);
                memcpy(&tx_dma_buffer[count1],(unsigned char *)addr2,count2);
                UART_SendBytes_DMA(UART_HOST, UART_HOST_TX_DMA_CH, tx_dma_buffer, (count1+count2), LL_DMA_IT_DISABLE);
                dma_tot += (count1 + count2);

                // refresh the total_tx to support the command active packet output
                hostuart_macops->hostif.llif.total_tx = dma_tot;
            }
        }
    }
}


static void rb_wrapped(void)
{
    if (ptx_loadptr >= ptx_endptr)
    {
        ptx_loadptr = tx_buffer;
    }
    if (tx_tot - dma_tot > TX_BUFF_FULLLEN)
    {
    }
}

static int rb_empty(void)
{
    /* If these pointers are equal, then this means that the Tx DMA buffers are empty */
    return (ptx_loadptr == ptx_startdma);
}

/*
  hostuart_tx

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int hostuart_tx(unsigned char* buff, unsigned int* bufflen)
{
    unsigned int bytes = 0;
    static int recursion_detect = 0;
    unsigned int bytes2;
    unsigned char *buff2;
    unsigned int locallen;

    locallen = *bufflen;
    *bufflen = 0;

    if (!recursion_detect)
    {
        recursion_detect = 1;
        hostuart_linkmgr();
    }

    service_txdma();

    // ptx_loadptr chases ptx_startdma, but is not allowed to catch it.
    // if the two are equal, the ringbuffer is empty. if loadptr is 1 less than
    // startdma, the rb is full
    //
    if (ptx_loadptr < ptx_startdma)
    {
        // easy no-wrap case
        // no ptx_endptr check because ptx_startdma is between here and the end
        bytes = ptx_startdma - ptx_loadptr - 1;
        if (bytes >= locallen)
        {
            memcpy( ptx_loadptr, buff, locallen);
            ptx_loadptr += locallen;
            *bufflen = locallen;
            tx_tot += locallen;
        }
        else // not enough room for all of locallen, so just load as  much as we have room for
        {
            memcpy( ptx_loadptr, buff, bytes);
            ptx_loadptr += bytes;
            *bufflen = bytes;
            tx_tot += bytes;

        }
    }
    else if (ptx_loadptr >= ptx_startdma)
    {
        bytes = ptx_endptr - ptx_loadptr;

        // fixup for special case where ptx_startdma has wrapped but not moved
        if (ptx_startdma == tx_buffer)
            --bytes;

        // check fit without wrap first
        if (bytes >= locallen)
        {
            memcpy( ptx_loadptr, buff, locallen);
            ptx_loadptr += locallen;
            if (ptx_loadptr >= ptx_endptr)
                rb_wrapped();
            *bufflen = locallen;
            tx_tot += locallen;
        }
        else
        {
            bytes2 = (ptx_startdma == tx_buffer) ?0 :ptx_startdma - tx_buffer - 1;
            if ((bytes + bytes2) >= locallen)
            {
                memcpy( ptx_loadptr, buff, bytes);
                buff2 = buff + bytes;
                bytes2 = locallen - bytes;
                ptx_loadptr += bytes;
                rb_wrapped();
                memcpy( tx_buffer, buff2, bytes2);
                ptx_loadptr = tx_buffer + bytes2;
                *bufflen = locallen;
                tx_tot += locallen;
            }
        }
    }
    // If we loaded any bytes in, see if we can start them now
    if (*bufflen)
        service_txdma();

    recursion_detect = 0;
    return HOSTIF_IO_OK;
}

/*
  hostuart_ioctl

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
static int hostuart_ioctl(unsigned int code, unsigned int arg)
{
    int retcode = 0;

    switch (code)
    {
    case HOSTIF_IOCTL_RX_RESYNC:
        /* UART use of RX_RESYNC - Some ops like nvupdate may leave our rx buffer ptrs
           un-aligned with 8-byte packet boundaries,  leading to the ugly situation
           where 1 packet will be split across our two buffers.   App-level code makes
           this call to let us know we are at a point where host is not transmitting
           (guaranteed by the protocol) such as just before returning a status packet.

           We know we can safely restore the RX pointers at this time without loosing
           data.  If we don't have a multiple of 8 bytes left (based on RCR), force
           a change to the next buffer by zeroing RCR.
        */
        if (LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH) & 7)
        {
            /* mark the current one done */
            prx_front->length = RX_BUFFER_LENGTH;

            /* Force a DMA buffer change */
            LL_DMA_Abort(UART_HOST_RX_DMA_CH);

            /* and let the service function clean up */
            service_rxdma();
        }
        break;

    default:
        break;
    }
    return retcode;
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
#ifdef HOSTDBG_CLRABORT_DBG
    hostuart_macops->dbg.pr_ser("+hostuart_clrABORT\r\n");
#endif //HOSTDBG_CLRABORT_DBG

    abortstate = 0;
    if(tx_suspended)
    {
#ifdef FULL_DEBUG
        hostuart_macops->dbg.pr_ser("Suspended before issuing ABORT Clr\r\n");
#endif
    }

    SendCommandResponse(CTLCMD_ABORT, 1);

#ifdef HOSTDBG_CLRABORT_DBG
    hostuart_macops->dbg.pr_ser("-hostuart_clrABORT\r\n");
#endif //HOSTDBG_CLRABORT_DBG
}

static void hostuart_setABORT(void)
{
    abortstate = 1;
}

/* low level interface RAW mode related functions. */
static int hostuart_setRawMode(unsigned int mode)
{
    /* Update the raw mode flag. */
    raw_mode = mode;

    return HOSTIF_IO_OK;
}

void extern_hostuart_setABORT(void)
{
    tx_suspended = 0;
    hostuart_setABORT();
}

void extern_hostuart_setRESET(void)
{
    unsigned int startTickCnt;
    // Turn off flow control in case the host application bombed out without resuming us.
    tx_suspended = 0;

    // Send the response to the Soft Reset command
    // Need to use *what since CTLCMD_RESETTOBOOTLOADER falls through to this case statement
    SendCommandResponse(CTLCMD_SOFTRESET, 1);

    // Collect start time to be used for timeout
    hostuart_macops->cpu.get_lltimer(&startTickCnt);

    // Wait for the Tx DMA to flush out (with a timeout guard)
    while (!rb_empty() && (hostuart_macops->cpu.diff_ms(startTickCnt) <= TX_DMA_FLUSH_TIMEOUT_MS)) {
        service_txdma();
    }

    // Finally do the reset
    hostuart_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);

}


