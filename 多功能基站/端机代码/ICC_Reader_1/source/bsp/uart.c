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

uint8_t Uart_Dbg_Rx_DMA_En = 0;            //�ر�DMA���ڽ���
uint8_t UART_Host_Rx_DMA_En = 0;            //�ر�DMA���ڽ���
uint8_t	Tx_Cplt_Flag_UART	= 0;        //=0���������


const u32 UART_BPS[10]= {2400,4800,9600,19200,38400,57600,115200,230400,460800,921600};
const u32 UART_PARITY[3] = {LL_UART_PDSEL_N_8,LL_UART_PDSEL_O_8,LL_UART_PDSEL_E_8};
const u32 UART_STOPBIT[3] = {LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_1BIT,LL_UART_STOPSEL_2BIT};

u32 Uart_Idle_nMs = 5;

u8 Uart_Dbg_ReBuf[UART_DBG_SIZE]= {0};  	//���ջ���
u8 Uart_Dbg_DataBuf[UART_DBG_SIZE]= {0};  	//DMA���ݽ��ջ���
u16 Uart_Dbg_ReSize = 0;

u8 Uart_Host_ReBuf[UART_HOST_SIZE]= {0};  	//���ջ���
u8 Uart_Host_DataBuf[UART_HOST_SIZE]= {0};  //DMA���ݽ��ջ���
u32 Uart_Host_ReSize = 0;

void Uart_Init(UART_TypeDef *UARTx,u32 bound, u32 stopbit, u32 parity);
void UART_DMA_Rx_Init(UART_TypeDef *UARTx);


void UART_Timer_Start(void);
void UART_Timer_Stop(void);
void UART_Timer_Relaod(void);

/*********************************************************************************************************
** ��������:  LL_Get_UART_Clk
** ��������:  ��ȡUARTʱ��Դ
** �������:  ��
** �������:  ��
** ����ֵ:    ʱ��Դ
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
** ��������:	UART_Timer_Start
** ��������:	����UART��ʱ��ʱ
** �������:    ��
** �������:    ��
** ����ֵ:      ��
*********************************************************************************************************/
void UART_Timer_Start(void)
{
    u32 us = 5000;	//5ms��ʱ
    STIM_Us_Int_Init(us,STM_xUS,STM_xUS_IRQ);
}

/*********************************************************************************************************
** ��������:	UART_Timer_Stop
** ��������:	�رճ�ʱ��ʱ
** �������:    ��
** �������:    ��
** ����ֵ:      ��
*********************************************************************************************************/
void UART_Timer_Stop(void)
{
    STIM_Us_Disable(STM_xUS,STM_xUS_IRQ);
}

/*********************************************************************************************************
** ��������:	UART_Timer_Relaod
** ��������:	���ó�ʱ��ʱ
** �������:    ��
** �������:    ��
** ����ֵ:      ��
*********************************************************************************************************/
void UART_Timer_Relaod(void)
{
    STIM_Us_Reload(STM_xUS);
}

