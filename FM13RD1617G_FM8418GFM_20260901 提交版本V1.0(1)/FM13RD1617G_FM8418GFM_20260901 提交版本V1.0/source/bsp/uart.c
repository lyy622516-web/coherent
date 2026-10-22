/**
************************************* Copyright ******************************
* (C) Copyright 2019,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : uart.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2019-07-23
* Description:
*******************************************************************************/

#include "uart.h"
#include "board.h"
#include "delay.h"

uint8_t Uart_Dbg_Rx_DMA_En = 0;            //关闭DMA串口接收
uint8_t UART_Host_Rx_DMA_En = 0;            //关闭DMA串口接收
uint8_t	Tx_Cplt_Flag_UART	= 0;        //=0，发送完成


const u32 UART_BPS[10]= {2400,4800,9600,19200,38400,57600,115200,230400,460800,921600};
const u32 UART_PARITY[3] = {LL_UART_PDSEL_N_8,LL_UART_PDSEL_O_8,LL_UART_PDSEL_E_8};
const u32 UART_STOPBIT[3] = {LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_2BIT};

u32 Uart_Idle_nMs = 5;

u8 Uart_Dbg_ReBuf[UART_DBG_SIZE]= {0};  	//接收缓冲
u8 Uart_Dbg_DataBuf[UART_DBG_SIZE]= {0};  	//DMA数据接收缓冲
u16 Uart_Dbg_ReSize = 0;

u8 Uart_Host_ReBuf[UART_HOST_SIZE]= {0};  	//接收缓冲
u8 Uart_Host_DataBuf[UART_HOST_SIZE]= {0};  //DMA数据接收缓冲
u32 Uart_Host_ReSize = 0;


extern uint16_t uart_last_len;
extern uint8_t uart_idle_active;
extern uint8_t uart_idle_timeout;


void Uart_Init(UART_TypeDef *UARTx,u32 bound, u32 stopbit, u32 parity);
void UART_DMA_Rx_Init(UART_TypeDef *UARTx);


void UART_Timer_Start(void);
void UART_Timer_Stop(void);
void UART_Timer_Relaod(void);

/*********************************************************************************************************
** 函数名称:  LL_Get_UART_Clk
** 函数功能:  获取UART时钟源
** 输入参数:  无
** 输出参数:  无
** 返回值:    时钟源
*********************************************************************************************************/
u32 LL_Get_UART_Clk(void)
{
    uint32_t clksource = 0;
    uint32_t clkdiv = 0;
    clksource = READ_BIT(CMU->MDLCLKA, CMU_MDLCLKA_UARTSEL);
    clkdiv = (READ_BIT(CMU->MDLCLKA, CMU_MDLCLKA_UARTDIV)) >> CMU_MDLCLKA_UARTDIV_Pos;

    if (clksource == LL_CMU_UARTCLK_SYSCLK)
        clksource  = LL_CMU_GetSysClock() / (LL_CMU_GetSysClkPrescaler() + 1);
    else if (clksource == LL_CMU_UARTCLK_IOCLK)
    {
#ifdef IO_Clock
        clksource  = IO_Clock;
#endif
    }
    else if (clksource == LL_CMU_UARTCLK_IRC16M)
    {
        clksource  = 16000000;
    }
    else if (clksource == LL_CMU_UARTCLK_OSCCLK)
    {
#ifdef 	OSC_Clock
        clksource  = OSC_Clock;
#endif
    }
    else
        clksource  = 16000000;

    return (clksource  >>  clkdiv);
}

