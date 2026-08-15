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


#include "delay.h"
#include "board.h"
#include "flash.h"
#include "uart.h"

#if APP_MODE
#include "contact.h"
#endif

#define UART_BUF_SIZE		1000	//用最大的缓存

#define UART_IDLE_MS	DelayMs(5)
#define UART_IDLE_US	DelayUs(300)


const u32 UART_BPS[10]= {2400,4800,9600,19200,38400,57600,115200,256000,512000,921600};
const u32 UART_PARITY[3] = {LL_UART_PDSEL_N_8,LL_UART_PDSEL_O_8,LL_UART_PDSEL_E_8};
const u32 UART_STOPBIT[3] = {LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_2BIT};


u8 Uart_APP_ReBuf[UART_APP_SIZE];   //接收缓冲
u16 Uart_APP_ReSize;

u8 Uart_ID1_ReBuf[UART_ID1_SIZE];   //接收缓冲
u16 Uart_ID1_ReSize;

u8 Uart_SIM_ReBuf[UART_SIM_SIZE];   //接收缓冲
u16 Uart_SIM_ReSize;


uint8_t Uart_APP_Rx_DMA_En = 0;            //关闭DMA串口接收
uint8_t Uart_ID1_Rx_DMA_En = 0;            //关闭DMA串口接收
uint8_t Uart_SIM_Rx_DMA_En = 0;            //关闭DMA串口接收


u8 Uart_APP_RecvData(u8 *ibuf, u16 ilen);
u8 Uart_CT_RecvData(u8 *ibuf, u16 ilen);

void Uart_Init(UART_TypeDef *UARTx,u32 bound, u32 stopbit, u32 parity);
void UART_DMA_Rx_Init(UART_TypeDef *UARTx);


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
** 函数名称: UART_GPIO_EnableTx
** 函数功能: uart 使能TX
** 输入参数: UARTx: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void UART_GPIO_EnableTx(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
        LL_GPIO_SetPinMux(UART0_TX_GPIO, UART0_TX_PIN, GPIO_AF_UART0); //uart0_tx
        LL_GPIO_SetPinPull(UART0_TX_GPIO, UART0_TX_PIN, LL_GPIO_PULL_UP);
    }
    else if (UARTx == UART1)
    {
        LL_GPIO_SetPinMux(UART1_TX_GPIO, UART1_TX_PIN, GPIO_AF_UART1); //uart1_tx
        LL_GPIO_SetPinPull(UART1_TX_GPIO, UART1_TX_PIN, LL_GPIO_PULL_UP);
    }
    else if (UARTx == UART2)
    {
        LL_GPIO_SetPinMux(UART2_TX_GPIO, UART2_TX_PIN, GPIO_AF_UART2); //uart2_tx
        LL_GPIO_SetPinPull(UART2_TX_GPIO, UART2_TX_PIN, LL_GPIO_PULL_UP);
    }
}