/*********************************************************************************************************
** ��������: UART_GPIO_Config
** ��������: Uart�˿�����
** �������: UARTx
** �������:  ��
** ����ֵ:    ��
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
** ��������: UART_Config
** ��������: Uart�˿�����
** �������: UARTx
**			 bound
**			 stopbit
**			 parity
** �������:  ��
** ����ֵ:    ��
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
** ��������: UARTx_Init
** ��������: Uart�˿�����
** �������: UARTx
**			 bound
**			 stopbit
**			 parity
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity)
{
    //���ùܽ�
    UART_GPIO_Config(UARTx);

    LL_UART_DeInit(UARTx);

    LL_UART_SetTransferDir(UARTx, LL_UART_DIRECTION_NONE);
    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXDONE);

    LL_CMU_SetUARTClkSrc(LL_CMU_UARTCLK_IRC16M);		//ϵͳʱ����ʼ��Դ16/1=16
    LL_CMU_SetUARTClkPrescaler(LL_CMU_REUSEDIV1_DIV1);

    UART_Config(UARTx,bound,stopbit,parity);

    LL_UART_ClearAllFlag(UARTx);
    LL_UART_DisableAllINT(UARTx);
}


/*********************************************************************************************************
** ��������:	Uartx_Deinit
** ��������:	Uart�˿�����
** �������:  UARTx
**			 bound
**			 stopbit
**			 parity
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_Deinit(UART_TypeDef *UARTx)
{
    LL_UART_DeInit(UARTx);

    //���ùܽ�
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
** ��������:  uart_tx_dma_init
** ��������:  UART TX DMA����
** �������:  DMA channel,priority,trigSrc
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void __uart_tx_dma_init(uint32_t channel, uint32_t priority, uint32_t trigSrc)
{
    Dma_TcdAttr_t			TcdAttr;
    DmaTcdMinorLoop_t		TcdMinorLoop;
    DmaTcdMajorLoop_t		TcdMajorLoop;
    LL_DMA_TransferConfig	config;

//dma ch0 UARTx tx

    //tcd attribute����
    TcdAttr.SrcTransferWidth	= DMA_TRANSFERWIDTH_8BIT;   //һ��Cycle���˼����ֽ�
    TcdAttr.DestTransferWidth	= DMA_TRANSFERWIDTH_8BIT;
    TcdAttr.SrcOffset			= 0;                        //Сѭ���ڣ�ÿ�ΰ��˺�ĵ�ַƫ����,���+-127����offset�����Դ��ַSrcAddress���в���
    TcdAttr.DestOffset			= 0;                        //Сѭ���ڣ�ÿ�ΰ��˺�ĵ�ַƫ����,���+-127����offset�����Ŀ�ĵ�ַDstAddress���в���
    TcdAttr.SrcTransferBurst	= DMA_TRANSFERBURST_SINGLE; //һ�ΰ��˼���Cycle
    TcdAttr.DestTransferBurst	= DMA_TRANSFERBURST_SINGLE;
    TcdAttr.Smod				= DMA_MODULO_DISABLE;       //SRC��ַ�ػ�����
    TcdAttr.Dmod				= DMA_MODULO_DISABLE;       //DST��ַ�ػ�����
    //DMA_Handle1.Init.Tcd.Priority       = DMA_PRIORITY_FIX_0;//�̶����ȼ�0

    //minor loop��ز�������
    //��Сѭ��ƫ�����򿪣���Сѭ������BytesNum��Χ1~1023����Сѭ��ƫ�����رգ���Сѭ������BytesNum��Χ1~2^32-1��
    TcdMinorLoop.MinorLoopBytes = 1;                        //Сѭ���ֽڴ���
    TcdMinorLoop.SmolEn			= ENABLE;                   //tcd2Сѭ������SRC��ַƫ����ʹ�� //UART����Buffer
    TcdMinorLoop.DmolEn			= DISABLE;                  //tcd2Сѭ������DST��ַƫ����ʹ�� //
    TcdMinorLoop.Moff			= 1;                        //Сѭ��֮���ַƫ���ֽ�Ϊ //MinorLoop.OffsetСѭ��������ַƫ����

    //major loop��ز�������
    TcdMajorLoop.MajorLoopCounts	= 0;                    //��ѭ����������ʼΪ0���ڷ���ʱ����
    TcdMajorLoop.SLastSGA			= 0;                    //��ѭ��������ַƫ������Դ��ַSrcAddress�ᱻ��offset���в���
    TcdMajorLoop.DLastSGA			= 0;                    //��ѭ��������ַƫ������Ŀ�ĵ�ַDstAddress�ᱻ��offset���в���


    //���¹��ܲ�����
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
        DMA->CR |= DMA_CR_EMLM;                           //Сѭ����ַƫ��ʹ��
    DMA_SetTransferConfig(channel,&config,(dma_tcd_t *) 0);

    {
        //ʹ�����ȼ�
//        DMA->CR		|= DMA_CR_ERCA;	//��������ѯ�ٲ�ģʽ
		
		DMA->CR		&= ~DMA_CR_ERCA;	//�������ȼ�
        DMA->CHPRI	|= priority << (channel * 4);
    }
    DMAMUX->CHCFG[channel] = trigSrc;
}


/*********************************************************************************************************
** ��������:  uart_rx_dma_init
** ��������:  UART RX DMA����
** �������:  None
** �������:  ��
** ����ֵ:    ��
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

    //tcd attribute����
    TcdAttr.SrcTransferWidth	= DMA_TRANSFERWIDTH_8BIT;               //һ��Cycle���˼����ֽ�
    TcdAttr.DestTransferWidth	= DMA_TRANSFERWIDTH_8BIT;
    TcdAttr.SrcOffset			= 0;                                    //Сѭ���ڣ�ÿ�ΰ��˺�ĵ�ַƫ����,���+-127����offset�����Դ��ַSrcAddress���в���
    TcdAttr.DestOffset			= 0;                                    //Сѭ���ڣ�ÿ�ΰ��˺�ĵ�ַƫ����,���+-127����offset�����Ŀ�ĵ�ַDstAddress���в���
    TcdAttr.SrcTransferBurst	= DMA_TRANSFERBURST_SINGLE;             //һ�ΰ��˼���Cycle
    TcdAttr.DestTransferBurst	= DMA_TRANSFERBURST_SINGLE;
    TcdAttr.Smod				= DMA_MODULO_DISABLE;                   //SRC��ַ�ػ�����
    TcdAttr.Dmod				= DMA_MODULO_DISABLE;                   //DST��ַ�ػ�����

    //minor loop��ز�������
    //��Сѭ��ƫ�����򿪣���Сѭ������BytesNum��Χ1~1023����Сѭ��ƫ�����رգ���Сѭ������BytesNum��Χ1~2^32-1��
    TcdMinorLoop.MinorLoopBytes = bytesEachRequest;                     //Сѭ���ֽڴ���
    TcdMinorLoop.SmolEn			= DISABLE;                              //tcd2Сѭ������SRC��ַƫ����ʹ�� //UART����RXFIFO
    TcdMinorLoop.DmolEn			= ENABLE;                               //tcd2Сѭ������DST��ַƫ����ʹ��   //UART����Buffer
    TcdMinorLoop.Moff			= 1;                                    //Сѭ��֮���ַƫ���ֽ� //MinorLoop.OffsetСѭ��������ַƫ����

    //major loop��ز�������
    TcdMajorLoop.MajorLoopCounts	= transferBytes / bytesEachRequest; //��ѭ������
    TcdMajorLoop.SLastSGA			= 0;                                //��ѭ��������ַƫ������Դ��ַSrcAddress�ᱻ��offset���в���
    TcdMajorLoop.DLastSGA			= 0;                                //��ѭ��������ַƫ������Ŀ�ĵ�ַDstAddress�ᱻ��offset���в���


    //���¹��ܲ�����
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
        DMA->CR |= BIT7;                           //Сѭ����ַƫ��ʹ��
    DMA_SetTransferConfig(channel,&config,(dma_tcd_t *) 0);

    {
        //ʹ�����ȼ�
//        DMA->CR		|= DMA_CR_ERCA;	//��������ѯ�ٲ�ģʽ
		
		DMA->CR		&= ~DMA_CR_ERCA;	//�������ȼ�
        DMA->CHPRI	|= priority << (channel * 4);
    }
    DMAMUX->CHCFG[channel] = trigSrc;

    //ʹ��DMA���ڽ���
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
** ��������:	UART_COMM_Init
** ��������:	uart+�ж�����
** �������:  bound:
**			 stopbit:
**			 parity:
**			 idletime:
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity, u32 idletime)
{
    UART_Init(UARTx,bound,stopbit,parity);

    LL_UART_DisableAllINT(UARTx);
    LL_UART_EnableINT(UARTx, LL_UART_RXNEIE);  //rxfifo�ǿ��ж�
    Uart_Idle_nMs = idletime;

    if (UARTx == UART0)
    {
        NVIC_SetPriority(UART0_IRQn, 1);
        NVIC_EnableIRQ(UART0_IRQn);

        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//�崮�ڻ���
        Uart_Dbg_ReSize = 0;
        Uart_Dbg_Rx_DMA_En = 0;
    }
    else if(UARTx == UART1)
    {
        NVIC_SetPriority(UART1_IRQn, 2);
        NVIC_EnableIRQ(UART1_IRQn);

        ClrLongBuf(Uart_Host_ReBuf,sizeof(Uart_Host_ReBuf));	//�崮�ڻ���
        Uart_Host_ReSize = 0;
        UART_Host_Rx_DMA_En = 0;
    }
    else if (UARTx == UART2)
    {
        NVIC_SetPriority(UART2_IRQn, 2);
        NVIC_EnableIRQ(UART2_IRQn);

        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//�崮�ڻ���
        Uart_Dbg_ReSize = 0;
        Uart_Dbg_Rx_DMA_En = 0;
    }

}

/*********************************************************************************************************
** ��������: UART_DMA_COMM_Init
** ��������: uart+DMA RX ����
** �������: UART_TypeDef *UARTx
**			 bound,
**			 stopbit,
**			 parity,
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_DMA_COMM_Init(UART_TypeDef *UARTx, u32 bound, u32 stopbit, u32 parity)
{
    UART_Init(UARTx,bound,stopbit,parity);

    if (UARTx == UART0)
    {
        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//�崮�ڻ���
        Uart_Host_ReSize = 0;

        //DMA����
        __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_DBG_SIZE);

        LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //��rxfifo�ǿ��ж�
        LL_UART_ClearFlag(UARTx,LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);

        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
    }
    else if(UARTx == UART1)
    {
//        ClrLongBuf(Uart_Host_ReBuf,sizeof(Uart_Host_ReBuf));	//�崮�ڻ���
//        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//�崮�ڻ���
//        Uart_Host_ReSize = 0;

//        //DMA����
//        __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
//        __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_DBG_SIZE);

//        //ʹ��DMA���ڽ���
//        UART_Host_Rx_DMA_En = 1;
//        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
    }
    else if (UARTx == UART2)
    {
        ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//�崮�ڻ���
        ClrLongBuf(Uart_Dbg_DataBuf,sizeof(Uart_Dbg_DataBuf));	//�崮�ڻ���
        Uart_Dbg_ReSize = 0;

        //DMA����
        __uart_tx_dma_init(UART_DBG_TX_DMA_CH,UART_DBG_TX_DMA_CH_PRI,UART_DBG_TX_DMA_CH_TRIG);
        __uart_rx_dma_init(UART_DBG_RX_DMA_CH,UART_DBG_RX_DMA_CH_PRI,UART_DBG_RX_DMA_CH_TRIG,UART_DBG_SIZE);

        //ʹ��DMA���ڽ���
        Uart_Dbg_Rx_DMA_En = 1;

        LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //��rxfifo�ǿ��ж�
        LL_UART_ClearFlag(UARTx,LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
        LL_UART_EnableINT(UARTx,LL_UART_RXFNEDE);

        UART_RecvBytes_DMA(DMA_UART_DBG,UART_DBG_RX_DMA_CH,Uart_Dbg_DataBuf,UART_DBG_SIZE);
    }
}


/*********************************************************************************************************
** ��������:  UART_SendByte
** ��������:  uartx����һ���ֽ�
** �������:  UARTx
**			 byte
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_SendByte(UART_TypeDef *UARTx,u8 byte)
{
    while(LL_UART_IsFull_TxFifo(UARTx));	// tx fifo��
    LL_UART_TransmitData8(UARTx,byte);
}

/*********************************************************************************************************
** ��������:  UART_RecvByte
** ��������:  uartx��ȡһ���ֽڣ�FIFO���һ����
** �������:  UARTx
** �������:  ��
** ����ֵ:    fifoֵ
*********************************************************************************************************/
u8 UART_RecvByte(UART_TypeDef *UARTx)
{
    while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_RXFIFONE)) {/*spin*/}
    return LL_UART_ReceiveData8(UARTx);
}