/*********************************************************************************************************
** 函数名称:	UART_Timer_Start
** 函数功能:	开启UART超时计时
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UART_Timer_Start(void)
{
    u32 us = 50000;	//50ms计时
    uart_idle_active = 1;
    STIM_Us_Int_Init(us,STM_xUS,STM_xUS_IRQ);
}

/*********************************************************************************************************
** 函数名称:	UART_Timer_Stop
** 函数功能:	关闭超时计时
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UART_Timer_Stop(void)
{
    uart_idle_active = 0;
    STIM_Us_Disable(STM_xUS,STM_xUS_IRQ);
}

/*********************************************************************************************************
** 函数名称:	UART_Timer_Relaod
** 函数功能:	重置超时计时
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UART_Timer_Relaod(void)
{
    STIM_Us_Reload(STM_xUS);
}

/*********************************************************************************************************
** 函数名称: UART_GPIO_Config
** 函数功能: Uart端口设置
** 输入参数: UARTx
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_GPIO_Config(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
        LL_GPIO_SetPinMux(UART0_TX_GPIO, UART0_TX_PIN, GPIO_AF_UART0); //uart0_tx
        LL_GPIO_SetPinMux(UART0_RX_GPIO, UART0_RX_PIN, GPIO_AF_UART0); //uart0_rx
        LL_GPIO_SetPinPull(UART0_TX_GPIO, UART0_TX_PIN, LL_GPIO_PULL_UP);
        LL_GPIO_SetPinPull(UART0_RX_GPIO, UART0_RX_PIN, LL_GPIO_PULL_UP);

    }
    else if (UARTx == UART1)
    {
        LL_GPIO_SetPinMux(UART1_TX_GPIO, UART1_TX_PIN, GPIO_AF_UART1); //uart1_tx
        LL_GPIO_SetPinMux(UART1_RX_GPIO, UART1_RX_PIN, GPIO_AF_UART1); //uart1_rx
        LL_GPIO_SetPinPull(UART1_TX_GPIO, UART1_TX_PIN, LL_GPIO_PULL_UP);
        LL_GPIO_SetPinPull(UART1_RX_GPIO, UART1_RX_PIN, LL_GPIO_PULL_UP);
    }
    else if (UARTx == UART2)
    {
        LL_GPIO_SetPinMux(UART2_TX_GPIO, UART2_TX_PIN, GPIO_AF_UART2); //uart2_tx
        LL_GPIO_SetPinMux(UART2_RX_GPIO, UART2_RX_PIN, GPIO_AF_UART2); //uart2_rx
        LL_GPIO_SetPinPull(UART2_TX_GPIO, UART2_TX_PIN, LL_GPIO_PULL_UP);
        LL_GPIO_SetPinPull(UART2_RX_GPIO, UART2_RX_PIN, LL_GPIO_PULL_UP);
    }
}

/*********************************************************************************************************
** 函数名称: UART_Config
** 函数功能: Uart端口设置
** 输入参数: UARTx
**			 bound
**			 stopbit
**			 parity
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_Config(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity)
{
    LL_UART_InitTypeDef UART_InitStruct;

    UART_InitStruct.BaudRate          = bound;
    UART_InitStruct.Pdsel             = parity;
    UART_InitStruct.StopBits          = stopbit;
    UART_InitStruct.SampleFactor      = LL_UART_SAMPLEFACTOR_4 ;
    UART_InitStruct.TransferDirection = LL_UART_DIRECTION_TX_RX;

    LL_UART_Init(UARTx, UART_InitStruct, LL_Get_UART_Clk());
}


/*********************************************************************************************************
** 函数名称: UARTx_Init
** 函数功能: Uart端口设置
** 输入参数: UARTx
**			 bound
**			 stopbit
**			 parity
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity)
{
    //配置管脚
    UART_GPIO_Config(UARTx);

    LL_UART_DeInit(UARTx);

    LL_UART_SetTransferDir(UARTx, LL_UART_DIRECTION_NONE);
    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXDONE);

    LL_CMU_SetUARTClkSrc(LL_CMU_UARTCLK_IRC16M);		//系统时钟做始终源16/1=16
    LL_CMU_SetUARTClkPrescaler(LL_CMU_REUSEDIV1_DIV1);

    UART_Config(UARTx,bound,stopbit,parity);

    LL_UART_ClearAllFlag(UARTx);
    LL_UART_DisableAllINT(UARTx);
}


/*********************************************************************************************************
** 函数名称:	Uartx_Deinit
** 函数功能:	Uart端口设置
** 输入参数:  UARTx
**			 bound
**			 stopbit
**			 parity
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_Deinit(UART_TypeDef *UARTx)
{
    LL_UART_DeInit(UARTx);

    //配置管脚
    if (UARTx == UART0)
    {
        GPIOPinxConfig(UART0_TX_GPIO, UART0_TX_PIN, Mode_Out_Up);
        GPIOPinxConfig(UART0_RX_GPIO, UART0_RX_PIN, Mode_Out_Up);
        LL_GPIO_ResetOutputPin(UART0_TX_GPIO, UART0_TX_PIN);
        LL_GPIO_ResetOutputPin(UART0_RX_GPIO, UART0_RX_PIN);
    }
    else if (UARTx == UART1)
    {
        GPIOPinxConfig(UART1_TX_GPIO, UART1_TX_PIN, Mode_Out_Up);
        GPIOPinxConfig(UART1_RX_GPIO, UART1_RX_PIN, Mode_Out_Up);
        LL_GPIO_ResetOutputPin(UART1_TX_GPIO, UART1_TX_PIN);
        LL_GPIO_ResetOutputPin(UART1_RX_GPIO, UART1_RX_PIN);
    }
    else if (UARTx == UART2)
    {
        GPIOPinxConfig(UART2_TX_GPIO, UART2_TX_PIN, Mode_Out_Up);
        GPIOPinxConfig(UART2_RX_GPIO, UART2_RX_PIN, Mode_Out_Up);
        LL_GPIO_ResetOutputPin(UART2_TX_GPIO, UART2_TX_PIN);
        LL_GPIO_ResetOutputPin(UART2_RX_GPIO, UART2_RX_PIN);
    }
}


/*********************************************************************************************************
** 函数名称:  uart_tx_dma_init
** 函数功能:  UART TX DMA配置
** 输入参数:  DMA channel,priority,trigSrc
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void __uart_tx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc)
{
    Dma_TcdAttr_t			TcdAttr;
    DmaTcdMinorLoop_t		TcdMinorLoop;
    DmaTcdMajorLoop_t		TcdMajorLoop;
    LL_DMA_TransferConfig	config;

//dma ch0 UARTx tx

    //tcd attribute配置
    TcdAttr.SrcTransferWidth	= DMA_TRANSFERWIDTH_8BIT;   //一次Cycle搬运几个字节
    TcdAttr.DestTransferWidth	= DMA_TRANSFERWIDTH_8BIT;
    TcdAttr.SrcOffset			= 0;                        //小循环内，每次搬运后的地址偏移量,最大+-127，该offset不会对源地址SrcAddress进行操作
    TcdAttr.DestOffset			= 0;                        //小循环内，每次搬运后的地址偏移量,最大+-127，该offset不会对目的地址DstAddress进行操作
    TcdAttr.SrcTransferBurst	= DMA_TRANSFERBURST_SINGLE; //一次搬运几个Cycle
    TcdAttr.DestTransferBurst	= DMA_TRANSFERBURST_SINGLE;
    TcdAttr.Smod				= DMA_MODULO_DISABLE;       //SRC地址回环控制
    TcdAttr.Dmod				= DMA_MODULO_DISABLE;       //DST地址回环控制
    //DMA_Handle1.Init.Tcd.Priority       = DMA_PRIORITY_FIX_0;//固定优先级0

    //minor loop相关参数配置
    //若小循环偏移量打开，则小循环次数BytesNum范围1~1023；若小循环偏移量关闭，则小循环次数BytesNum范围1~2^32-1；
    TcdMinorLoop.MinorLoopBytes = 1;                        //小循环字节次数
    TcdMinorLoop.SmolEn			= ENABLE;                   //tcd2小循环结束SRC地址偏移量使能 //UART发送Buffer
    TcdMinorLoop.DmolEn			= DISABLE;                  //tcd2小循环结束DST地址偏移量使能 //
    TcdMinorLoop.Moff			= 1;                        //小循环之后地址偏移字节为 //MinorLoop.Offset小循环结束地址偏移量

    //major loop相关参数配置
    TcdMajorLoop.MajorLoopCounts	= 0;                    //大循环次数，初始为0，在发送时设置
    TcdMajorLoop.SLastSGA			= 0;                    //大循环结束地址偏移量，源地址SrcAddress会被该offset进行操作
    TcdMajorLoop.DLastSGA			= 0;                    //大循环结束地址偏移量，目的地址DstAddress会被该offset进行操作


    //以下功能不常用
    TcdMinorLoop.MinorLinkEn	= DISABLE;
    TcdMinorLoop.MinorLinkch	= 0xff;

    TcdMajorLoop.MajorLinkEn	= DISABLE;
    TcdMajorLoop.MajorLinkch	= 0xff;
    TcdMajorLoop.TcdScatterEn	= DISABLE;

    config.TcdAttr		= TcdAttr;
    config.TcdMinorLoop = TcdMinorLoop;
    config.TcdMajorLoop = TcdMajorLoop;

    /* Clear channel Reg */
    DMA->CR		&= ~(DMA_CR_HOE | DMA_CR_HALT | DMA_CR_CLM);
    DMA->ERQ	&= ~(0x1 << channel);
    DMA->EEI	&= ~(0x1 << channel);
    DMA->INT	&= ~(0x1 << channel);
    DMA->ERR	&= ~(0x1 << channel);
    DMA->EARS	&= ~(0x1 << channel);
    DMA->DONE	&= ~(0x1 << channel);
    if ( 0 != TcdMinorLoop.Moff )
        DMA->CR |= DMA_CR_EMLM;                           //小循环地址偏移使能
    DMA_SetTransferConfig(channel,&config,(dma_tcd_t *) 0);

    {
        //使能优先级
//        DMA->CR		|= DMA_CR_ERCA;	//即采用轮询仲裁模式

        DMA->CR		&= ~DMA_CR_ERCA;	//采用优先级
        DMA->CHPRI	|= priority << (channel * 4);
    }
    DMAMUX->CHCFG[channel] = trigSrc;
}