/*********************************************************************************************************
** 函数名称: UART_GPIO_EnableRx
** 函数功能: uart 使能RX
** 输入参数: UARTx: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void UART_GPIO_EnableRx(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
        LL_GPIO_SetPinMux(UART0_RX_GPIO, UART0_RX_PIN, GPIO_AF_UART0); //uart0_rx
        LL_GPIO_SetPinPull(UART0_RX_GPIO, UART0_RX_PIN, LL_GPIO_PULL_UP);
    }
    else if (UARTx == UART1)
    {
        LL_GPIO_SetPinMux(UART1_RX_GPIO, UART1_RX_PIN, GPIO_AF_UART1); //uart1_rx
        LL_GPIO_SetPinPull(UART1_RX_GPIO, UART1_RX_PIN, LL_GPIO_PULL_UP);
    }
    else if (UARTx == UART2)
    {
        LL_GPIO_SetPinMux(UART2_RX_GPIO, UART2_RX_PIN, GPIO_AF_UART2); //uart2_rx
        LL_GPIO_SetPinPull(UART2_RX_GPIO, UART2_RX_PIN, LL_GPIO_PULL_UP);
    }
}


/*********************************************************************************************************
** 函数名称: UART_GPIO_DisableTx
** 函数功能: uart tx配为输入io
** 输入参数: UARTx: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void UART_GPIO_DisableTx(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
        GPIOPinxConfig(UART0_TX_GPIO, UART0_TX_PIN,Mode_In_No);
    }
    else if (UARTx == UART1)
    {
        GPIOPinxConfig(UART1_TX_GPIO, UART1_TX_PIN,Mode_In_No);
    }
    else if (UARTx == UART2)
    {
        GPIOPinxConfig(UART2_TX_GPIO, UART2_TX_PIN,Mode_In_No);
    }
}


/*********************************************************************************************************
** 函数名称: UART_GPIO_DisableTx
** 函数功能: uart rx配为输入io
** 输入参数: UARTx: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void UART_GPIO_DisableRx(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
        GPIOPinxConfig(UART0_RX_GPIO, UART0_RX_PIN,Mode_In_No);
    }
    else if (UARTx == UART1)
    {
        GPIOPinxConfig(UART1_RX_GPIO, UART1_RX_PIN,Mode_In_No);
    }
    else if (UARTx == UART2)
    {
        GPIOPinxConfig(UART2_RX_GPIO, UART2_RX_PIN,Mode_In_No);
    }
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
    UART_GPIO_EnableTx(UARTx);
    UART_GPIO_EnableRx(UARTx);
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
    UART_GPIO_DisableTx(UARTx);
    UART_GPIO_DisableRx(UARTx);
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
        DMA->CR		|= DMA_CR_ERCA;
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
        DMA->CR		|= DMA_CR_ERCA;
        DMA->CHPRI	|= priority << (channel * 4);
    }
    DMAMUX->CHCFG[channel] = trigSrc;

    //使能DMA串口接收
//    Uart_Dbg_Rx_DMA_En = 1;
//    UART_RecvBytes_DMA(DMA_UART_DBG,Uart_APP_ReBuf,RECV_UART_SIZE);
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
//        LL_DMA_MUX_ENAID1(Channel);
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
//    Uart_Idle_nMs = idletime;

    if (UARTx == UART0)
    {
        NVIC_SetPriority(UART0_IRQn, 1);
        NVIC_EnableIRQ(UART0_IRQn);

        ClrLongBuf(Uart_APP_ReBuf,sizeof(Uart_APP_ReBuf));	//清串口缓存
        Uart_APP_ReSize = 0;
        Uart_APP_Rx_DMA_En = 0;
    }
    else if(UARTx == UART1)
    {
        NVIC_SetPriority(UART1_IRQn, 2);
        NVIC_EnableIRQ(UART1_IRQn);

        ClrLongBuf(Uart_ID1_ReBuf,sizeof(Uart_ID1_ReBuf));	//清串口缓存
        Uart_ID1_ReSize = 0;
        Uart_ID1_Rx_DMA_En = 0;
    }
    else if (UARTx == UART2)
    {
        NVIC_SetPriority(UART2_IRQn, 2);
        NVIC_EnableIRQ(UART2_IRQn);

        ClrLongBuf(Uart_SIM_ReBuf,sizeof(Uart_SIM_ReBuf));	//清串口缓存
        Uart_SIM_ReSize = 0;
        Uart_SIM_Rx_DMA_En = 0;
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
void UART_DMA_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity,u32 idletime)
{
    UART_Init(UARTx,bound,stopbit,parity);
//    Uart_Idle_nMs = idletime;

    if (UARTx == UART0)
    {
        ClrLongBuf(Uart_APP_ReBuf,sizeof(Uart_APP_ReBuf));	//清串口缓存
        Uart_APP_ReSize = 0;

        //DMA配置
        __uart_tx_dma_init(UART_APP_TX_DMA_CH,UART_APP_TX_DMA_CH_PRI,UART_APP_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_APP_RX_DMA_CH,UART_APP_RX_DMA_CH_PRI,UART_APP_RX_DMA_CH_TRIG,UART_APP_SIZE);

        //使能DMA串口接收
        Uart_APP_Rx_DMA_En = 1;
        UART_RecvBytes_DMA(DMA_UART_APP,UART_APP_RX_DMA_CH,Uart_APP_ReBuf,UART_APP_SIZE);
    }
    else if(UARTx == UART1)
    {
        ClrLongBuf(Uart_ID1_ReBuf,sizeof(Uart_ID1_ReBuf));	//清串口缓存
        Uart_ID1_ReSize = 0;

        //DMA配置
        __uart_tx_dma_init(UART_ID1_TX_DMA_CH,UART_ID1_TX_DMA_CH_PRI,UART_ID1_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_ID1_RX_DMA_CH,UART_ID1_RX_DMA_CH_PRI,UART_ID1_RX_DMA_CH_TRIG,UART_ID1_SIZE);

        //使能DMA串口接收
        Uart_ID1_Rx_DMA_En = 1;
        UART_RecvBytes_DMA(DMA_UART_ID1,UART_ID1_RX_DMA_CH,Uart_ID1_ReBuf,UART_ID1_SIZE);
    }
    else if (UARTx == UART2)
    {
        ClrLongBuf(Uart_SIM_ReBuf,sizeof(Uart_SIM_ReBuf));	//清串口缓存
        Uart_SIM_ReSize = 0;

        //DMA配置
        __uart_tx_dma_init(UART_SIM_TX_DMA_CH,UART_SIM_TX_DMA_CH_PRI,UART_SIM_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_SIM_RX_DMA_CH,UART_SIM_RX_DMA_CH_PRI,UART_SIM_RX_DMA_CH_TRIG,UART_SIM_SIZE);

        //使能DMA串口接收
        Uart_SIM_Rx_DMA_En = 1;
        UART_RecvBytes_DMA(DMA_UART_SIM,UART_SIM_RX_DMA_CH,Uart_SIM_ReBuf,UART_SIM_SIZE);
    }
}

/*********************************************************************************************************
** 函数名称:  SendByte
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

    while(!LL_UART_GetFlag(UARTx,UART_STATUS_TXDONE));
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
    while ( !LL_DMA_GET_DONE(channel) &&  LL_DMA_GET_ACTIVE(channel) ) ;     //等待上一次DMA大循环结束done

    LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //关rxfifo非空中断
    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOERR | LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
    LL_UART_EnableINT(UARTx,LL_UART_RXFNEDE);                                                   //开rxfifo非空DMA

    LL_DMA_Start_IT(channel,(uint32_t) &UARTx->RXFIFO,(uint32_t) pRecvInfo,nRecvCount,LL_DMA_IT_TC);    //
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
    while ((LL_DMA_GetMajorLoopCiter(channel)>0) || (LL_UART_GetLengthTxFifo(UARTx)>0));	//等待发送FIFO空

    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOE | LL_UART_FLAG_TXDONE);
    LL_UART_EnableINT(UARTx,LL_UART_TXFEDE);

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
    __align(8) u8 uart_tx_buf[UART_BUF_SIZE]; 	//发送缓冲,最大USART2_MAX_SEND_LEN字节

    va_list ap;
    va_start(ap,fmt);
    vsprintf((char*)uart_tx_buf,fmt,ap);
    va_end(ap);

    UART_SendBytes(UARTx,uart_tx_buf,strlen((const char*)uart_tx_buf));
}


/* UART0 instance is used. (TX on PF.00, RX on PF.01)*/
/*********************************************************************************************************
** 函数名称:  UART_APP_Handler
** 函数功能:  UART0中断处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_APP_Handler(void)
{
    u8 i,t=0;
    u8 ret=OFF;
    u32 nCount=0;

    if (LL_UART_GetFlag(UART_APP, UART_STATUS_RXFIFONE) != RESET)
    {
        nCount=0;

        do
        {
            t= LL_UART_GetLengthRxFifo(UART_APP);
            for(i=0; i<t; i++)
            {
                Uart_APP_ReBuf[Uart_APP_ReSize] = LL_UART_ReceiveData8(UART_APP);				//也行GetData=USART1->DR;
                Uart_APP_ReSize++;
                nCount = 0;
            }

            ret = Uart_APP_RecvData(Uart_APP_ReBuf,Uart_APP_ReSize);

            if((ret==OFF)&&(Uart_APP_ReSize!=0))
            {
                LL_UART_ClearAllFlag(UART_APP);
                ClrLongBuf(Uart_APP_ReBuf,sizeof(Uart_APP_ReBuf));	//清串口缓存
                Uart_APP_ReSize = 0;
            }
            else if(ret==ON)
            {
                nCount++;
                if(nCount>100000)
                {
                    LL_UART_ClearAllFlag(UART_APP);
                    ClrLongBuf(Uart_APP_ReBuf,sizeof(Uart_APP_ReBuf));	//清串口缓存
                    Uart_APP_ReSize = 0;
                }
            }
        }
        while(ret == ON);
    }
}

/*********************************************************************************************************
** 函数名称:  UART_ID1_Handler
** 函数功能:  UART1中断处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_ID1_Handler(void)
{
    u8 i,t=0;
    u8 ret=OFF;
    u32 nCount=0;

    if (LL_UART_GetFlag(UART_ID1, UART_STATUS_RXFIFONE) != RESET)
    {
        nCount=0;

        do
        {
            t= LL_UART_GetLengthRxFifo(UART_ID1);
            for(i=0; i<t; i++)
            {
                Uart_ID1_ReBuf[Uart_ID1_ReSize] = LL_UART_ReceiveData8(UART_ID1);				//也行GetData=USART1->DR;
                Uart_ID1_ReSize++;
                nCount = 0;
            }

            ret = Uart_CT_RecvData(Uart_ID1_ReBuf,Uart_ID1_ReSize);

            if((ret==OFF)&&(Uart_ID1_ReSize!=0))
            {
                LL_UART_ClearAllFlag(UART_ID1);
                ClrLongBuf(Uart_ID1_ReBuf,sizeof(Uart_ID1_ReBuf));	//清串口缓存
                Uart_ID1_ReSize = 0;
            }
            else if(ret==ON)
            {
                nCount++;
                if(nCount>100000)
                {
                    LL_UART_ClearAllFlag(UART_ID1);
                    ClrLongBuf(Uart_ID1_ReBuf,sizeof(Uart_ID1_ReBuf));	//清串口缓存
                    Uart_ID1_ReSize = 0;
                }
            }
        }
        while(ret == ON);
    }
}

/*********************************************************************************************************
** 函数名称:  UART_SIM_Handler
** 函数功能:  UART2中断处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_SIM_Handler(void)
{
    u8 i,t=0;
    u8 ret=OFF;
    u32 nCount=0;

    if (LL_UART_GetFlag(UART_SIM, UART_STATUS_RXFIFONE) != RESET)
    {
        nCount=0;

        do
        {
            t= LL_UART_GetLengthRxFifo(UART_SIM);
            for(i=0; i<t; i++)
            {
                Uart_SIM_ReBuf[Uart_SIM_ReSize] = LL_UART_ReceiveData8(UART_SIM);				//也行GetData=USART1->DR;
                Uart_SIM_ReSize++;
                nCount = 0;
            }

            ret = Uart_CT_RecvData(Uart_SIM_ReBuf,Uart_SIM_ReSize);

            if((ret==OFF)&&(Uart_SIM_ReSize!=0))
            {
                LL_UART_ClearAllFlag(UART_SIM);
                ClrLongBuf(Uart_SIM_ReBuf,sizeof(Uart_SIM_ReBuf));	//清串口缓存
                Uart_SIM_ReSize = 0;
            }
            else if(ret==ON)
            {
                nCount++;
                if(nCount>100000)
                {
                    LL_UART_ClearAllFlag(UART_SIM);
                    ClrLongBuf(Uart_SIM_ReBuf,sizeof(Uart_SIM_ReBuf));	//清串口缓存
                    Uart_SIM_ReSize = 0;
                }
            }
        }
        while(ret == ON);
    }
}


/*********************************************************************************************************
** 函数名称:  UART_APP_DMA_Handler
** 函数功能:  UART0 DMA处理
** 输入参数:  None
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_APP_DMA_Handler(void)
{
    u16 len = 0;
    u16 ReceiveSize = 0;

    ReceiveSize = UART_APP_SIZE - LL_DMA_GetMajorLoopCiter(UART_APP_RX_DMA_CH);

    if( ReceiveSize > 0 )
    {
        len = ReceiveSize;
        UART_IDLE_US;              //延时,IDLE判定用
        ReceiveSize = UART_APP_SIZE - LL_DMA_GetMajorLoopCiter(UART_APP_RX_DMA_CH);

        if ( ReceiveSize == len )  //检查串口数据,接收完成
        {
            Uart_APP_ReSize = ReceiveSize;
            if(Uart_APP_RecvData(Uart_APP_ReBuf,Uart_APP_ReSize)==OFF)
            {
                ClrLongBuf(Uart_APP_ReBuf,sizeof(Uart_APP_ReBuf));	//清串口缓存
                Uart_APP_ReSize = 0;

                UART_RecvBytes_DMA(UART_APP,UART_APP_RX_DMA_CH,Uart_APP_ReBuf,UART_APP_SIZE);
            }
        }
    }
}

/*********************************************************************************************************
** 函数名称:  UART_ID1_DMA_Handler
** 函数功能:  UART1 DMA处理
** 输入参数:  void
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_ID1_DMA_Handler(u32 idle_delay_ms)
{
    u16 len = 0;
    u16 ReceiveSize = 0;

    ReceiveSize = UART_ID1_SIZE - LL_DMA_GetMajorLoopCiter(UART_ID1_RX_DMA_CH);

    if( ReceiveSize > 0 )
    {
        len = ReceiveSize;
        DelayMs(idle_delay_ms);              //延时,IDLE判定用
        ReceiveSize = UART_ID1_SIZE - LL_DMA_GetMajorLoopCiter(UART_ID1_RX_DMA_CH);

        if ( ReceiveSize == len )  //检查串口数据,接收完成
        {
            Uart_ID1_ReSize = ReceiveSize;
            if(Uart_CT_RecvData(Uart_ID1_ReBuf,Uart_ID1_ReSize)==OFF)
            {
                ClrLongBuf(Uart_ID1_ReBuf,sizeof(Uart_ID1_ReBuf));	//清串口缓存
                Uart_ID1_ReSize = 0;

                UART_RecvBytes_DMA(UART_ID1,UART_ID1_RX_DMA_CH,Uart_ID1_ReBuf,UART_ID1_SIZE);
            }
        }
    }
}

/*********************************************************************************************************
** 函数名称:  UART_SIM_DMA_Handler
** 函数功能:  UART2 DMA处理
** 输入参数:  idle_delay_ms
** 输出参数:  无
** 返回值:    无
*********************************************************************************************************/
void UART_SIM_DMA_Handler(u32 idle_delay_ms)
{
    u16 len = 0;
    u16 ReceiveSize = 0;

    ReceiveSize = UART_SIM_SIZE - LL_DMA_GetMajorLoopCiter(UART_SIM_RX_DMA_CH);

    if( ReceiveSize > 0 )
    {
        len = ReceiveSize;
        DelayMs(idle_delay_ms);              //延时,IDLE判定用
        ReceiveSize = UART_SIM_SIZE - LL_DMA_GetMajorLoopCiter(UART_SIM_RX_DMA_CH);

        if ( ReceiveSize == len )  //检查串口数据,接收完成
        {
            Uart_SIM_ReSize = ReceiveSize;

            if(Uart_CT_RecvData(Uart_SIM_ReBuf,Uart_SIM_ReSize)==OFF)
            {
                ClrLongBuf(Uart_SIM_ReBuf,sizeof(Uart_SIM_ReBuf));	//清串口缓存
                Uart_SIM_ReSize = 0;
                UART_RecvBytes_DMA(UART_SIM,UART_SIM_RX_DMA_CH,Uart_SIM_ReBuf,UART_SIM_SIZE);
            }
        }
    }
}