/*********************************************************************************************************
** ��������:	SendBytes
** ��������:	Uartx���Ͷ��ֽ�
** �������:	uartx,pSendInfo:�������ݣ�nSendCount�����ͳ���
** �������:	��
** ����ֵ:		��
*********************************************************************************************************/
void UART_SendBytes(UART_TypeDef *UARTx,u8* pSendInfo, u16 nSendCount)
{
    for(u32 i=0; i<nSendCount; i++)
        UART_SendByte(UARTx,pSendInfo[i]);

    while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_TXDONE));
}

/*********************************************************************************************************
** ��������:    UART_RecvBytes_DMA
** ��������:    UART1���Ͷ��ֽ�
** �������:    pSendInfo:�������ݣ�nSendCount�����ͳ���
** �������:    ��
** ����ֵ:       ��
*********************************************************************************************************/
void UART_RecvBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pRecvInfo,uint16_t nRecvCount)
{
//    while ( !LL_DMA_GET_DONE(channel) &&  LL_DMA_GET_ACTIVE(channel) ) ;     //�ȴ���һ��DMA��ѭ������done

    LL_UART_DisableINT(UARTx,LL_UART_RXNEIE);                                                   //��rxfifo�ǿ��ж�
    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOERR | LL_UART_FLAG_RXFIFOERR | LL_UART_FLAG_FERR | LL_UART_FLAG_PERR);
    LL_UART_EnableINT(UARTx,LL_UART_RXFNEDE);                                                   //��rxfifo�ǿ�DMA