/*********************************************************************************************************
** 函数名称:  uart_rx_dma_init
** 函数功能:  UART RX DMA配置
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void __uart_rx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc, const uint32_t transferBytes)
{
    Dma_TcdAttr_t			TcdAttr;
    DmaTcdMinorLoop_t		TcdMinorLoop;
    DmaTcdMajorLoop_t		TcdMajorLoop;
    LL_DMA_TransferConfig	config;
    uint32_t				bytesEachRequest;

//dma ch1 UARTx Rx
    bytesEachRequest	= 1;

    //tcd attribute配置
    TcdAttr.SrcTransferWidth	= DMA_TRANSFERWIDTH_8BIT;               //一次Cycle搬运几个字节
    TcdAttr.DestTransferWidth	= DMA_TRANSFERWIDTH_8BIT;
    TcdAttr.SrcOffset			= 0;                                    //小循环内，每次搬运后的地址偏移量,最大+-127，该offset不会对源地址SrcAddress进行操作
    TcdAttr.DestOffset			= 0;                                    //小循环内，每次搬运后的地址偏移量,最大+-127，该offset不会对目的地址DstAddress进行操作
    TcdAttr.SrcTransferBurst	= DMA_TRANSFERBURST_SINGLE;             //一次搬运几个Cycle
    TcdAttr.DestTransferBurst	= DMA_TRANSFERBURST_SINGLE;
    TcdAttr.Smod				= DMA_MODULO_DISABLE;                   //SRC地址回环控制
    TcdAttr.Dmod				= DMA_MODULO_DISABLE;                   //DST地址回环控制

    //minor loop相关参数配置
    //若小循环偏移量打开，则小循环次数BytesNum范围1~1023；若小循环偏移量关闭，则小循环次数BytesNum范围1~2^32-1；
    TcdMinorLoop.MinorLoopBytes = bytesEachRequest;                     //小循环字节次数
    TcdMinorLoop.SmolEn			= DISABLE;                              //tcd2小循环结束SRC地址偏移量使能 //UART接收RXFIFO
    TcdMinorLoop.DmolEn			= ENABLE;                               //tcd2小循环结束DST地址偏移量使能   //UART接收Buffer
    TcdMinorLoop.Moff			= 1;                                    //小循环之后地址偏移字节 //MinorLoop.Offset小循环结束地址偏移量

    //major loop相关参数配置
    TcdMajorLoop.MajorLoopCounts	= transferBytes / bytesEachRequest; //大循环次数
    TcdMajorLoop.SLastSGA			= 0;                                //大循环结束地址偏移量，源地址SrcAddress会被该offset进行操作
    TcdMajorLoop.DLastSGA			= 0;                                //大循环结束地址偏移量，目的地址DstAddress会被该offset进行操作


    //以下功能不常用
    TcdMinorLoop.MinorLinkEn	= DISABLE;
    TcdMinorLoop.MinorLinkch	= 0xff;

    TcdMajorLoop.MajorLinkEn	= DISABLE;
    TcdMajorLoop.MajorLinkch	= 0xff;
    TcdMajorLoop.TcdScatterEn	= DISABLE;

    config.TcdAttr		= TcdAttr;
    config.TcdMinorLoop = TcdMinorLoop;
    config.TcdMajorLoop = TcdMajorLoop;

    /* Clear channel Reg */
    DMA->CR		&= ~(DMA_CR_HOE | DMA_CR_HALT | DMA_CR_CLM);
    DMA->ERQ	&= ~(0x1 << channel);
    DMA->EEI	&= ~(0x1 << channel);
    DMA->INT	&= ~(0x1 << channel);
    DMA->ERR	&= ~(0x1 << channel);
    DMA->EARS	&= ~(0x1 << channel);
    DMA->DONE	&= ~(0x1 << channel);
    if ( 0 != TcdMinorLoop.Moff )
        DMA->CR |= BIT7;                           //小循环地址偏移使能
    DMA_SetTransferConfig(channel,&config,(dma_tcd_t *) 0);

    {
        //使能优先级
//        DMA->CR		|= DMA_CR_ERCA;	//即采用轮询仲裁模式

        DMA->CR		&= ~DMA_CR_ERCA;	//采用优先级
        DMA->CHPRI	|= priority << (channel * 4);
    }
    DMAMUX->CHCFG[channel] = trigSrc;

    //使能DMA串口接收