/*********************************************************************************************************
** 输入参数:   Uart_APP_RecvData
** 函数功能:    查询串口收到的数据，并作出判断处理
** 输入参数:    无
** 输出参数:    无
** 返回值:     	ON还有数据要接收;OFF结束该次接收
*********************************************************************************************************/
u8 Uart_APP_RecvData(u8 *ibuf, u16 ilen)
{
    u32 tmplen = 0;
    //开始处理接受数据

    switch(ibuf[0])
    {
    case DLE:
        if(ilen == 1)		//收到握手信号
        {
            UART_SendBytes(UART_APP,(u8*)"\x10",1);
        }
        else if(ilen == 2)
        {
            if(ibuf[1]==0x00)
            {
                UART_SendBytes(UART_APP,(u8*)"\x10\x00",2);
                DelayMs(5);
                UART_DMA_COMM_Init(UART_APP,115200,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8,1);
            }
            else if(ibuf[1]==0x01)
            {
                UART_SendBytes(UART_APP,(u8*)"\x10\x01",2);
                DelayMs(5);
                UART_DMA_COMM_Init(UART_APP,230400,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8,1);
            }
            else if(ibuf[1]==0x02)
            {
                UART_SendBytes(UART_APP,(u8*)"\x10\x02",2);
                DelayMs(5);
                UART_DMA_COMM_Init(UART_APP,460800,LL_UART_STOPSEL_1BIT,LL_UART_PDSEL_N_8,1);
            }
        }
        return OFF;

    case STX:		//接受的指令格式	(stx seq len0 len1 cla ins pid p data bcc etx)
        if(ilen>=4)
        {
            tmplen = ibuf[3] + ((u16)ibuf[4]<<8) + 7;

            if(ilen >= tmplen)
            {
                if(ibuf[tmplen-1] == ETX)		//收到完整数据
                {
                    memcpy(CmdBuf,ibuf,tmplen);
                    CmdLen = tmplen;

                    g_bConnStatus = COMM_UART;
                    cmd_data_in = ON;			//标志uart1有指令数据
                    return OFF;
                }
                else
                {
                    return OFF;
                }
            }
            else if(tmplen > BUF_LENTH)
            {
                return OFF;
            }
        }
        return ON;

    default:			//无效首字节数据，直接扔掉
        return OFF;
    }
}

/*********************************************************************************************************
** 输入参数:   Uart_CT_RecvData
** 函数功能:    查询ct串口收到的数据，并作出判断处理
** 输入参数:    无
** 输出参数:    无
** 返回值:     	ON还有数据要接收;OFF结束该次接收
*********************************************************************************************************/
u8 Uart_CT_RecvData(u8 *ibuf, u16 ilen)
{
#if APP_MODE
    CtDataLen = ilen;
    memcpy(CtDataBuf,ibuf,ilen);
#endif
    return OFF;
}