//    LL_DMA_Start_IT(channel,(uint32_t) &UARTx->RXFIFO,(uint32_t) pRecvInfo,nRecvCount,LL_DMA_IT_TC);    //
    LL_DMA_Start(channel,(uint32_t) &UARTx->RXFIFO,(uint32_t) pRecvInfo,nRecvCount);    //
}


/*********************************************************************************************************
** ��������:    UartDMA_SendBytes
** ��������:    UART1���Ͷ��ֽ�
** �������:    pSendInfo:�������ݣ�nSendCount�����ͳ��ȣ�ҪС��2^15-1
** �������:    ��
** ����ֵ:       ��
*********************************************************************************************************/
void UART_SendBytes_DMA(UART_TypeDef *UARTx, uint32_t channel, uint8_t* pSendInfo, uint16_t nSendCount, uint8_t int_en)
{
    while ((LL_DMA_GetMajorLoopCiter(channel)>0) || (LL_UART_GetLengthTxFifo(UARTx)>0))	//�ȴ�����FIFO��
    {
//			while(!LL_UART_GetFlag(UARTx,LL_UART_FLAG_TXDONE));	//�ȴ���һ�η������ ;
    }

    LL_UART_ClearFlag(UARTx,LL_UART_FLAG_TXFIFOE | LL_UART_FLAG_TXDONE);
    LL_UART_EnableINT(UARTx,LL_UART_TXFEDE);

    Tx_Cplt_Flag_UART = 1;                           //=0���������

    while ( !LL_DMA_GET_DONE(channel) && LL_DMA_GET_ACTIVE(channel)) ;		//�ȴ���һ��DMA��ѭ������done

    if ( int_en )
        LL_DMA_Start_IT(channel,(uint32_t) pSendInfo,(uint32_t) &(UARTx->TXFIFO),nSendCount,LL_DMA_IT_TC);  //��DMA����ж�
    else
    {
        LL_DMA_Start(channel,(uint32_t) pSendInfo,(uint32_t) &UARTx->TXFIFO,nSendCount);
//		LL_UART_EnableINT(UARTx, LL_UART_TXDONEIE);          //��UART��������ж�
    }
}