//    Uart_Dbg_Rx_DMA_En = 1;
//    UART_RecvBytes_DMA(DMA_UART_DBG,Uart_Dbg_ReBuf,RECV_UART_SIZE);
}

/**
 * @brief  Starts the DMA Transfer.
 * @param  Channel    DMA Channel.
 * @param  SrcAddress   The source memory Buffer address
 * @param  DstAddress   The destination memory Buffer address
 * @param  MajorLoopNum The Number of MajorLoop
 * @retval status
 */
ErrorStatus UART_DMA_SetBuffer(uint32_t Channel, uint32_t SrcAddress, uint32_t DstAddress, uint32_t MajorLoopNum)
{
    /* Check DMA is Free*/
    if (LL_DMA_GET_ACTIVE(Channel)) {
        /* Return error status -busy */
        return (ERROR);
    }

    /* Clear the transfer complete flag */
    LL_DMA_CLEAR_DONE(Channel);

    /* Clear the transfer error flag*/
    LL_DMA_CLEAR_FLAG_ERR(Channel);

    /* Configure Address */
    DMA->TCD[Channel].SADDR = SrcAddress;
    DMA->TCD[Channel].DADDR = DstAddress;

    /* MajorLoop Num*/
    DMA->TCD[Channel].BITER_CITER_ELINKNO = (MajorLoopNum & DMA_WORD5_BITER_Msk) | ((MajorLoopNum  << DMA_WORD5_CITER_Pos) & DMA_WORD5_CITER_Msk);

    if (LL_DMA_TRIG_SOFTWARE != LL_DMA_GET_TRIGSRC(Channel)) {
        /* Enable Reset Trig after Major Loop*/
        DMA->TCD[Channel].CSR |= DMA_WORD6_DREQ;
        /* Enable Trig*/
        DMA->ERQ |= (0x1 << Channel);

//        /* Enable the Peripheral */
//        LL_DMA_MUX_ENABLE(Channel);
    }

    return (SUCCESS);
}

