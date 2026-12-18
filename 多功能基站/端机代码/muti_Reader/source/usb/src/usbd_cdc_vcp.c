/**
  ******************************************************************************
  * @file    usbd_cdc_vcp.c
  * @author  fmsh
  * @version V1.0.0
  * @date    2019.07
  * @brief   Generic media access Layer.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------ */
#include "usbd_cdc_vcp.h"
#include "function.h"
#include "host_usb.h"

/* Private typedef ----------------------------------------------------------- */
/* Private define ------------------------------------------------------------ */
/* Private macro ------------------------------------------------------------- */
/* Private variables --------------------------------------------------------- */

uint8_t Usbcdc_Host_DataBuf[USBCDC_HOST_SIZE];  	//接收缓冲
uint32_t Usbcdc_Host_ReSize;


LINE_CODING linecoding = {
    115200,                       /* baud rate */
    0x00,                         /* stop bits-1 */
    0x00,                         /* parity - none */
    0x08                          /* nb. of bits 8 */
};

/* These are external variables imported from CDC core to be used for IN
 * transfer management. */
extern uint8_t APP_Rx_Buffer[]; /* Write CDC received data in this buffer.
                                 * These data will be sent over USB IN endpoint
                                 * in the CDC core functions. */
extern uint32_t APP_Rx_ptr_in;  /* Increment this pointer or roll it back to
                                 * start address when writing received data in
                                 * the buffer APP_Rx_Buffer. */

/* Private function prototypes ----------------------------------------------- */
static uint16_t VCP_Init(void);
static uint16_t VCP_DeInit(void);
static uint16_t VCP_Ctrl(uint32_t Cmd, uint8_t * Buf, uint32_t Len);
static uint16_t VCP_DataTx(uint8_t* Buf, uint32_t Len);
static uint16_t VCP_DataRx(uint8_t * Buf, uint32_t Len);

static uint16_t VCP_COMConfig(uint8_t Conf);

CDC_IF_Prop_TypeDef VCP_fops = {
    VCP_Init,
    VCP_DeInit,
    VCP_Ctrl,
    VCP_DataTx,
    VCP_DataRx
};


void check_baud_error(LL_UART_InitTypeDef UART_InitStruct)
{

}

/**
  * @brief  VCP_Init
  *         Initializes the Media on the STM32
  * @param  None
  * @retval Result of the operation (USBD_OK in all cases)
  */

static uint16_t VCP_Init(void)
{
    return USBD_OK;
}

/**
  * @brief  VCP_DeInit
  *         DeInitializes the Media on the STM32
  * @param  None
  * @retval Result of the operation (USBD_OK in all cases)
  */
static uint16_t VCP_DeInit(void)
{
    return USBD_OK;
}


/**
  * @brief  VCP_Ctrl
  *         Manage the CDC class requests
  * @param  Cmd: Command code
  * @param  Buf: Buffer containing command data (request parameters)
  * @param  Len: Number of data to be sent (in bytes)
  * @retval Result of the operation (USBD_OK in all cases)
  */
static uint16_t VCP_Ctrl(uint32_t Cmd, uint8_t * Buf, uint32_t Len)
{
    switch (Cmd)
    {
    case SEND_ENCAPSULATED_COMMAND:
        /* Not needed for this driver */
        break;

    case GET_ENCAPSULATED_RESPONSE:
        /* Not needed for this driver */
        break;

    case SET_COMM_FEATURE:
        /* Not needed for this driver */
        break;

    case GET_COMM_FEATURE:
        /* Not needed for this driver */
        break;

    case CLEAR_COMM_FEATURE:
        /* Not needed for this driver */
        break;

    case SET_LINE_CODING:
        linecoding.bitrate =
            (uint32_t) (Buf[0] | (Buf[1] << 8) | (Buf[2] << 16) | (Buf[3] << 24));
        linecoding.format = Buf[4];
        linecoding.paritytype = Buf[5];
        linecoding.datatype = Buf[6];
        /* Set the new configuration */
        VCP_COMConfig(OTHER_CONFIG);
        break;

    case GET_LINE_CODING:
        Buf[0] = (uint8_t) (linecoding.bitrate);
        Buf[1] = (uint8_t) (linecoding.bitrate >> 8);
        Buf[2] = (uint8_t) (linecoding.bitrate >> 16);
        Buf[3] = (uint8_t) (linecoding.bitrate >> 24);
        Buf[4] = linecoding.format;
        Buf[5] = linecoding.paritytype;
        Buf[6] = linecoding.datatype;
        break;

    case SET_CONTROL_LINE_STATE:
        /* Not needed for this driver */
        break;

    case SEND_BREAK:
        /* Not needed for this driver */
        break;

    default:
        break;
    }

    return USBD_OK;
}

/**
  * @brief  VCP_DataTx
  *         CDC received data to be send over USB IN endpoint are managed in
  *         this function.
  * @param  Buf: Buffer of data to be sent
  * @param  Len: Number of data to be sent (in bytes)
  * @retval Result of the opeartion: USBD_OK if all operations are OK else VCP_FAIL
  */