/*********************************************************************************************************
** ��������:  fputc
** ��������:
** �������:  ch: [����/��]
**			 f: [����/��]
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
int fputc(int ch,FILE *f)
{
    UART_SendByte(UART0,ch);
    return (ch);
}

/*********************************************************************************************************
** ��������:	UART_Printf
** ��������:	����2,printf ����
** �������:	uartx,pSendInfo:�������ݣ�nSendCount�����ͳ���
** �������:	��
** ����ֵ:		��
** ȷ��һ�η������ݲ�����USART2_MAX_SEND_LEN�ֽ�
*********************************************************************************************************/
void UART_Printf(UART_TypeDef *UARTx,char* fmt,...)
{
    __ALIGNED(8) u8 uart_tx_buf[UART_BUF_SIZE]; 	//���ͻ���,���USART2_MAX_SEND_LEN�ֽ�

    va_list ap;
    va_start(ap,fmt);
    vsprintf((char*)uart_tx_buf,fmt,ap);
    va_end(ap);

    //UART_SendBytes(UARTx,uart_tx_buf,strlen((const char*)uart_tx_buf));
    //dbgͨ��dma����
    if(UARTx == UART_DBG)
        UART_SendBytes(UARTx, uart_tx_buf,
                       (u16)strlen((const char*)uart_tx_buf));
    else if(UARTx == UART_HOST)
        UART_SendBytes_DMA(UARTx,UART_HOST_TX_DMA_CH,uart_tx_buf,
                           strlen((const char*)uart_tx_buf),LL_DMA_IT_DISABLE);}