/*********************************************************************************************************
** 函数名称:	UART_COMM_Init
** 函数功能:	uart+中断设置
** 输入参数:  bound:
**			 stopbit:
**			 parity:
**			 idletime:
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity, u32 idletime)
{
    UART_Init(UARTx,bound,stopbit,parity);

    LL_UART_DisableAllINT(UARTx);
    LL_UART_EnableINT(UARTx, LL_UART_RXNEIE);  //rxfifo非空中断
    Uart_Idle_nMs = idletime;

    if (UARTx == UART0)
    {
        NVIC_SetPriority(UART0_IRQn, 1);
        NVIC_EnableIRQ(UART0_IRQn);

        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//清串口缓存
        Uart_Dbg_ReSize = 0;
        Uart_Dbg_Rx_DMA_En = 0;
    }
    else if(UARTx == UART1)
    {
        NVIC_SetPriority(UART1_IRQn, 2);
        NVIC_EnableIRQ(UART1_IRQn);

        ClrLongBuf(Uart_Host_ReBuf,sizeof(Uart_Host_ReBuf));	//清串口缓存
        Uart_Host_ReSize = 0;
        UART_Host_Rx_DMA_En = 0;
    }
    else if (UARTx == UART2)
    {
        NVIC_SetPriority(UART2_IRQn, 2);
        NVIC_EnableIRQ(UART2_IRQn);

        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//清串口缓存
        Uart_Dbg_ReSize = 0;
        Uart_Dbg_Rx_DMA_En = 0;
    }

}

/*********************************************************************************************************
** 函数名称: UART_DMA_COMM_Init
** 函数功能: uart+DMA RX 设置
** 输入参数: UART_TypeDef *UARTx
**			 bound,
**			 stopbit,
**			 parity,
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_DMA_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity)
{
    UART_Init(UARTx,bound,stopbit,parity);

    if (UARTx == UART0)
    {
        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
        Uart_Host_ReSize = 0;

        //DMA配置
        __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_DBG_SIZE);

        LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //关rxfifo非空中断
        LL_UART_ClearFlag(UARTx,LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);

        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
    }
    else if(UARTx == UART1)
    {
//        ClrLongBuf(Uart_Host_ReBuf,sizeof(Uart_Host_ReBuf));	//清串口缓存
//        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
//        Uart_Host_ReSize = 0;

//        //DMA配置
//        __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
//        __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_DBG_SIZE);

//        //使能DMA串口接收
//        UART_Host_Rx_DMA_En = 1;
//        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
    }
    else if (UARTx == UART2)
    {
        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//清串口缓存
        ClrLongBuf(Uart_Dbg_DataBuf,sizeof(Uart_Dbg_DataBuf));	//清串口缓存
        Uart_Dbg_ReSize = 0;

        //DMA配置
        __uart_tx_dma_init(UART_DBG_TX_DMA_CH,UART_DBG_TX_DMA_CH_PRI,UART_DBG_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_DBG_RX_DMA_CH,UART_DBG_RX_DMA_CH_PRI,UART_DBG_RX_DMA_CH_TRIG,UART_DBG_SIZE);

        //使能DMA串口接收
        Uart_Dbg_Rx_DMA_En = 1;

        LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //关rxfifo非空中断
        LL_UART_ClearFlag(UARTx,LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
        LL_UART_EnableINT(UARTx,LL_UART_RXFNEDE);

        UART_RecvBytes_DMA(DMA_UART_DBG,UART_DBG_RX_DMA_CH,Uart_Dbg_DataBuf,UART_DBG_SIZE);
    }
}


/*********************************************************************************************************
** 函数名称:  UART_SendByte
** 函数功能:  uartx发送一个字节
** 输入参数:  UARTx
**			 byte
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_SendByte(UART_TypeDef *UARTx,u8 byte)
{
    while(LL_UART_IsFull_TxFifo(UARTx));	// tx fifo满
    LL_UART_TransmitData8(UARTx,byte);
}

/*********************************************************************************************************
** 函数名称:  UART_RecvByte
** 函数功能:  uartx读取一个字节（FIFO里第一个）
** 输入参数:  UARTx
** 输出参数:  无
** 返回值:    fifo值
*********************************************************************************************************/
u8 UART_RecvByte(UART_TypeDef *UARTx)
{
    while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_RXFIFONE)) {/*spin*/}
    return LL_UART_ReceiveData8(UARTx);
}

