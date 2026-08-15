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
#include "function.h"
#include "board.h"
#include "delay.h"
#include "flash.h"
#include <timer_task_queue.h>
#include "../s2lp/s2lp_spi.h"
#include "../s2lp/s2lp_config.h"

#include "socket.h"
#include "w5500_spi.h"
#include "w5500.h"
#include "w5500_conf.h"

#include "fm15f3xx_ll_dac.h"

unsigned int macerrno;
unsigned int macerrdiag[MACERRDIAG_SIZE];
unsigned int led_beep_flag = 0x08;
unsigned int hw_ver_flag;
unsigned int watch_dog_flag;
unsigned int psam_online_flag = 0;
static struct macops g_macops;

unsigned int host_interface_type = 2; // uart&&usb
 
uint64_t dateStamp;

#define TIMx		ST0
#define TIMx_IRQ	STIMER0_IRQn


#define YEAR ((__DATE__[7]-'0')*1000+(__DATE__[8]-'0')*100+(__DATE__[9]-'0')*10+(__DATE__[10]-'0'))

#define MONTH (__DATE__[2]=='n'?1 \
	:__DATE__[2]=='b'?2 \
	:__DATE__[2]=='r'?(__DATE__[0]=='M'?3:4) \
	:__DATE__[2]=='y'?5 \
	:__DATE__[2]=='n'?6 \
	:__DATE__[2]=='l'?7 \
	:__DATE__[2]=='g'?8 \
	:__DATE__[2]=='p'?9 \
	:__DATE__[2]=='t'?10 \
	:__DATE__[2]=='v'?11:12)

#define DAY ((__DATE__[4]==' '?0:__DATE__[4]-'0')*10 \
	+(__DATE__[5]-'0'))

#define HOUR ((__TIME__[0]-'0')*10+(__TIME__[1]-'0'))
#define MINUTE ((__TIME__[3]-'0')*10+(__TIME__[4]-'0'))
#define SECOND ((__TIME__[6]-'0')*10+(__TIME__[7]-'0'))





#define 		CMT2310A_PAGE0_SIZE         (0x77-0x28+1)
#define 		CMT2310A_PAGE1_SIZE         (0xef-0x80+1)
#define 		CMT2310A_PAGE2_SIZE         (0x3f-0x00+1)

extern const unsigned char g_cmt2310a_page0[CMT2310A_PAGE0_SIZE];
extern const unsigned char g_cmt2310a_page1[CMT2310A_PAGE1_SIZE];
extern const unsigned char g_cmt2310a_page2[CMT2310A_PAGE2_SIZE];	

uint8_t flagACK = 0;
uint8_t decode_end = 0;
void Tx_GPIO_Init(void);
void Switch_Init(void);
void SPI_Init(void);
void Time_Init(void);
void Tx_zw(uint8_t* data,uint8_t bytelen,uint8_t bitlen);

void Tx_zw_test(uint8_t* data,uint8_t bytelen,uint8_t bitlen);
uint8_t SPI_send_16bits(uint16_t send_16data, uint8_t write_flag);

void CMT_2310A_init(void);
void Net_work_function(uint8_t helperID,uint8_t Helper_freq);
void Net_work_init(uint8_t helperID, uint8_t helperFreq);
void send_net_8bits(uint8_t send_data, uint8_t crc_flag);
void send_net_16bits(uint16_t send_data);
unsigned char EPCCRCFastByte(unsigned char crc, int size, unsigned char *buffer);

//unsigned char          Receiver_ID=0xA1;  //[num_id];

unsigned char  Helper_ID[128]={0x12,0x12,0x12,0x12};  //[num_id];
uint16_t Helper_ID16[128] = {0x12,0x12,0x12,0x12};

extern unsigned char    re_uart_h_tx_power;
extern unsigned char    tx_helper_cmd;

unsigned char     self_tx_self_rx=0;
uint8_t  rx_tx_div=0;		
extern unsigned char receiverIDantenna;

uint8_t antID[128] = {0x01,0x01,0x01,0x01};
uint8_t antPWR[128] = {28,28,28,28};
extern unsigned short  cur_helper_id_num;

