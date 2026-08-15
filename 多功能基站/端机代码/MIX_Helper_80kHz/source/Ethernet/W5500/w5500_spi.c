#include "w5500_spi.h"

void W5500_SPI_Init(void)
{
    LL_SPI_InitParamTypeDef SPI_InitStruct = { 0 };

    LL_GPIO_SetPinMux(SPI_PORT,SPI_MOSI_PIN,LL_GPIO_ALT_2);
    LL_GPIO_SetPinMux(SPI_PORT,SPI_MISO_PIN,LL_GPIO_ALT_2);
    LL_GPIO_SetPinMux(SPI_PORT,SPI_SCK_PIN,LL_GPIO_ALT_2);

    SPI_InitStruct.BaudRate				= LL_SPI_BAUDRATE_DIV2; //fPCLK/2=16MHz/2=8MHz
    SPI_InitStruct.BitOrder				= LL_SPI_MSB_FIRST;
    SPI_InitStruct.ClockPhase			= LL_SPI_CPHA_1EDGE;
    SPI_InitStruct.ClockPolarity		= LL_SPI_CPOL_LOW;
    SPI_InitStruct.ErrorIE				= LL_SPI_ERRORIE_DISABLE;
    SPI_InitStruct.Mode					= LL_SPI_MODE_MASTER;
    SPI_InitStruct.RXFHALFIE			= LL_SPI_RXFHALFIE_DISABLE;
    SPI_InitStruct.RXNEIE				= LL_SPI_RXNEIE_DISABLE;
    SPI_InitStruct.SamplePosition		= LL_SPI_SAMPLEPOSITION_NORMAL;
    SPI_InitStruct.SignalFilterMOSI		= LL_SPI_SIGNALFILTERMOSI_DISABLE;
    SPI_InitStruct.SignalFilterSCK		= LL_SPI_SIGNALFILTERSCK_DISABLE;
    SPI_InitStruct.SignalFilterSSN		= LL_SPI_SIGNALFILTERSSN_DISABLE;
    SPI_InitStruct.SlaveDataSendMode	= LL_SPI_SLAVEDATASENDMODE_NORMAL;
    SPI_InitStruct.SPI_EN				= LL_SPI_SPIEN_DISABLE;
    SPI_InitStruct.SSNMCU				= LL_SPI_SSNMCU_HIGH;
    SPI_InitStruct.SSNMode				= LL_SPI_SSNMODE_HIGH;
    SPI_InitStruct.SSNODEN				= LL_SPI_SSNODEN_DISABLE;
    SPI_InitStruct.SSN_MCU_EN			= LL_SPI_SSNMCUEN_MCU;
    SPI_InitStruct.TXEHalfIE			= LL_SPI_TXEHALFIE_DISABLE;
    SPI_InitStruct.TXEIE				= LL_SPI_TXEIE_DISABLE;
    SPI_InitStruct.TXONLY				= LL_SPI_TXONLY_DISABLE;
    SPI_InitStruct.TXONLY_EN			= LL_SPI_TXONLYEN_DISABLE;
    SPI_InitStruct.T_BYTE				= LL_SPI_TBYTE_1BYTE;
    SPI_InitStruct.WAIT_CNT				= LL_SPI_WAITCNT_0CYCLE;
    LL_SPIx_Init(SPIx,&SPI_InitStruct);

    LL_SPI_Enable(SPIx);
		

	  //W5500 CS
	  LL_GPIO_InitTypeDef GPIO_InitStruct3 = { 0 };

    GPIO_InitStruct3.Pin				= SPI_SSN_PIN;
    GPIO_InitStruct3.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct3.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct3.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct3.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct3.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct3.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct3.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct3.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct3.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOA,&GPIO_InitStruct3);
	  
		SET_BIT(SPI_PORT->PDOR, SPI_SSN_PIN);

}

uint8_t W5500_SPI_RW_Byte(uint8_t cmd_addr)
{
    uint8_t rev_data;
    LL_SPI_TransmitData(SPIx,cmd_addr);
    while ( LL_SPI_IsEmpty_RxFifo(SPIx))
        ;
    rev_data = LL_SPI_ReceiveData(SPIx);
    return (rev_data);
}

uint8_t W5500_SPI_RW_3Byte(uint32_t cmd_addr)
{
    uint8_t rev_data;
	
   LL_SPI_TransmitData(SPIx, cmd_addr); 

//    while ( LL_SPI_IsEmpty_RxFifo(SPIx))
//        ;
//    rev_data = LL_SPI_ReceiveData(SPIx);
    return (rev_data);
}