/*********************************************************************************************************
** 函数名称:	SendBytes
** 函数功能:	Uartx发送多字节
** 输入参数:	uartx,pSendInfo:发送数据，nSendCount：发送长度
** 输出参数:	无
** 返回值:		无
*********************************************************************************************************/
void UART_SendBytes(UART_TypeDef *UARTx,u8* pSendInfo, u16 nSendCount)
{
    for(u32 i=0; i<nSendCount; i++)
        UART_SendByte(UARTx,pSendInfo[i]);

    while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_TXDONE));
}

/*********************************************************************************************************
** 函数名称:    UART_RecvBytes_DMA
** 函数功能:    UART1发送多字节
** 输入参数:    pSendInfo:发送数据，nSendCount：发送长度
** 输出参数:    无
** 返回值:       无
*********************************************************************************************************/
void UART_RecvBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pRecvInfo,uint16_t nRecvCount)
{
//    while ( !LL_DMA_GET_DONE(channel) &&  LL_DMA_GET_ACTIVE(channel) ) ;     //等待上一次DMA大循环结束done

    LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //关rxfifo非空中断
    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOERR | LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
    LL_UART_EnableINT(UARTx,LL_UART_RXFNEDE);                                                   //开rxfifo非空DMA

//    LL_DMA_Start_IT(channel,(uint32_t) &UARTx->RXFIFO,(uint32_t) pRecvInfo,nRecvCount,LL_DMA_IT_TC);    //
    LL_DMA_Start(channel,(uint32_t) &UARTx->RXFIFO,(uint32_t) pRecvInfo,nRecvCount);    //
}


/*********************************************************************************************************
** 函数名称:    UartDMA_SendBytes
** 函数功能:    UART1发送多字节
** 输入参数:    pSendInfo:发送数据，nSendCount：发送长度，要小于2^15-1
** 输出参数:    无
** 返回值:       无
*********************************************************************************************************/
void UART_SendBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pSendInfo, uint16_t nSendCount, uint8_t int_en)
{
    while ((LL_DMA_GetMajorLoopCiter(channel)>0) || (LL_UART_GetLengthTxFifo(UARTx)>0))	//等待发送FIFO空
    {
//			while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_TXDONE));	//等待上一次发送完成 ;
    }

    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOE | LL_UART_FLAG_TXDONE);
    LL_UART_EnableINT(UARTx,LL_UART_TXFEDE);

    Tx_Cplt_Flag_UART = 1;                           //=0，发送完成

    while ( !LL_DMA_GET_DONE(channel) && LL_DMA_GET_ACTIVE(channel)) ;		//等待上一次DMA大循环结束done

    if ( int_en )
        LL_DMA_Start_IT(channel,(uint32_t) pSendInfo,(uint32_t) &(UARTx->TXFIFO),nSendCount,LL_DMA_IT_TC);  //开DMA完成中断
    else
    {
        LL_DMA_Start(channel,(uint32_t) pSendInfo,(uint32_t) &UARTx->TXFIFO,nSendCount);
//		LL_UART_EnableINT(UARTx, LL_UART_TXDONEIE);          //开UART发送完成中断
    }
}