void networkFunction(uint8_t helperID, uint8_t helperFreq, uint8_t sel);
void testForSensitivity(uint8_t* array, uint8_t bytelen);

uint32_t addrbsb_eth =0x50;
uint16_t ptr_eth;
uint8_t  W5500_flag=0;
uint8_t  MCU_tx_flag=1;
void delay_time_1nop(uint32_t n);

uint8_t  Receiver_Help_Select=1;  //Receiver=1;Help=0;

//=============LG========

void stimer_init(void)
{
    LL_CMU_SetStimerClkSrc(TIMx,LL_CMU_STCLK_IRC16M);   //16MHz

    LL_STIM_Disable(TIMx);
    LL_STIM_Reset(TIMx);
    LL_STIM_SetPrescaler(TIMx,LL_TIM_PSC_DIV16);        //16MHZ/16=1MHz=1us
    LL_STIM_SetRunMode(TIMx,LL_TIM_MODE_MODCNT);
    LL_STIM_DisableOneshot(TIMx);
    LL_STIM_SetMod0Value(TIMx, 10000);                 //10000*1us=10ms

    LL_STIM_EnableINT(TIMx);
    NVIC_SetPriority(TIMx_IRQ,0);
    NVIC_EnableIRQ(TIMx_IRQ);

    LL_STIM_Enable(TIMx);
}

