
/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : fmse.c
* Version    : v1.0
* Author     :
* Date       : 2024-01-08
* Description:
*******************************************************************************/

#include <mac.h>

#define SPI_TIMEOUT 2000
static unsigned char se_enable = 0;


#if defined(SUPPORT_29K) && GB_SECCOMM

struct macops* fmse_macops;

uint32_t TPower, TWait, Trst, Tgard, Tssn, Tcmd, Tcwt, Trcwt, Tend, Tframe;
uint8_t  Polar, Phase, ClkFreq, GpioReady;


extern uint32_t ReadStr(uint8_t *buf, uint32_t len);
static void CsDownUp(void);
static void CsUpDown(void);
static void CsUp(void);
static void CsDown(void);
extern uint32_t GetStatusBase(uint8_t *buf);

extern void LL_SPIx_Init(SPI_TypeDef *SPIx, LL_SPI_InitParamTypeDef *SPI_InitParamStruct);

#define SE_CS_PORT		GPIOE
#define SE_CS_PIN		GPIO_PIN_0

#define SE_RST_PORT		GPIOA
#define SE_RST_PIN		GPIO_PIN_1

#define SE_SCK_PORT		GPIOC
#define SE_SCK_PIN		GPIO_PIN_8

#define SE_MISO_PORT	GPIOC
#define SE_MISO_PIN		GPIO_PIN_9

#define SE_MOSI_PORT	GPIOC
#define SE_MOSI_PIN		GPIO_PIN_10

#define SE_PA_PORT		GPIOC
#define SE_PA_PIN		GPIO_PIN_4

#define SE_PWR_PORT		GPIOD
#define SE_PWR_PIN		GPIO_PIN_3