/*********************************************************************************************************
** 函数名称:  fputc
** 函数功能:
** 输入参数:  ch: [输入/出]
**			 f: [输入/出]
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
int fputc(int ch,FILE *f)
{
    UART_SendByte(UART0,ch);
    return (ch);
}

/*********************************************************************************************************
** 函数名称:	UART_Printf
** 函数功能:	串口2,printf 函数
** 输入参数:	uartx,pSendInfo:发送数据，nSendCount：发送长度
** 输出参数:	无
** 返回值:		无
** 确保一次发送数据不超过USART2_MAX_SEND_LEN字节
*********************************************************************************************************/
void UART_Printf(UART_TypeDef *UARTx,char* fmt,...)
{
    __ALIGNED(8) u8 uart_tx_buf[UART_BUF_SIZE]; 	//发送缓冲,最大USART2_MAX_SEND_LEN字节

    va_list ap;
    va_start(ap,fmt);
    vsprintf((char*)uart_tx_buf,fmt,ap);
    va_end(ap);

    //UART_SendBytes(UARTx,uart_tx_buf,strlen((const char*)uart_tx_buf));
    //dbg通道dma发送
    if(UARTx == UART_DBG)
        UART_SendBytes_DMA(UARTx,UART_DBG_TX_DMA_CH,uart_tx_buf,strlen((const char*)uart_tx_buf),LL_DMA_IT_DISABLE);
    else if(UARTx == UART_HOST)
        UART_SendBytes_DMA(UARTx,UART_HOST_TX_DMA_CH,uart_tx_buf,strlen((const char*)uart_tx_buf),LL_DMA_IT_DISABLE);
}


/* UART0 instance is used. (TX on PF.00, RX on PF.01)*/
/*********************************************************************************************************
** 函数名称:  UART_DBG_Handler
** 函数功能:  UART0中断处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_DBG_Handler(void)
{
    u8 len=0;

    if (LL_UART_GetFlag(UART_DBG, LL_UART_FLAG_RXFIFONE) != RESET)
    {
        if(UART_DBG_LEN < UART_DBG_SIZE)
        {
            UART_Timer_Relaod();
            if((Uart_Dbg_ReSize & UART_RX_STOP) || (Uart_Dbg_ReSize == 0))
            {
                Uart_Dbg_ReSize &= ~UART_RX_STOP;
                UART_Timer_Start();	//5ms计时
            }

            len = LL_UART_GetLengthRxFifo(UART_DBG);
            for(u8 i=0; i<len; i++)
            {
                Uart_Dbg_ReBuf[Uart_Dbg_ReSize] = LL_UART_ReceiveData8(UART_DBG);				//也行GetData=USART1->DR;
                Uart_Dbg_ReSize++;
            }
        }
        else
        {
            len = LL_UART_GetLengthRxFifo(UART_DBG);
            for(u8 i=0; i<len; i++)
            {
                LL_UART_ReceiveData8(UART_DBG);	//将缓存中的数据读掉以免卡死
            }
            Uart_Dbg_ReSize |= UART_RX_STOP;
        }

        LL_UART_ClearAllFlag(UART_DBG);
    }
}

/*********************************************************************************************************
** 函数名称:  UART_HOST_Handler
** 函数功能:  UART1中断处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_HOST_Handler(void)
{
    u8 len=0;

    if (LL_UART_GetFlag(UART_HOST, LL_UART_FLAG_RXFIFONE) != RESET)
    {
        if(UART_HOST_LEN < UART_HOST_SIZE)
        {
            UART_Timer_Relaod();
            if((Uart_Host_ReSize & UART_RX_STOP) || (Uart_Host_ReSize == 0))
            {
                Uart_Host_ReSize &= ~UART_RX_STOP;
                UART_Timer_Start();	//5ms计时
            }

            len = LL_UART_GetLengthRxFifo(UART_HOST);
            for(u8 i=0; i<len; i++)
            {
                Uart_Host_ReBuf[Uart_Host_ReSize] = LL_UART_ReceiveData8(UART_HOST);				//也行GetData=USART1->DR;
                Uart_Host_ReSize++;
            }
        }
        else
        {
            len = LL_UART_GetLengthRxFifo(UART_HOST);
            for(u8 i=0; i<len; i++)
            {
                LL_UART_ReceiveData8(UART_HOST);	//将缓存中的数据读掉以免卡死
            }
            Uart_Host_ReSize |= UART_RX_STOP;
        }

        LL_UART_ClearAllFlag(UART_HOST);
    }
}

/*********************************************************************************************************
** 函数名称:	STIMER_UART_Idle_Handler
** 函数功能:	定时器3中断服务函数,用作UART空闲
** 输入参数:  	无
** 输出参数: 	无
** 返回值:		无
*********************************************************************************************************/
void STIMER_UART_Idle_Handler(void)
{
    if(LL_STIM_IsActiveFlag(ST3)==SET) //溢出中断
    {
        UART_Timer_Stop();			//关闭计时器
        LL_STIM_ClearFlag(ST3);		//清标志

        uint16_t buffer_len = RX_BUFFER_LENGTH - LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH);
        if(uart_last_len > buffer_len ) //收到数据增加了,重置计时
        {
            UART_Timer_Start();
        }
        else
        {
            uart_idle_active=0;
            uart_idle_timeout=1;
        }
    }
}