static uint16_t VCP_DataTx (uint8_t* Buf, uint32_t Len)
{
    uint32_t i;
	
    const int held = (protsched_state.freq_flag & PROTSCHED_FREQFLAG_AUTO_INVENTORY) != 0;
    const uint32_t start = held ? DELAY_GetRaw() : 0;
    /* 指针由 USB 中断清零，连续盘点不能无限等待主机取走数据。 */
    while (*(volatile uint32_t *)&APP_Rx_ptr_in != 0)
    {
        if (held && (protsched_state.inventory_fault || DELAY_DiffmS(start) >= INVENTORY_TX_WAIT_MS))
        {
            if (!protsched_state.inventory_fault)
                protsched_state.inventory_fault = HOSTIF_ERR_TXUNKNOWN;
            return USBD_FAIL;
        }
    }

    for(i=0; i<Len; i++)
    {
        APP_Rx_Buffer[APP_Rx_ptr_in] = Buf[i]; //写入发送 buf

        APP_Rx_ptr_in++; //写位置加 1

        if(APP_Rx_ptr_in==APP_RX_DATA_SIZE) //超过 buf 大小了,归零.
        {
            APP_Rx_ptr_in = 0;
        }
    }

    return USBD_OK;
}

/**
  * @brief  VCP_DataRx
  *         Data received over USB OUT endpoint are sent over CDC interface
  *         through this function.
  *
  *         @note
  *         This function will block any OUT packet reception on USB endpoint
  *         until exiting this function. If you exit this function before transfer
  *         is complete on CDC interface (ie. using DMA controller) it will result
  *         in receiving more data while previous ones are still not sent.
  *
  * @param  Buf: Buffer of data received
  * @param  Len: Number of data received (in bytes)
  * @retval Result of the operation: USBD_OK if all operations are OK else VCP_FAIL
  */
static uint16_t VCP_DataRx(uint8_t * Buf, uint32_t Len)
{
//	if(g_bConnStatus == COMM_UART)
//		return USBD_OK;

    memcpy(&Usbcdc_Host_DataBuf[Usbcdc_Host_ReSize],Buf,Len);
    Usbcdc_Host_ReSize += Len;

    if(Usbcdc_Host_ReSize >= USBCDC_HOST_SIZE )
    {
        ClrLongBuf(Usbcdc_Host_DataBuf,sizeof(Usbcdc_Host_DataBuf));
        Usbcdc_Host_ReSize = 0;
    }

    return USBD_OK;
}

/**
  * @brief  VCP_COMConfig
  *         Configure the COM Port with default values or values received from host.
  * @param  Conf: can be DEFAULT_CONFIG to set the default configuration or OTHER_CONFIG
  *         to set a configuration received from the host.
  * @retval None.
  */
static uint16_t VCP_COMConfig(uint8_t Conf)
{
    if (Conf == DEFAULT_CONFIG)
    {
    }
    else
    {
        /* set the Stop bit*/
        switch (linecoding.format)
        {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        default :
            VCP_COMConfig(DEFAULT_CONFIG);
            return (USBD_FAIL);
        }

        /* set the parity bit*/
        switch (linecoding.paritytype)
        {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        default :
            VCP_COMConfig(DEFAULT_CONFIG);
            return (USBD_FAIL);
        }

        /*set the data type : only 8bits and 9bits is supported */
        switch (linecoding.datatype)
        {
        case 0x07:
        case 0x08:
            break;

        default :
            VCP_COMConfig(DEFAULT_CONFIG);
            return (USBD_FAIL);
        }

    }
    return USBD_OK;
}

/*********************************************************************************************************
** 输入参数:   CheckVCPData
** 函数功能:    查询串口收到的数据，并作出判断处理
** 输入参数:    ibuf，ilen
** 输出参数:    无
** 返回值:     	status
*********************************************************************************************************/
u8 CheckVCPData(u8 *ibuf, u16 ilen)
{
    //开始处理接受数据
    switch(ibuf[0])
    {
    case 0x10:
        if(ilen == 1)		//收到握手信号
        {
            VCP_DataTx((u8*)"\x10",1);
        }
        return OFF;

    default:			//无效首字节数据，直接扔掉
        return OFF;
    }
}


/*********************************************************************************************************
** 函数名称:	VCP_SendBytes
** 函数功能:	串口1发送多字节
** 输入参数:	u8* sdata, u16 sdlen
** 输出参数:	无
** 返回值:		无
*********************************************************************************************************/
void VCP_SendBytes(u8* sdata, u16 sdlen)
{
    VCP_DataTx(sdata,sdlen);
}


/*********************************************************************************************************
** 函数名称:	Vcp_RecvData
** 函数功能:	串口1发送多字节
** 输入参数:	u16 rdlen
** 输出参数:	u8* rdata
** 返回值:		usb收到字节数
*********************************************************************************************************/
u16 VCP_RecvData(u8* rdata, u16 rdlen)
{
    u16 len = Usbcdc_Host_ReSize;

    if((Usbcdc_Host_ReSize==0) || (rdlen==0))
    {
    }
    else if(rdlen > Usbcdc_Host_ReSize)
    {
        len = Usbcdc_Host_ReSize;
        memcpy(rdata,Usbcdc_Host_DataBuf,len);

        ClrLongBuf(Usbcdc_Host_DataBuf,sizeof(Usbcdc_Host_DataBuf));
        Usbcdc_Host_ReSize = 0;
    }
    else
    {
        len = rdlen;
        memcpy(rdata,Usbcdc_Host_DataBuf,len);
		
		Usbcdc_Host_ReSize -= len;
        memmove(Usbcdc_Host_DataBuf,&Usbcdc_Host_DataBuf[len],Usbcdc_Host_ReSize);
    }
	
	return Usbcdc_Host_ReSize;
}