/*********************************************************************************************************
** 函数名称: module_init
** 函数功能: 各模块初始化
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void module_init(void)
{
    int tmpret;

    uint32_t chip_id;
    unsigned int csmentryflags = 0;

    unsigned int baud_rate,stopbit,parity;

    unsigned int FM13RD_interface_type = 0; // 0-qspi, 1-fsmc
    memset(&g_macops, 0x0, sizeof(struct macops));
    g_macops.criticalInitError = 0;
    macerrno = MACERR_SUCCESS;

    for (int index = 0; index < MACERRDIAG_SIZE; index++)
    {
        macerrdiag[index] = 0;
    }

    stimer_init();

    /* initialize the handshakeif module first - that way if someone needs to call reset_device,
       due to an error before everything has been initialized, we will at least have access
       to the handshakeif setLastError function. Currently always returns 0. */
    tmpret = handshakeif_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_HANDSHAKE;
        }
    }

    tmpret = dbg_init(&g_macops);
    if(tmpret != 0 || macerrno != MACERR_SUCCESS)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_DBG;
        }
        if(g_macops.dbg.pr_ser != 0)
        {
            g_macops.dbg.pr_ser("subsys init error (%X): debug module\r\n",
                                tmpret);
        }
    }

    printf("main start\r\n");

    *((uint32_t *) 0x024) = 1;

    tmpret = cpuspec_init(&g_macops);
    if(tmpret != 0)
    {
        printf("cpuspec_init error, tmpret=%8x",tmpret);
    }

    tmpret = oemcfg_init(&g_macops);
    if(tmpret != 0)
    {
        printf("oemcfg_init error, tmpret=%8x",tmpret);
    }

    /* find out if we are supposed to display the splash screen */
    if(g_macops.oemcfg.local_read(OEMCFGADDR_BOOTOPTS,&g_macops.bootopts) != 0)
    {
        g_macops.dbg.pr_ser("%s - failed to read OEMCFGADDR_BOOTOPTS\r\n",__FUNCTION__);
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }

    /* Initialize Auto Low Power Commands */
    if(g_macops.oemcfg.local_read(OEMCFGADDR_AUTO_LOW_POWER_CONFIG,&g_macops.csm.auto_low_power_config) != 0)
    {
        g_macops.dbg.pr_ser("%s - failed to read OEMCFGADDR_AUTO_LOW_POWER_CONFIG\r\n",__FUNCTION__);
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }
    if(g_macops.oemcfg.local_read(OEMCFGADDR_AUTO_LOW_POWER_CMD_0,&g_macops.csm.auto_low_power_cmd_0) != 0)
    {
        g_macops.dbg.pr_ser("%s - failed to read OEMCFGADDR_AUTO_LOW_POWER_CMD_0\r\n",__FUNCTION__);
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }
    if(g_macops.oemcfg.local_read(OEMCFGADDR_AUTO_LOW_POWER_CMD_1,&g_macops.csm.auto_low_power_cmd_1) != 0)
    {
        g_macops.dbg.pr_ser("%s - failed to read OEMCFGADDR_AUTO_LOW_POWER_CMD_1\r\n",__FUNCTION__);
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }
    if(g_macops.oemcfg.local_read(OEMCFGADDR_AUTO_LOW_POWER_CMD_2,&g_macops.csm.auto_low_power_cmd_2) != 0)
    {
        g_macops.dbg.pr_ser("%s - failed to read OEMCFGADDR_AUTO_LOW_POWER_CMD_2\r\n",__FUNCTION__);
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }

    tmpret = csm_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_CSM;
        }
    }

    // 读取寄存器值，配置串口
    /* initialize the host interface
     *   - based on what is in the oemcfg hardware options
     *   - Read HW_OPTIONS1 here, which will also be used for the duration of the function.
     */
    tmpret = g_macops.oemcfg.local_read(OEMCFGADDR_HW_OPTIONS1, &host_interface_type);

    /* Remove all but host interface type from host_interface_type*/
    host_interface_type = OEMCFG_PHYS_HOST_IF_GET(host_interface_type);

    if(tmpret != 0)
    {
        /* Assumes macerrno was set because of failed local_read call */
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
        host_interface_type = OEMCFG_PHYS_HOST_IF_NONE;
    }
    else if(host_interface_type > OEMCFG_PHYS_HOST_IF_MAX)
    {
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = HOSTIF_ERR_UNKHOSTIF;
        }
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
        host_interface_type = OEMCFG_PHYS_HOST_IF_NONE;
    }

    if(g_macops.oemcfg.local_read(OEMCFGADDR_HW_OPTIONS5, &baud_rate) == 0)
    {
        parity = UART_PARITY[(baud_rate>>28)&0xF];
        stopbit = UART_STOPBIT[(baud_rate>>24)&0xF];
        baud_rate = baud_rate&0x00FFFFFF;
    }
    else
    {
        parity = 0;
        csmentryflags |= CSMENTRYFLG_OEMFAIL;
    }

    if(baud_rate==0)
    {
        baud_rate = DEFAULT_BAUD_RATE;
        stopbit = DEFAULT_PARITY;
        parity = DEFAULT_STOPBIT;
    }
	
    tmpret = hostif_init(&g_macops, &host_interface_type, baud_rate, stopbit, parity);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_HOSTIF;
        }
    }

    tmpret = hostifregs_init(&g_macops);
    if(tmpret != 0)
    {
        printf("hostifregs_init error, tmpret=%8x",tmpret);
    }

    chip_id = READ_REG(*(uint32_t*)0x3FFF20A4);
    // Initialize Microprocessor Chip Id
    tmpret = g_macops.hostif.loc_wr_reg(MAC_MICROPROCESSOR_ID,chip_id);
    if(tmpret != 0)
    {
        csmentryflags |= CSMENTRYFLG_PREBIST;
    }
		
    dateStamp = (YEAR%100)*100000000+MONTH*1000000+DAY*10000+HOUR*100+MINUTE;
    g_macops.dbg.pr_ser("dateStamp: %x",dateStamp);

    tmpret = g_macops.hostif.loc_wr_reg(MAC_FW_CREATE_TIME,dateStamp);
    if(tmpret != 0)
    {
        csmentryflags |= CSMENTRYFLG_PREBIST;
    }
		
    /* output default regulatory region (ETSI, FCC etc) */
    unsigned int loc_HST_REGULATORY_REGION;
    /* pull in the current state machine index register - set by host*/
    tmpret = g_macops.hostif.loc_rd_reg(HST_REGULATORY_REGION,
                                        &loc_HST_REGULATORY_REGION);
    if(tmpret != 0)
    {
        /* this is BAD */
        g_macops.dbg.pr_ser("%s BAD - failed to read HST_REGULATORY_REGION"
                            " register???\r\n", __FUNCTION__);
    }
    else
    {
        g_macops.dbg.pr_ser("Regulatory Region: ");

        if (NUM_VALID_REGIONS > loc_HST_REGULATORY_REGION)
        {
            g_macops.dbg.pr_ser(host_region_name_strings[loc_HST_REGULATORY_REGION]);
        }
        else
        {
            g_macops.dbg.pr_ser("unknown");
        }

        g_macops.dbg.pr_ser("\r\n");
    }

    g_macops.FM13RDif.bus = FM13RD_interface_type;
    tmpret = FM13RDif_init(&g_macops);
    if(tmpret != 0)
    {
        printf("FM13RDif_init error, tmpret=%8x",tmpret);
    }

    g_macops.lastBypassAddress = MBP_LAST_ADDR;

    /*initialize the GPIO module*/
    tmpret = gpio_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_GPIO;
        }
        g_macops.dbg.pr_ser("subsys init error (%X)(macerrno=%X): gpio module : entering CSM with errors\r\n",
                            tmpret,macerrno);
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }

    tmpret = rftc_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_RFTC;
        }
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }

    tmpret = prot18k6c_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_PROT;
        }
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }

#ifdef SUPPORT_29K
    tmpret = prot29k_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_PROT;
        }
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }
#endif


#ifdef SUPPORT_6B
    tmpret = prot6b_init(&g_macops);
    if(tmpret != 0)
    {
        /* only set macerrno if not already set by the subsystem that failed init*/
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = CSM_ERR_SUBSYSINIT_PROT;
        }
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }
#endif

    /* OEM MAC Register Init */
    if (hostif_oem_mac_reg_init() != 0)
    {
        csmentryflags |= CSMENTRYFLG_POSTBIST;
    }

    tmpret = hostcmd_init(&g_macops);
    if(tmpret != 0)
    {
        printf("hostcmd_init error, tmpret=%8x",tmpret);
    }
    fmse_comm_init(&g_macops);

    g_macops.dbg.pr_ser("csmentry:\r\n");
    if(g_macops.csm.entry != 0x00000000)
    {
        g_macops.csm.entry(csmentryflags);
    }
}


//=======================LG===

void Tx_GPIO_Init(void)
{
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);	
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_9 | LL_GPIO_PIN_8 | LL_GPIO_PIN_7 | LL_GPIO_PIN_4;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_NO;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOC,&GPIO_InitStruct);

	LL_GPIO_InitTypeDef GPIO_InitStruct9 = { 0 };
    GPIO_InitStruct9.Pin				= LL_GPIO_PIN_4;
    GPIO_InitStruct9.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct9.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct9.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct9.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct9.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct9.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct9.PuPd			= LL_GPIO_PULL_DOWN;
    GPIO_InitStruct9.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct9.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOF,&GPIO_InitStruct9);
	 
}

void Switch_Init(void)
{
	 LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_4|LL_GPIO_PIN_5|LL_GPIO_PIN_6|LL_GPIO_PIN_7|LL_GPIO_PIN_14;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_DOWN;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOA,&GPIO_InitStruct);
	 
	 
	LL_GPIO_InitTypeDef GPIO_InitStruct6 = { 0 };

    GPIO_InitStruct6.Pin				= LL_GPIO_PIN_3;
    GPIO_InitStruct6.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct6.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct6.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct6.Irq			= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct6.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct6.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct6.PuPd			= LL_GPIO_PULL_DOWN;
    GPIO_InitStruct6.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct6.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOD,&GPIO_InitStruct6);
	 
}