/* UART0 instance is used. (TX on PF.00, RX on PF.01)*/
/*********************************************************************************************************
** ��������:  UART_DBG_Handler
** ��������:  UART0�жϴ���
** �������:  None
** �������:  ��
** ����ֵ:    ��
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
                UART_Timer_Start();	//5ms��ʱ
            }

            len = LL_UART_GetLengthRxFifo(UART_DBG);
            for(u8 i=0; i<len; i++)
            {
                Uart_Dbg_ReBuf[Uart_Dbg_ReSize] = LL_UART_ReceiveData8(UART_DBG);				//Ҳ��GetData=USART1->DR;
                Uart_Dbg_ReSize++;
            }
        }
        else
        {
            len = LL_UART_GetLengthRxFifo(UART_DBG);
            for(u8 i=0; i<len; i++)
            {
                LL_UART_ReceiveData8(UART_DBG);	//�������е����ݶ������⿨��
            }
            Uart_Dbg_ReSize |= UART_RX_STOP;
        }

        LL_UART_ClearAllFlag(UART_DBG);
    }
}

/*********************************************************************************************************
** ��������:  UART_HOST_Handler
** ��������:  UART1�жϴ���
** �������:  None
** �������:  ��
** ����ֵ:    ��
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
                UART_Timer_Start();	//5ms��ʱ
            }

            len = LL_UART_GetLengthRxFifo(UART_HOST);
            for(u8 i=0; i<len; i++)
            {
                Uart_Host_ReBuf[Uart_Host_ReSize] = LL_UART_ReceiveData8(UART_HOST);				//Ҳ��GetData=USART1->DR;
                Uart_Host_ReSize++;
            }
        }
        else
        {
            len = LL_UART_GetLengthRxFifo(UART_HOST);
            for(u8 i=0; i<len; i++)
            {
                LL_UART_ReceiveData8(UART_HOST);	//�������е����ݶ������⿨��
            }
            Uart_Host_ReSize |= UART_RX_STOP;
        }

        LL_UART_ClearAllFlag(UART_HOST);
    }
}

/*********************************************************************************************************
** ��������:	STIMER_UART_Idle_Handler
** ��������:	��ʱ��3�жϷ�����,����UART����
** �������:  	��
** �������: 	��
** ����ֵ:		��
*********************************************************************************************************/
void STIMER_UART_Idle_Handler(void)
{
    if(LL_STIM_IsActiveFlag(ST3)==SET) //����ж�
    {
        if(UART_DBG_LEN>0)
        {
            Uart_Dbg_ReSize |= UART_RX_STOP;	//��ǽ������
        }
        if(UART_HOST_LEN>0)
        {
            Uart_Host_ReSize |= UART_RX_STOP;	//��ǽ������
        }

        UART_Timer_Stop();			//�رռ�ʱ��
        LL_STIM_ClearFlag(ST3);		//���־
    }
}

