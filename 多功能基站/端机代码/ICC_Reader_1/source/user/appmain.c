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
#include <rftc_hopping_algo.h>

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
** ��������: module_init
** ��������: ��ģ���ʼ��
** �������: None
** �������: ��
** ����ֵ:   ��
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

    // ��ȡ�Ĵ���ֵ�����ô���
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
    unsigned int loc_HST_REGULATORY_REGION = REGION_UNDEFINED;
    /* pull in the current state machine index register - set by host*/
    tmpret = g_macops.hostif.loc_rd_reg(HST_REGULATORY_REGION,
                                        &loc_HST_REGULATORY_REGION);
    if(tmpret != 0)
    {
        /* this is BAD */
        g_macops.dbg.pr_ser("%s BAD - failed to read HST_REGULATORY_REGION"
                            " register???\r\n", __FUNCTION__);
        /* 保持算法处于明确的不可用区域，避免使用未初始化值。 */
        loc_HST_REGULATORY_REGION = REGION_UNDEFINED;
    }
    else
    {
        g_macops.dbg.pr_ser("Regulatory Region: ");

        if ((NUM_VALID_REGIONS > loc_HST_REGULATORY_REGION) &&
            (host_region_name_strings[loc_HST_REGULATORY_REGION] != NULL))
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

    /* 初始化自适应跳频算法，使用当前region设置 */
    hopping_algo_init_ex(loc_HST_REGULATORY_REGION, &g_macops);
    g_macops.dbg.pr_ser("hopping algo init with region=%u\r\n", loc_HST_REGULATORY_REGION);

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



void Tx_GPIO_Init(void)
{
	NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);	
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

    GPIO_InitStruct.Pin				= LL_GPIO_PIN_4;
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
    GPIO_InitStruct9.Pin				= LL_GPIO_PIN_3;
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

int main(void)
{
    /* Configure the Vector Table location add offset address ----*/
    SCB->VTOR = FLASH_APP1_ADDR;//����ƫ����

    module_init();
	
    timer_task_add(hostcmd_event_process, TASK_TIMER_START, TASK_TYPE_MAIN); 	// ����ͨѶ��������
	  timer_task_add(hostcmd_event_tick, TASK_TIMER_1S, TASK_TYPE_MAIN);			// ����������������
    
		Tx_GPIO_Init();
	
		CLEAR_BIT(GPIOD->PDOR, LL_GPIO_PIN_3);    // tx enable   //CLEAR_BIT   SET_BIT
		CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	//  	SW=0,two, SW=1,three	
	
	
	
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

            ((void (*)(void))msg_value)(); // ���ж�ʱ����

            diff_us = g_macops.cpu.diff_us(startTickCnt);
            if (diff_us > 30000)
                printf("########Caution######## TASK %p RUN %d us\r\n", (void *)msg_value, diff_us);
            break;
        default:
            break;
        }
    }
}
