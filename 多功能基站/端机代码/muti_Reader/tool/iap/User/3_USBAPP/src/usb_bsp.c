/**
  ******************************************************************************
  * @file    usb_bsp.c
  * @author  fmsh
  * @version V1.0.0
  * @date    2019.07
  * @brief   usb device configuration template file
  ******************************************************************************
  */

#include "function.h"

#include "board.h"
#include "usb_bsp.h"

/*!
 * @brief Delay function bases on while loop, every loop includes three instructions.
 *
 * @param count  Counts of loop needed for dalay.
 */
#if defined(__CC_ARM) /* This macro is arm v5 specific */
/* clang-format off */
__ASM static void delay_loop(uint32_t count)
{
loop
    SUB  R0, R0, #1
    CMP  R0, #0
    BNE  loop
    BX   LR
}
/* clang-format on */
#elif defined(__ARMCC_VERSION) || defined(__GNUC__)
/* Cortex-M0 has a smaller instruction set, SUBS isn't supported in thumb-16 mode reported from __GNUC__ compiler,
 * use SUB and CMP here for compatibility */
static void delay_loop(uint32_t count)
{
    __ASM volatile("    MOV    R0, %0" : : "r"(count));
    __ASM volatile(
        "loop%=:                        \n"
        "    SUB    R0, R0, #1          \n"
        "    CMP    R0, #0              \n"
        "    BNE    loop%=              \n"
    ::
    );
}
#elif defined(__ICCARM__)
/* __CC_ARM also support */
static void delay_loop(uint32_t count)
{
    __ASM volatile(
        "loop:                          \n"
        "    SUB    R0, R0, #1          \n"
        "    CMP    R0, #0              \n"
        "    BNE    loop                \n"
    );
}
#endif /* defined(__CC_ARM) */

/*!
 * @brief Delay at least for some time.
 *  Please note that, this API uses while loop for delay, different run-time environments make the time not precise,
 *  if precise delay count was needed, please implement a new delay function with hardware timer.
 *
 * @param numberOfUs  Delay time in unit of microsecond.
 */
void sw_delay_us(uint32_t usec)
{
    uint32_t clockFreqInMHz = LL_CMU_GetSysClock()/1000000U;

    volatile uint32_t count = usec * clockFreqInMHz;

    /* Divide value may be different in various environment to ensure delay is precise.
     * Every loop count includes three instructions, due to Cortex-M7 sometimes executes
     * two instructions in one period, through test here set divide 1.5. Other M cores use
     * divide 4. By the way, divide 1.5 or 4 could let odd count lost precision, but it does
     * not matter because other instructions outside while loop is enough to fill the time.
     */
#if (__CORTEX_M == 7)
    count = count / 3U * 2U;
#else
    count = count / 4U;
#endif
    delay_loop(count);
}

void sw_delay_ms(uint32_t msec)
{
    uint32_t clockFreqInKHz = LL_CMU_GetSysClock()/1000U;

    volatile uint32_t count = msec * clockFreqInKHz;

    /* Divide value may be different in various environment to ensure delay is precise.
     * Every loop count includes three instructions, due to Cortex-M7 sometimes executes
     * two instructions in one period, through test here set divide 1.5. Other M cores use
     * divide 4. By the way, divide 1.5 or 4 could let odd count lost precision, but it does
     * not matter because other instructions outside while loop is enough to fill the time.
     */
#if (__CORTEX_M == 7)
    count = count / 3U * 2U;
#else
    count = count / 4U;
#endif
    delay_loop(count);
}

//USB OTG 底层IO初始化
//pdev:USB OTG内核结构体指针
void USB_OTG_BSP_Init(USB_OTG_CORE_HANDLE *pdev)
{
    SET_BIT(USB_DEV->DCTL, 0x02U);    //USB soft disconnect
    
    USB_OTG_BSP_mDelay(40);
    
    WRITE_REG(USB_PHY->PHYCFG, 0x0U);   //reset usb phy
    USB_OTG_BSP_mDelay(10);

    SET_BIT(PMU->PSWRDY, 0x08000000U);  //power switch rdy usb
    SET_BIT(PMU->PSWEN, 0x10U);         //power switch en usb

    LL_CMU_IDLE_EnableFLL();            //RUN/WAIT USB48MHz switch

    /* cfg usb_phy_clk(12MHz) */
    //if usb_phy_clk is gated, then use internal 12MHz clock.
    LL_CMU_IDLE_CloseModuleClk(LL_CMU_MDCLK_USBPHY);
    LL_CMU_ConfigUSBPhyClk(LL_CMU_USBPHYCLK_OSCCLK, LL_CMU_REUSEDIV3_DIV1);

    /* cfg usbphy_48m cnt*/
    WRITE_REG(USB_PHY->PHYCFG, 0x08000U);
    LL_CMU_SetUSB48MReadyCnt(0xFFU);
    while (LL_CMU_IsReady_USB48M() == 0U)    //wait for USB 48MHz clock ready
    {
    }

    /* cfg 48mhz to usb controller*/
    LL_CMU_SetUSBFSClkSrc(LL_CMU_USBFSCLK_USB48M); //LL_USBFSCLK_PLL,LL_USBFSCLK_USB48M

    /* enable usb moudle */
    LL_CMU_IDLE_OpenModuleClk(LL_CMU_MDCLK_USBFS);
}

//USB OTG 中断设置,开启USB FS中断
//pdev:USB OTG内核结构体指针
void USB_OTG_BSP_EnableInterrupt(USB_OTG_CORE_HANDLE *pdev)
{
    NVIC_SetPriorityGrouping(0);
    NVIC_SetPriority(USB_IRQn, 3);
    NVIC_EnableIRQ(USB_IRQn);
}
//USB OTG 中断设置,开启USB FS中断
//pdev:USB OTG内核结构体指针
void USB_OTG_BSP_DisableInterrupt(void)
{
    NVIC_DisableIRQ(USB_IRQn);
}
//USB OTG 端口供电设置(本例程未用到)
//pdev:USB OTG内核结构体指针
//state:0,断电;1,上电
void USB_OTG_BSP_DriveVBUS(USB_OTG_CORE_HANDLE *pdev, uint8_t state)
{
}
//USB_OTG 端口供电IO配置(本例程未用到)
//pdev:USB OTG内核结构体指针
void  USB_OTG_BSP_ConfigVBUS(USB_OTG_CORE_HANDLE *pdev)
{
}
//USB_OTG us级延时函数
/**
  * @brief  USB_OTG_BSP_uDelay
  *         This function provides delay time in micro sec
  * @param  usec : Value of delay required in micro sec
  * @retval None
  */
void USB_OTG_BSP_uDelay (const uint32_t usec)
{
    sw_delay_us(usec);
}

//USB_OTG ms级延时函数
/**
  * @brief  USB_OTG_BSP_mDelay
  *          This function provides delay time in milli sec
  * @param  msec : Value of delay required in milli sec
  * @retval None
  */
void USB_OTG_BSP_mDelay (const uint32_t msec)
{

    sw_delay_ms(msec);

}