void SPI_Init(void)
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_5 | LL_GPIO_PIN_1;
    GPIO_InitStruct.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOE,&GPIO_InitStruct);
		
	  LL_GPIO_InitTypeDef GPIO_InitStruct2 = { 0 };

    GPIO_InitStruct2.Pin				= LL_GPIO_PIN_4|LL_GPIO_PIN_9;
    GPIO_InitStruct2.Alt				= LL_GPIO_ALT_GPIO;
    GPIO_InitStruct2.Dir				= LL_GPIO_DIRECTION_OUT;
    GPIO_InitStruct2.DriveStrength	= LL_GPIO_DRIVES_STRONG;
    GPIO_InitStruct2.Irq				= LL_GPIO_INTorDMA_DISABLE;
    GPIO_InitStruct2.Lock			= LL_GPIO_LK_UNLOCK;
    GPIO_InitStruct2.OType			= LL_GPIO_OUTPUT_NOOPENDRAIN;
    GPIO_InitStruct2.PuPd			= LL_GPIO_PULL_UP;
    GPIO_InitStruct2.Speed			= LL_GPIO_SLEWRATE_HIGH;
    GPIO_InitStruct2.WECconfig		= LL_GPIO_WKUP_CLOSED;
    LL_GPIO_Init(GPIOC,&GPIO_InitStruct2);
		
	  //SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);
	  SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);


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


void Time_Init(void)
{
    LL_CMU_SetStimerClkSrc(ST3, LL_CMU_STCLK_IRC16M);
		
		LL_STIM_Disable( ST3 );
    LL_STIM_Reset( ST3 );
    LL_STIM_SetPrescaler( ST3, LL_TIM_PSC_DIV1);
    LL_STIM_SetRunMode( ST3, LL_TIM_MODE_FREECNT );                                 //自由计数模式
    LL_STIM_DisableOneshot( ST3 );
		LL_STIM_CaptureCurrentValue(ST3);
    LL_STIM_Enable( ST3 );
}	




uint8_t SPI_send_16bits(uint16_t send_16data, uint8_t write_flag)
{
		int i;
	   uint8_t RData=0;	
	
	//SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);
  CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);  

	   
//  CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	   
	   
		delay_time(1);
		delay_time(1);	
	
	 for(i=0;i<16;i++)
	{		
		if((write_flag==0) && (i>7))
		{
		//LL_GPIO_SetPinPull(GPIOF,LL_GPIO_PIN_4,LL_GPIO_PULL_UP);
			//LL_GPIO_SetPinDir(GPIOF, LL_GPIO_PIN_4,LL_GPIO_DIRECTION_IN);
	  }
		else
		{
			if(i==0)
			{
				if(write_flag==1)
          CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);						
				else
          SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);								
			}
			else
			{			
				if((send_16data&0x8000)==0)
					CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);
				else
					SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_5);
			}	
		}	

    delay_time(1);		
    SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_1); 
			
		if((write_flag==0) && (i>7))
		{
			
			if ((GPIOE->PDIR & LL_GPIO_PIN_5) != 0)// receive data
			{ 
				RData=(RData<<1) +1;	
			}
			else		
			{
				RData=RData<<1;	
			}
	  }
		else
		{
		delay_time(1);
		}
		
	  send_16data=send_16data<<1;
			
		
		if((write_flag==0) && (i==7))
		{
		  LL_GPIO_SetPinPull(GPIOE,LL_GPIO_PIN_5,LL_GPIO_PULL_UP);
			LL_GPIO_SetPinDir(GPIOE, LL_GPIO_PIN_5,LL_GPIO_DIRECTION_IN);
	  }		
		delay_time(1);
		
		CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);  
	
  }		
	
   // SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	
	   LL_GPIO_SetPinDir(GPIOE, LL_GPIO_PIN_5,LL_GPIO_DIRECTION_OUT);
	    return RData;

}



void Net_work_init(uint8_t helperID, uint8_t helperFreq)
{
	//===Preamble=====

	  unsigned char NetworkCmd[3];
    unsigned char crc;
		
		NetworkCmd[0] = helperID;

		NetworkCmd[1] = helperFreq;//0x12;
		NetworkCmd[2] = 0;
		crc = crc5(NetworkCmd,17);
		NetworkCmd[2] = NetworkCmd[2] | (crc<<2);
		
//    //delimiter
//		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);
//    delay_time(550);  //12.5us
//		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);		
//		
//		//data0
//		delay_time(600);
//		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);
//    delay_time(550);
//		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);			
//		//R->T cal
//		delay_time(2200);
//		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);
//    delay_time(550);
//		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);	
//		//T->R cal
//		delay_time(5300);
//		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);
//    delay_time(550);
//		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);	
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);
	
	//data-0
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(Tari_time - PW);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);
	
	//RTcal
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(RTcal - PW);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);
	
	//TRcal
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(TRcal - PW);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);	
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time(PW);
		
		//tx data0
	  send_net_8bits(NetworkCmd[0],0);
		//tx data1		
	  send_net_8bits(NetworkCmd[1],0);
		//tx data2 crc		
    send_net_8bits(NetworkCmd[2],0);


    delay_time(1000);
SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);

}

void send_net_8bits(uint8_t send_data, uint8_t crc_flag)
{
		int i;
	
	 for(i=0;i<8;i++)
	{
		
		if((crc_flag==1) && (i==3))
		{
		  break;
	  }

		
		if((send_data&0x80)==0)
		{
//			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(600);
//			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//		  delay_time(550);
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time_1nop(data_0_zw - PW_zw);
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time_1nop(PW_zw);
		}
		else
		{
//			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//			delay_time(1200);
//			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
//		  delay_time(550);
			SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time_1nop(data_1_zw - PW_zw);
			CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
			delay_time_1nop(PW_zw);
		}

    send_data=send_data<<1;
		
	}
			//SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_8);
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);

}


void networkFunction(uint8_t tx_helper_cmd, uint8_t Helper_ID, uint8_t sel)
{
	//===Preamble=====

	unsigned char NetworkCmd[4];
	unsigned char crc;

	NetworkCmd[0] = tx_helper_cmd;
	NetworkCmd[1] = Helper_ID;//0x12;
	NetworkCmd[2] = sel;
	
	crc = crc5(NetworkCmd,22);
	NetworkCmd[2] = NetworkCmd[2] | (crc>>3);
	NetworkCmd[3] = crc<<5;
	
    //delimiter
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(10000);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(Delimiter_zw_12_5us);
	
	//data-0
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(Tari_time_zw - PW_zw);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(PW_zw);
	
	//RTcal
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(RTcal_zw - PW_zw);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(PW_zw);
	
	//TRcal
	SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(TRcal_zw - PW_zw);
	CLEAR_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	delay_time_1nop(PW_zw);	
	//SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);
	//delay_time(PW/2);


		//tx data0
	send_net_8bits(NetworkCmd[0],0);
		//tx data1		
	send_net_8bits(NetworkCmd[1],0);
		//tx data2 crc		
  send_net_8bits(NetworkCmd[2],0);
	send_net_8bits(NetworkCmd[3],1);

    delay_time(1000);
SET_BIT(MS2LP_Net_Port->PDOR, MS2LP_Net_PIN);

}


void DAC_Init(void)
{
    LL_DAC_InitTypeDef DAC_InitStruct = { 0 };

    DAC_InitStruct.DACEN		= LL_DAC_ENABLE;
    DAC_InitStruct.VrefSel		= LL_DAC_VREFSEL_VDDA;      //LL_DAC_VrefSel_Vdda;LL_DAC_VrefSel_1p2V
    DAC_InitStruct.HighPowerEn	= LL_DAC_HIGHPOWER_ENABLE;
    DAC_InitStruct.PointerMode	= LL_DAC_POINTERMODE_FIX;
    DAC_InitStruct.ScanEn		= LL_DAC_SCAN_TRIG;
    DAC_InitStruct.ScanMode		= LL_DAC_SCANMODE_CONTINUE;
    DAC_InitStruct.ScanInterval = 0;
    DAC_InitStruct.TrigSource	= LL_DAC_TRIGSRC_SOFTWARE;  //LL_DAC_TrigSource_Software;LL_DAC_TrigSource_PAD
    DAC_InitStruct.TrigInvEn	= LL_DAC_TRIGINV_DISABLE;
    DAC_InitStruct.TrigEdge		= LL_DAC_TRIGEDGE_HIGH;
    DAC_InitStruct.TrigFilter	= LL_DAC_TRIGFILTER_NOFILTER;

    LL_DAC_Init(DAC0,&DAC_InitStruct);
}

//=======================LG=========================