/*********************************************************************************************************
** 函数名称: fmse_poweroff
** 函数功能: se下电
** 输入参数: 无
** 输出参数: 无
** 返回值:   0
*********************************************************************************************************/
int fmse_poweroff(void)
{
    fmse_macops->cpu.cfg_gpio(SE_CS_PORT,   SE_CS_PIN,  LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    fmse_macops->cpu.cfg_gpio(SE_RST_PORT,  SE_RST_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
   // fmse_macops->cpu.cfg_gpio(SE_SCK_PORT,  SE_SCK_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);//======LG=======
    fmse_macops->cpu.cfg_gpio(SE_MISO_PORT, SE_MISO_PIN,LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    fmse_macops->cpu.cfg_gpio(SE_MOSI_PORT, SE_MOSI_PIN,LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    fmse_macops->cpu.cfg_gpio(SE_PWR_PORT,  SE_PWR_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);

    fmse_macops->cpu.wr_gpio(SE_RST_PORT, SE_RST_PIN, 0);
   // fmse_macops->cpu.wr_gpio(SE_SCK_PORT, SE_SCK_PIN, 0);//======LG=======
    fmse_macops->cpu.wr_gpio(SE_MISO_PORT, SE_MISO_PIN, 0);
    fmse_macops->cpu.wr_gpio(SE_MOSI_PORT, SE_MOSI_PIN, 0);
    fmse_macops->cpu.wr_gpio(SE_CS_PORT, SE_CS_PIN, 0);
    fmse_macops->cpu.wr_gpio(SE_PWR_PORT, SE_PWR_PIN, 0);

    return 0;
}

/*********************************************************************************************************
** 函数名称: fmse_poweron
** 函数功能: se上电
** 输入参数: 无
** 输出参数: 无
** 返回值:   0
****************************************************************************/
int fmse_poweron(void)
{
    fmse_macops->cpu.cfg_gpio(SE_RST_PORT, SE_RST_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);
    fmse_macops->cpu.cfg_gpio(SE_PWR_PORT, SE_PWR_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_NO);

    fmse_macops->cpu.wr_gpio(SE_RST_PORT, SE_RST_PIN, 0);
    fmse_macops->cpu.wr_gpio(SE_PA_PORT, SE_PA_PIN, 1);
    fmse_macops->cpu.wr_gpio(SE_PWR_PORT, SE_PWR_PIN, 1);

    fmse_macops->cpu.delay_ms(20);
    return 0;
}

/*********************************************************************************************************
** 函数名称: fmse_init
** 函数功能: se硬件SPI初始化，
** 输入参数: 无
** 输出参数: 无
** 返回值:   0
*********************************************************************************************************/
int fmse_init(void)
{
    LL_SPI_InitParamTypeDef SPI_InitParamStruct;

    LL_SPI_Disable(SPI1);

    fmse_macops->cpu.cfg_gpio(SE_CS_PORT,  SE_CS_PIN,  LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_UP);
    fmse_macops->cpu.cfg_gpio(SE_RST_PORT, SE_RST_PIN, LL_GPIO_DIRECTION_OUT, LL_GPIO_PULL_UP);


    LL_GPIO_SetPinMux(SE_SCK_PORT,  SE_SCK_PIN,  LL_GPIO_ALT_2);     //spi1_sck//======LG=======
    LL_GPIO_SetPinMux(SE_MISO_PORT, SE_MISO_PIN, LL_GPIO_ALT_2);     //spi1_miso
    LL_GPIO_SetPinMux(SE_MOSI_PORT, SE_MOSI_PIN, LL_GPIO_ALT_2);     //spi1_mosi


    SPI_InitParamStruct.ClockPhase 			= LL_SPI_CPHA_2EDGE; 			   //LL_SPI_CPHA_2Edge;LL_SPI_CPHA_1Edge
    SPI_InitParamStruct.ClockPolarity		= LL_SPI_CPOL_HIGH;				   //LL_SPI_CPOL_High;LL_SPI_CPOL_Low

    SPI_InitParamStruct.Mode			   = LL_SPI_MODE_MASTER;			   //LL_SPI_Mode_Slave;LL_SPI_Mode_Master
    SPI_InitParamStruct.BitOrder		   = LL_SPI_MSB_FIRST;				   //LL_SPI_LSB_First;LL_SPI_MSB_First
    SPI_InitParamStruct.SSNMode		       = LL_SPI_SSNMODE_HIGH;			   //LL_SPI_SSNMode_High;LL_SPI_SSNMode_Low

    ////////////////////////////////////////////////////

    SPI_InitParamStruct.BaudRate		   = LL_SPI_BAUDRATE_DIV16;

    ////////////////////////////////////////////////////////////////////
    SPI_InitParamStruct.T_BYTE 		       = LL_SPI_TBYTE_1BYTE;			   //LL_SPI_TByte_2byte;LL_SPI_TByte_3byte;LL_SPI_TByte_4byte
    SPI_InitParamStruct.WAIT_CNT		   = LL_SPI_WAITCNT_0CYCLE; 		   //LL_SPI_WaitCNT_1cycle;LL_SPI_WaitCNT_2cycle;LL_SPI_WaitCNT_3cycle
    SPI_InitParamStruct.SSN_MCU_EN 	       = LL_SPI_SSNMCUEN_MCU;		       //LL_SPI_SSNMCUEN_Mcu;LL_SPI_SSNMCUEN_Hardware
    SPI_InitParamStruct.SPI_EN 		       = LL_SPI_SPIEN_DISABLE;			   //LL_SPI_SPIEN_Enable;LL_SPI_SPIEN_Disable
    SPI_InitParamStruct.TXONLY 		       = LL_SPI_TXONLY_DISABLE; 		   //LL_SPI_TXONLY_Enable
    SPI_InitParamStruct.SamplePosition     = LL_SPI_SAMPLEPOSITION_DELAYHALFCYCLE;	   //LL_SPI_SamplePosition_DelayHalfCycle;LL_SPI_SamplePosition_Normal
    SPI_InitParamStruct.SlaveDataSendMode  = LL_SPI_SLAVEDATASENDMODE_NORMAL;  //LL_SPI_SlaveDataSendMode_AheadHalfCycle
    SPI_InitParamStruct.SignalFilterSSN    = LL_SPI_SIGNALFILTERSSN_DISABLE;   //LL_SPI_SignalFilterSSN_Enable;
    SPI_InitParamStruct.SignalFilterSCK    = LL_SPI_SIGNALFILTERSCK_DISABLE;   //LL_SPI_SignalFilterSCK_Enable
    SPI_InitParamStruct.SignalFilterMOSI   = LL_SPI_SIGNALFILTERMOSI_DISABLE;  //LL_SPI_SignalFilterMOSI_Enable
    SPI_InitParamStruct.SSNODEN		       = LL_SPI_SSNODEN_DISABLE;		   //LL_SPI_SsnOdEn_Enable
    /*SPCR2*/
    SPI_InitParamStruct.SSNMCU 		       = LL_SPI_SSNMCU_HIGH;			   //LL_SPI_SSNMCU_Low;LL_SPI_SSNMCU_High
    /*SPCR3*/
    SPI_InitParamStruct.TXONLY_EN		   = LL_SPI_TXONLYEN_DISABLE;			//LL_SPI_TXONLYEN_Disable;LL_SPI_TXONLYEN_Enable
    /*SPIIE*/
    SPI_InitParamStruct.RXNEIE 		       = LL_SPI_RXNEIE_DISABLE;				//LL_SPI_RXNEIE_Enable
    SPI_InitParamStruct.TXEIE			   = LL_SPI_TXEIE_DISABLE;				//LL_SPI_TXEIE_Enable
    SPI_InitParamStruct.RXFHALFIE		   = LL_SPI_RXFHALFIE_DISABLE;			//LL_SPI_RXFHalfIE_Enable
    SPI_InitParamStruct.TXEHalfIE		   = LL_SPI_TXEHALFIE_DISABLE;			//LL_SPI_TXEHalfIE_Enable
    SPI_InitParamStruct.ErrorIE		       = LL_SPI_ERRORIE_DISABLE;			//LL_SPI_ErrorIE_Enable

    LL_SPIx_Init(SPI1, &SPI_InitParamStruct);
    LL_SPI_Enable(SPI1);

    LL_SPI_ClearRxFifo(SPI1);
    LL_SPI_ClearTxFifo(SPI1);

    return 0;
}

/*********************************************************************************************************
** 函数名称: GetStatus
** 函数功能: 获取SE状态
** 输入参数: 无
** 输出参数: 无
** 返回值:     0 －－ 返回正确
             非0 －－ 返回错误
*********************************************************************************************************/
uint32_t GetStatus(uint8_t *buf)
{
    uint32_t loop = 400;
    while(loop--)
    {
        if(GetStatusBase(buf)==0)
        {
            return 0;
        }
        fmse_macops->cpu.delay_us(Tframe);
    }
    return 1;
}

/*********************************************************************************************************
** 函数名称: SetTDefault
** 函数功能: 设置SE通信时间参数
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void SetTDefault(void)
{
    TPower  = 10;
    Tgard 	= 40;
    Tgard 	= 1000;
    Tssn    = 100;
    Tcmd 	= 400;
    Tcwt	= 10;
    Tend    = 50;
    Trcwt   = 0;
    Tframe  = 100;
    GpioReady = 0;
    TWait    = 1000*1000*5;
}

/*********************************************************************************************************
** 函数名称: CsUp
** 函数功能: SE片选管脚拉高
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void CsUp(void)
{
    fmse_macops->cpu.wr_gpio(SE_CS_PORT, SE_CS_PIN, 1);
}

/*********************************************************************************************************
** 函数名称: CsDown
** 函数功能: SE片选管脚拉低
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void CsDown(void)
{
    fmse_macops->cpu.wr_gpio(SE_CS_PORT, SE_CS_PIN, 0);
}

/*********************************************************************************************************
** 函数名称: CsUpDown
** 函数功能: SE片选管脚拉高再拉低
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void CsUpDown(void)
{
    CsUp();
    fmse_macops->cpu.delay_us(Tgard);
    CsDown();
    fmse_macops->cpu.delay_us(Tssn);
}

/*********************************************************************************************************
** 函数名称: CsDownUp
** 函数功能: SE片选管脚拉低再拉高
** 输入参数: 无
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void CsDownUp(void)
{
    CsDown();
    fmse_macops->cpu.delay_us(Tend);
    CsUp();
}

/*********************************************************************************************************
** 函数名称: SendByte
** 函数功能: SPI发送一个字节
** 输入参数: 1. SPI口 2. 发送的数据
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void SendByte(SPI_TypeDef* SPIx, uint16_t value)
{
    u16 retry=0;

    LL_SPI_TransmitData(SPIx,(u16)value);
    LL_SPI_ReceiveData(SPIx);

    while(LL_SPI_IsBusy(SPIx))	//检查指定的SPI是否忙
    {
        retry++;
        if(retry>SPI_TIMEOUT)	 return;		//超时退出
    }

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);
}

/*********************************************************************************************************
** 函数名称: ReadByte
** 函数功能: SPI读取一个字节
** 输入参数: 1. SPI
** 输出参数: 无
** 返回值:   读取的字节
*********************************************************************************************************/
uint8_t ReadByte(SPI_TypeDef* SPIx)
{
    u8 val=0;
    u16 retry=0;

    LL_SPI_TransmitData(SPIx,0x00ff);

    retry=0;
    while (LL_SPI_IsEmpty_RxFifo(SPIx)) //判断接收是否完成
    {
        retry++;
        if(retry>SPI_TIMEOUT)	return 0;		//超时退出
    }
    val=(u8)LL_SPI_ReceiveData(SPIx);

    retry=0;
    while(LL_SPI_IsBusy(SPIx))	//检查指定的SPI是否忙
    {
        retry++;
        if(retry>SPI_TIMEOUT)	 return 0;		//超时退出
    }

    LL_SPI_ClearRxFifo(SPIx);
    LL_SPI_ClearTxFifo(SPIx);

    return val;
}

/*********************************************************************************************************
** 函数名称: GetID2
** 函数功能: 读取SE的ID
** 输入参数: 接收SE ID的buf
** 输出参数: 无
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint32_t GetID2(uint8_t *buf)
{
    CsUpDown();

    SendByte(SPI1, 0x9F); //dummy

    fmse_macops->cpu.delay_us(Tcmd);

    if(ReadStr(buf, 7) != 0)
    {
        CsDownUp();
        return 2;
    }

    CsDownUp();

    return 0;
}

/*********************************************************************************************************
** 函数名称: GetStatusBase
** 函数功能: 读取SE的状态
** 输入参数: 接收SE数据的buf
** 输出参数: 无
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint32_t GetStatusBase(uint8_t *buf)
{
    CsUpDown();

    SendByte(SPI1, 0x05); //get status

    fmse_macops->cpu.delay_us(Tcmd);

    if(ReadStr(buf, 1) != 0)
    {
        CsDownUp();
        return 2;
    }
    if(buf[0] != 0)
    {
        CsDownUp();
        return 2;
    }

    CsDownUp();
    return 0;
}

/*********************************************************************************************************
** 函数名称: GetData
** 函数功能: 按协议接收SE的数据
** 输入参数: 1.接收SE数据的buf
** 输出参数: 1.接收SE数据的buf， 2.接收数据的数量
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint32_t GetData(uint8_t *buf, uint32_t *retcount)
{
    uint32_t len = 0;
    uint8_t  Lrc;
    uint32_t i;

    CsUpDown();

    SendByte(SPI1, 0x03); //get data

    fmse_macops->cpu.delay_us(Tcmd);

    if(ReadStr(buf, 2) != 0)
    {
        CsDownUp();
        return 2;
    }

    len = (buf[0]<<8)+ buf[1];

    if(len < 2)
    {
        *retcount =2;
        return 0;
    }
    if(len > 1300)
    {
        *retcount =2;
        return 0;
    }

    Lrc = buf[0]^buf[1]^0xFF;

    LL_SPI_ReceiveData(SPI1);

    if(ReadStr(buf, len+1) != 0)
    {
        CsDownUp();
        return 2;
    }
    CsDownUp();
    for(i=0; i<len+1; i++)
    {
        Lrc ^= buf[i];
    }

    if(Lrc == 0)
    {
        *retcount = len;
    }
    else
    {
        *retcount =2;
    }

    return 0;
}

/*********************************************************************************************************
** 函数名称: ReadStr
** 函数功能: SPI读取指定长度的数据
** 输入参数: 1.接收数据的buf，2.数据长度
** 输出参数: 1.接收数据的buf
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint32_t ReadStr(uint8_t *buf, uint32_t len)
{
    uint32_t i;

    if(len == 0)
    {
        return 0;
    }
    fmse_macops->cpu.delay_us(Trcwt);
    buf[0] = ReadByte(SPI1); //dummy

    for(i=1; i<len; i++)
    {
        fmse_macops->cpu.delay_us(Trcwt);			//read data from slave waiting time between chars.
        buf[i] = ReadByte(SPI1); //dummy
    }
    return 0;
}

/*********************************************************************************************************
** 函数名称: SendApdu
** 函数功能: 向SE发送APDU
** 输入参数: 1.发送数据的buf，2.发送数据长度
** 输出参数: 无
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint32_t SendApdu(uint8_t* Cmd, uint32_t len)
{
    uint8_t LenHi;
    uint8_t LenLow;
    uint8_t  Lrc ;
    uint32_t i;

    CsUpDown();

    LenHi = (len>>8)& 0xFF;
    LenLow = len & 0xFF;

    Lrc = 0xFF^LenHi^LenLow;
    // Cmd
    SendByte(SPI1, 0x02); //command apdu

    fmse_macops->cpu.delay_us(Tcmd);

    //len MSB

    SendByte(SPI1, LenHi); //

    fmse_macops->cpu.delay_us(Tcwt);

    //len LSB
    SendByte(SPI1, LenLow); //

    //apdu command

    for(i=0; i<len; i++)
    {
        fmse_macops->cpu.delay_us(Tcwt);
        SendByte(SPI1, Cmd[i]);
        Lrc ^= Cmd[i];
    }
    //Lrc
    //len LSB
    fmse_macops->cpu.delay_us(Tcwt);
    SendByte(SPI1, Lrc);
    //Tend延时加在后面的函数里了

    CsDownUp();

    return 0;

}
/*********************************************************************************************************
** 函数名称: SendRecApdu
** 函数功能: 向SE发送APDU，接收SE的应答
** 输入参数: 1.发送数据的buf，2.发送数据长度
** 输出参数: 1.接收数据的buf，2.接收数据长度
** 返回值:   0：成功，非0：失败
*********************************************************************************************************/
uint8_t SendRecApdu(uint8_t* CmdBuf, uint32_t CmdLen, uint8_t* RecBuf, uint32_t* retlen)
{
    if(SendApdu(CmdBuf, CmdLen))
    {
        return 1;
    }

    fmse_macops->cpu.delay_us(Tframe);

    if(GetStatus(RecBuf))
    {
        return 2;
    }

    if(GetData(RecBuf, retlen))
    {
        return 3;
    }
    return 0;
}


/*********************************************************************************************************
** 函数名称: jmemcpy
** 函数功能:	
** 输入参数: dest: [输入/出] 
**			 src: [输入/出] 
**			 len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void jmemcpy(unsigned char* dest, unsigned char* src, int len)
{
    while(len--)
        *dest++ = *src++;
}


/*********************************************************************************************************
** 函数名称: jmemcpy2
** 函数功能:	
** 输入参数: dest: [输入/出] 
**			 src: [输入/出] 
**			 len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void jmemcpy2(unsigned char* dest, const char* src, int len)
{
    while(len--)
        *dest++ = *src++;
}


/*********************************************************************************************************
** 函数名称: jstrcmp
** 函数功能:	
** 输入参数: str1: [输入/出] 
**			 str2: [输入/出] 
**			 len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int jstrcmp(u8* str1, u8* str2, int len)
{
    int i;
    for(i=0; i<len; i++)
    {
        if(str1[i] != str2[i])
            return 1;
    }
    return 0;
}

/*********************************************************************************************************
** 函数名称: EnableSE
** 函数功能: 使能或关闭SE
** 输入参数: 0：关闭SE， 非0：使能SE
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void EnableSE(int onoff)
{
    SetTDefault();

    fmse_poweroff();
    if(onoff == 0)
        return;

    fmse_macops->cpu.delay_ms(10);
    fmse_poweron();
    fmse_init();
    CsUp();
    fmse_macops->cpu.wr_gpio(SE_RST_PORT, SE_RST_PIN, 0);
    fmse_macops->cpu.delay_ms(TPower);
    fmse_macops->cpu.wr_gpio(SE_RST_PORT, SE_RST_PIN, 1);
}

/*********************************************************************************************************
** 函数名称: SE_Reset
** 函数功能: 重新使能SE
** 输入参数:
** 输出参数: SE的ID
** 返回值:   无
*********************************************************************************************************/
uint8_t SE_Reset(uint8_t mode, uint8_t* resp_data, uint16_t* resp_len)
{
    EnableSE(1);
    if(GetID2(resp_data) == 0)
    {
        se_enable = 1;
        *resp_len = 7;
        return 0;
    }
    return 0x01;
}

/*********************************************************************************************************
** 函数名称: SE_DisActive
** 函数功能: 关闭SE
** 输入参数:
** 输出参数: 无
** 返回值:   0
*********************************************************************************************************/
uint8_t SE_DisActive(void)
{
    se_enable = 0;
    EnableSE(0);
    return 0;
}


/*********************************************************************************************************
** 函数名称: SE_Tpdu
** 函数功能:	
** 输入参数: send_data: [输入/出] 
**			 send_len: [输入/出] 
**			 resp_data: [输入/出] 
**			 resp_len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t SE_Tpdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len)
{
    unsigned int retlen;

    if(se_enable == 0)
    {
        return 0x01; //
    }
    if(SendRecApdu(send_data, send_len, resp_data, &retlen))
    {
        return 0x07;
    }

    *resp_len = retlen;
    return 0;

}


/*********************************************************************************************************
** 函数名称: SE_Apdu
** 函数功能:	
** 输入参数: send_data: [输入/出] 
**			 send_len: [输入/出] 
**			 resp_data: [输入/出] 
**			 resp_len: [输入/出] 
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t SE_Apdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len)
{
    return SE_Tpdu(send_data, send_len, resp_data, resp_len);
}

int fmse_comm_init(struct macops* themacops)
{
    fmse_macops = themacops;
	CsUp();
	return 0;
}

#endif