/*********************************************************************************************************
** ��������:  UART_DBG_DMA_Handler
** ��������:  UART0 DMA����
** �������:  None
** �������:  ��
** ����ֵ:    ��
*********************************************************************************************************/
void UART_DBG_DMA_Handler(void)
{
}

/*********************************************************************************************************
** ��������:  UART_Dbg_RxIsComplete
** ��������:  uint32_t TimeOut�����TimeOut��ѯ�������ݳ��ȣ������γ���һ�£�����ս���
** �������:  uint32_t TimeOut�����
** �������:  ��
** ����ֵ:    =0�����ս����У�=1�����ڽ������
*********************************************************************************************************/
u16 UART_Dbg_RxIsComplete(u32 TimeOut)
{
    u16 len = 0;
    u16 ReceiveSize = 0;

    ReceiveSize = UART_DBG_SIZE - LL_DMA_GetMajorLoopCiter(UART_DBG_RX_DMA_CH);

    if ( ReceiveSize > 0 )
    {
        len = ReceiveSize;
        DelayMs(TimeOut);              //��ʱ
        ReceiveSize = UART_DBG_SIZE - LL_DMA_GetMajorLoopCiter(UART_DBG_RX_DMA_CH);

        if ( ReceiveSize == len )  //��鴮������
        {
            Uart_Dbg_ReSize = ReceiveSize;
            memcpy(Uart_Dbg_ReBuf,Uart_Dbg_DataBuf,Uart_Dbg_ReSize);
            Uart_Dbg_ReSize |= UART_RX_STOP;

            UART_RecvBytes_DMA(UART_DBG,UART_DBG_RX_DMA_CH,Uart_Dbg_DataBuf,UART_DBG_SIZE);
            return (1);                 //���ڽ������
        }
    }
    return (0);                         //���ڽ��ս�����
}

/*********************************************************************************************************
** ��������:  Uart_Dbg_RecvData
** ��������:  ���մ����յ���ָ��
** �������:  mode: 0,������USART2_RX_STA;1,����USART2_RX_STA;
** �������:  ��
** ����ֵ:    ���ڽ������ݳ���
*********************************************************************************************************/
u16 Uart_Dbg_RecvData(u8 mode, u8* rdata, u16 rdlen)
{
    u16 len=0;
    u16 tlen=rdlen;

    if(Uart_Dbg_Rx_DMA_En ==1)
    {
        UART_Dbg_RxIsComplete(1);
    }

    if(Uart_Dbg_ReSize & UART_RX_STOP)	//���յ�һ��������
    {
        len = UART_DBG_LEN;
        memcpy(rdata,Uart_Dbg_ReBuf,len);

        Uart_Dbg_ReBuf[UART_DBG_LEN] = 0;	//��ӽ�����
        if(mode)
        {
            ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//��ӽ�����
            Uart_Dbg_ReSize = 0;
        }
        else
        {
            if(tlen>=UART_DBG_LEN)
            {
                tlen=UART_DBG_LEN;
                ClrLongBuf(Uart_Dbg_ReBuf,sizeof(Uart_Dbg_ReBuf));	//��ӽ�����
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