/*********************************************************************************************************
** 函数名称:  UART_DBG_DMA_Handler
** 函数功能:  UART0 DMA处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_DBG_DMA_Handler(void)
{
}

/*********************************************************************************************************
** 函数名称:  UART_Dbg_RxIsComplete
** 函数功能:  uint32_t TimeOut，间隔TimeOut查询接收数据长度，若两次长度一致，则接收结束
** 输入参数:  uint32_t TimeOut，间隔
** 输出参数:  无
** 返回值:    =0，接收进行中；=1，串口接收完成
*********************************************************************************************************/
u16 UART_Dbg_RxIsComplete(u32 TimeOut)
{
    u16 len = 0;
    u16 ReceiveSize = 0;

    ReceiveSize = UART_DBG_SIZE - LL_DMA_GetMajorLoopCiter(UART_DBG_RX_DMA_CH);

    if ( ReceiveSize > 0 )
    {
        len = ReceiveSize;
        DelayMs(TimeOut);              //延时
        ReceiveSize = UART_DBG_SIZE - LL_DMA_GetMajorLoopCiter(UART_DBG_RX_DMA_CH);

        if ( ReceiveSize == len )  //检查串口数据
        {
            Uart_Dbg_ReSize = ReceiveSize;
            memcpy(Uart_Dbg_ReBuf,Uart_Dbg_DataBuf,Uart_Dbg_ReSize);
            Uart_Dbg_ReSize |= UART_RX_STOP;

            UART_RecvBytes_DMA(UART_DBG,UART_DBG_RX_DMA_CH,Uart_Dbg_DataBuf,UART_DBG_SIZE);
            return (1);                 //串口接收完成
        }
    }
    return (0);                         //串口接收进行中
}

/*********************************************************************************************************
** 函数名称:  Uart_Dbg_RecvData
** 函数功能:  接收串口收到的指令
** 输入参数:  mode: 0,不清零USART2_RX_STA;1,清零USART2_RX_STA;
** 输出参数:  无
** 返回值:    串口接收数据长度
*********************************************************************************************************/
u16 Uart_Dbg_RecvData(u8 mode, u8* rdata, u16 rdlen)
{
    u16 len=0;
    u16 tlen=rdlen;

    if(Uart_Dbg_Rx_DMA_En ==1)
    {
        UART_Dbg_RxIsComplete(1);
    }

    if(Uart_Dbg_ReSize & UART_RX_STOP)	//接收到一次数据了
    {
        len = UART_DBG_LEN;
        memcpy(rdata,Uart_Dbg_ReBuf,len);

        Uart_Dbg_ReBuf[UART_DBG_LEN] = 0;	//添加结束符
        if(mode)
        {
            ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//添加结束符
            Uart_Dbg_ReSize = 0;
        }
        else
        {
            if(tlen>=UART_DBG_LEN)
            {
                tlen=UART_DBG_LEN;
                ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//添加结束符
                Uart_Dbg_ReSize = 0;
            }
            else
            {
                Uart_Dbg_ReSize-=tlen;
                memmove(Uart_Dbg_ReBuf,&Uart_Dbg_ReBuf[tlen],UART_DBG_LEN);
            }
        }
    }
    return len;
}