int main(void)
{
    /* Configure the Vector Table location add offset address ----*/
    SCB->VTOR = FLASH_APP1_ADDR;//设置偏移量

    module_init();
	
    timer_task_add(hostcmd_event_process, TASK_TIMER_START, TASK_TYPE_MAIN); 	// 添加通讯处理任务
	  timer_task_add(hostcmd_event_tick, TASK_TIMER_1S, TASK_TYPE_MAIN);			// 添加心跳处理任务

	//================LG=========================
	
		unsigned char NetworkCmd[4];
	  unsigned char crc;
	
		NetworkCmd[0] = 0x81;

		NetworkCmd[1] = 0x68;//0x12;
		NetworkCmd[2] = 0x00;
		crc = crc5(NetworkCmd,17);
		NetworkCmd[2] = NetworkCmd[2] | (crc<<2);
		
	    DAC_Init();
    LL_DAC_Enable(DAC0);
    LL_DAC_SoftTrig(DAC0);//触发一次即可
	
	if(1)
	{
		//SystemClock_Config_cmt2310A();//LG

		//SystemClock_Config();
		
		delay_time(100000);
		//WTD_Init();
		Tx_GPIO_Init();
		Time_Init();
		SPI_Init();
		Switch_Init();
		S2_LP_SPI_Init();

		S2LP_init();//configure S2LP
		S2LP_NetWork_GPIOConfig();//initialize GPIO_TX
		
		CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_4);
		SET_BIT(GPIOA->PDOR, LL_GPIO_PIN_5);

		CLEAR_BIT(GPIOA->PDOR, LL_GPIO_PIN_6);

		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_9);

		//SystemClock_Config();
		SET_BIT(GPIOD->PDOR, LL_GPIO_PIN_3);    // tx enable   //CLEAR_BIT   SET_BIT
		CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	//  	SW=0,two, SW=1,three	

		//===========W5500====================================
		if(1)
		{
		W5500_SPI_Init();//init FDW SPI0		
		//reset_w5500();											/*硬复位W5500*/
		set_w5500_mac();										/*配置MAC地址*/
		set_w5500_ip();											/*配置IP地址*/

		socket_buf_init(txsize, rxsize);		/*初始化8个Socket的发送接收缓存大小*/

		socket(SOCK_UDPS,Sn_MR_UDP,local_port,0); 
		
		IINCHIP_WRITE( Sn_DIPR0(SOCK_UDPS), remote_ip[0]);
		IINCHIP_WRITE( Sn_DIPR1(SOCK_UDPS), remote_ip[1]);
		IINCHIP_WRITE( Sn_DIPR2(SOCK_UDPS), remote_ip[2]);
		IINCHIP_WRITE( Sn_DIPR3(SOCK_UDPS), remote_ip[3]);
		IINCHIP_WRITE( Sn_DPORT0(SOCK_UDPS),(uint8_t)((remote_port & 0xff00) >> 8));
		IINCHIP_WRITE( Sn_DPORT1(SOCK_UDPS),(uint8_t)(remote_port & 0x00ff));

	//	W5500RevData = IINCHIP_READ(0x003900);
	//	W5500RevData = IINCHIP_READ(0x002E00);
		
		ptr_eth=0;
		ptr_eth = IINCHIP_READ( Sn_TX_WR0(2) );
		ptr_eth = ((ptr_eth & 0x00ff) << 8) + IINCHIP_READ(Sn_TX_WR1(2));
		addrbsb_eth = (uint32_t)(ptr_eth<<8) + (2<<5) + 0x10; 		
	  }
		//===========W5500====================================			
	}
	
	//================LG=========================

	while ( 1 )
    {
        uint32_t msg_type = 0;
        uint32_t msg_value = 0;
        unsigned int startTickCnt = 0;
        unsigned int diff_us = 0;
		
        if (-1 == msg_get(&msg_type, &msg_value))
            continue;

        switch (msg_type) {
        case MSG_TYPE_TASK:
            g_macops.cpu.get_lltimer(&startTickCnt);

            ((void (*)(void))msg_value)(); // 运行定时任务

            diff_us = g_macops.cpu.diff_us(startTickCnt);
            if (diff_us > 30000)
                printf("########Caution######## TASK %p RUN %d us\r\n", (void *)msg_value, diff_us);
            break;
        default:
            break;
        }
    }
}
