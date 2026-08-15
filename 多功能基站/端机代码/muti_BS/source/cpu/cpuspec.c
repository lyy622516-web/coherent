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
#include "board.h"
#include "flash.h"
#include "delay.h"

/* LOCAL function prototypes */
static int cpu_get_msctr(unsigned int* timestamp);
static int cpu_get_lltimer(unsigned int* timestamp);
static unsigned int cpu_diff_ms(unsigned int lltimer_stamp);
//static int cpu_delay_ms(unsigned int ms);
#ifndef BOOT_LOADER
static unsigned int cpu_diff_us(unsigned int lltimer_stamp);
static unsigned int cpu_diff_lltimer(unsigned int lltimer_stamp);
static int cpu_delay_us(unsigned int us);
static int cpu_reset_watchdog(void);
//
static int cpu_wr_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int vals);
static int cpu_rd_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int* vals);
static int cpu_cfg_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int inout,unsigned int pullupctl);
static int cpu_get_cfg_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int* inoutCfg, unsigned int* pullupctlCfg);
#endif // BOOT_LOADER

static int cpu_wr_nv(unsigned int addr, unsigned char* wrbuff,
                     unsigned int len);
static int cpu_rd_nv(unsigned int addr, unsigned char* rdbuff,
                     unsigned int len);
static int cpu_is_val_ptr(unsigned char* ptr, unsigned int type);
static int cpu_is_val_ram(unsigned char* ramptr, unsigned int bytelen);
static int cpu_reset_device(unsigned int magickey);
static int cpu_memcpy(void* to, void* from, unsigned int len, unsigned char bflag );
static int cpu_lock_nv_sector(unsigned int sector);
static int cpu_unlock_nv_sector(unsigned int sector);

//static int do_flash_commmand(unsigned int command, unsigned int page);

/* LOCAL CPU specific access structs */

/* Special purpose macro to get timer */
#define LLTIMER_REG (DWT->CYCCNT)

static struct macops* cpuspec_macops;
uint8_t dwtFlagvh = 0;
uint8_t dwtZeroCrossing = 0;
/**
	* @brief  IWDG_Configuration
	* @param  None
	* @retval None
	* LL_WDT_PERIOD_PERIOD8 // 2^8/S @1KHZ ~= 6.4ms*40=256ms
	* LL_WDT_PERIOD_PERIOD12 // 2^12/S @1KHZ ~= 102ms*40~=4s
	* LL_WDT_PERIOD_PERIOD15 // 2^15/S @1KHZ ~= 819ms*40 ~=32s
	* LL_WDT_PERIOD_PERIOD18 // 2^18/S @1KHZ ~= 6.55s*40
	* LL_WDT_PERIOD_PERIOD21 // 2^21/S @1KHZ ~= 52s*40
	* LL_WDT_PERIOD_PERIOD24 // 2^24/S @1KHZ = 419s*40
	* LL_WDT_PERIOD_PERIOD27 // 2^27/S @1KHZ ~= 3354s*40
	* LL_WDT_PERIOD_PERIOD30 // 2^30/S @1KHZ ~= 26843s*40
  */
void IWDG_Configuration(void)
{
    LL_WDT_Init(WDT0,LL_WDT_PERIOD_12);	//6.4*40=256ms
    LL_WDT_Start(WDT0);
    LL_WDT_FeedDog(WDT0);
}

int cpuspec_init(struct macops* themacops)
{
    int retval;
    retval = 0;
    /* init interrupt routines - TODO */
    SystemClock_Config();
    DelayInit(LL_CMU_GetSysClock()/1000000U);
    DELAY_Init();
    /* init watchdog - TODO*/

    /* setup function pointer in macops */
    cpuspec_macops = themacops;
    cpuspec_macops->cpu.get_msctr      = cpu_get_msctr;
    cpuspec_macops->cpu.get_lltimer    = cpu_get_lltimer;
    cpuspec_macops->cpu.diff_ms        = cpu_diff_ms;
    cpuspec_macops->cpu.delay_ms       = cpu_delay_ms;
#ifndef BOOT_LOADER
    cpuspec_macops->cpu.diff_us        = cpu_diff_us;
    cpuspec_macops->cpu.diff_lltimer   = cpu_diff_lltimer;
    cpuspec_macops->cpu.delay_us       = cpu_delay_us;
    cpuspec_macops->cpu.reset_watchdog = cpu_reset_watchdog;
    cpuspec_macops->cpu.wr_gpio        = cpu_wr_gpio;
    cpuspec_macops->cpu.rd_gpio        = cpu_rd_gpio;
    cpuspec_macops->cpu.cfg_gpio       = cpu_cfg_gpio;
    cpuspec_macops->cpu.get_cfg_gpio   = cpu_get_cfg_gpio;
#endif
    cpuspec_macops->cpu.wr_nv          = cpu_wr_nv;
    cpuspec_macops->cpu.rd_nv          = cpu_rd_nv;
    cpuspec_macops->cpu.is_val_ptr     = cpu_is_val_ptr;
    cpuspec_macops->cpu.is_val_ram     = cpu_is_val_ram;
    cpuspec_macops->cpu.reset_device   = cpu_reset_device;
    cpuspec_macops->cpu.memcpy         = cpu_memcpy;
    cpuspec_macops->cpu.lock_sector    = cpu_lock_nv_sector;
    cpuspec_macops->cpu.unlock_sector  = cpu_unlock_nv_sector;
    cpuspec_macops->cpu.beep_ctrl      = cpu_beep_ctrl;

    return retval;
}

/*
  cpu_get_msctr

  Description:
  Returns the current millisecond counter/timer value

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.get_msctr function pointer!

  IMPLEMENTATION LIMITATION - this function must be called
  within the maximum period interval timer wrap period otherwise
  it will get out of sync!
  This is 4,294,967,296 / 3003.4 (ticks/ms) = 1430035 milliseconds
    or 1430 seconds
    or 23.8 minutes

  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
  WHY DID WE DECIDE TO CREATE A MILLISECOND COUNTER
  vs simply returning the low level counter divided by the number of ticks
  in 1 millisecond? - Heres the answer:
  1) The number of nanosecond in a low level timer tick is 333
  2) therefore the number of nanoseconds in  32bits is
     333 * 4294967296 = 1430224109568 *nanoseconds*
  3) this means the number of milliseconds is = 1430224.109568
  4) this means the number of seconds is = 1430.224109568
  5) this means the number of minutes is = 23.8370684928
  6) We thought a 23 minute wrap time was not sufficient - so we created
     a 32bit millisecond counter that would allow a more acceptable in terms
     of wrap around - not to mention that 32bit millisecond counters are available
     on most operating systems.
  !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_get_msctr(unsigned int* timestamp)
{
    static unsigned int currval;
    int retval;
    unsigned int tickdiff;

    static unsigned int lastval = 0;
    static unsigned int msval   = 0;
    static unsigned int rem     = 0;

    retval = 0;
    currval = LLTIMER_REG;
    if(lastval > currval)
    {
        /* wrap - don't forget to add 1*/
        tickdiff = (0x0 - lastval) + currval;
    }
    else
    {
        /* calc number of ticks that have gone by */
        tickdiff  = (currval - lastval);
    }
    lastval = currval;

    tickdiff += rem;
    /* now - our "millisecond counter" */
    msval += (tickdiff >= ONE_LLTIMER_MS ? tickdiff/ONE_LLTIMER_MS : 0);
    rem = (tickdiff >= ONE_LLTIMER_MS ? tickdiff % ONE_LLTIMER_MS : tickdiff);

    /* set the callers value to the cacluated millisecond value */
    *timestamp = msval;

    return retval;
}

/*
  cpu_get_lltimer

  Description:
  Returns the current timer value for the mac's "low level timer"

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.get_lltimer function pointer!

  Note that one tick period of this timer is LLTIMER_TICK_NS
  (rounded up from 333.8675ns)

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_get_lltimer(unsigned int* timestamp)
{
    /* now all timer logic is based around the period interval
       timer which has sub-microsecond granularity (333 ns) */
    *timestamp = LLTIMER_REG;
    return 0;
}

/*
  cpu_diff_ms

  Description:
  Returns the difference in MILLIseconds since lltiemr_stamp

  CAVEAT
  - must call within the lltier wrap time = which is (0xFFFFFFFF*LLTIMER_TICK_NS)

  Returns (always) the difference since lltimer_stamp
*/
static unsigned int cpu_diff_ms(unsigned int lltimer_stamp)
{
    unsigned int retval = 0, rem1 = 0, rem2 = 0, diff1 = 0, diff2 = 0, curr;
    /* get current ticks */
    curr = LLTIMER_REG;

    if(curr< lltimer_stamp)
    {
        /* wrap condition - don't forget to add 1*/
        diff1 = (0xFFFFFFFF - lltimer_stamp + 1) / ONE_LLTIMER_MS;
        rem1 = diff1 % ONE_LLTIMER_MS;
        rem2 = curr % ONE_LLTIMER_MS;
        diff2 = curr / ONE_LLTIMER_MS;
    }
    else
    {
        /* now wrap - simple calc */
        diff1 = (curr - lltimer_stamp) / ONE_LLTIMER_MS;
        rem1 = diff1 % ONE_LLTIMER_MS;
    }

    retval = diff1 + diff2;
    if((rem1 + rem2) >= ONE_LLTIMER_MS)
    {
        retval += 1;
    }

    return retval;
}

/*
  cpu_diff_ms

  Description:
  Returns the difference in MILLIseconds since lltiemr_stamp

  CAVEAT
  - must call within the lltier wrap time = which is (0xFFFFFFFF*LLTIMER_TICK_NS)

  Returns (always) the difference since lltimer_stamp
*/
unsigned int cpu_diff_ms_once(unsigned int lltimer_stamp)//不能嵌套调用
{
    unsigned int retval = 0,curr;
    /* get current ticks */
    curr = LLTIMER_REG;

    if((curr< lltimer_stamp))
    {
        if (dwtZeroCrossing==0)
        {
            dwtFlagvh++;
            dwtZeroCrossing = 1;
        }
    }
    else
    {
        dwtZeroCrossing = 0;
    }
    retval = 0xFFFFFFFF/ONE_LLTIMER_MS*dwtFlagvh + (0xFFFFFFFF%ONE_LLTIMER_MS)*dwtFlagvh/ONE_LLTIMER_MS + curr/ONE_LLTIMER_MS - lltimer_stamp/ONE_LLTIMER_MS ;//23860 ms + 167296tick
    return retval;
}


/*
  cpu_delay_ms

  Description:
  cpu specific millisecond delay function

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.delay_ms function pointer!

  Test status: tested visually against a stopwatch and debug
  serial output (1000 ms seems to be coming in very close to 1 second)

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
int cpu_delay_ms(unsigned int ms)
{
    unsigned int start, end, diff, msloop, wrap;

#ifdef CPU_MSDELAY_INST
    unsigned int inst_before, inst_after;
    inst_before = LLTIMER_REG;
#endif //CPU_USDELAY_INST

    /* this code attempts to get as close to a 1 millisecond delay as possible
       amd only going over by as much as 1 timer tick.*/
    for (msloop = 0; msloop < ms; msloop++)
    {
        wrap = 0;
        start = LLTIMER_REG;
        diff = 0xFFFFFFFF - start;
        if (diff < ONE_LLTIMER_MS)
        {
            end = ONE_LLTIMER_MS - diff;
            wrap = 1;
        }
        else
        {
            end = start + ONE_LLTIMER_MS;
        }
        if (wrap)
        {
            /* this loop waits until the timer has wrapped */
            while((LLTIMER_REG <= 0xFFFFFFFF) && (LLTIMER_REG >= start)) {}
        }
        while(LLTIMER_REG < end) {}
    }

#ifdef CPU_MSDELAY_INST
    inst_after = LLTIMER_REG;
    cpuspec_macops->dbg.pr_ser("%s inst: ns = 0x%x\r\n", __FUNCTION__, (inst_after > inst_before ?
                               (inst_after - inst_before) * LLTIMER_TICK_NS
                               : 0));
#endif //CPU_USDELAY_INST
    return 0;
}

#ifndef BOOT_LOADER
/*
  cpu_diff_us

  Description:
  Returns the difference in MICROseconds since lltiemr_stamp

  CAVEAT
  - must call within the lltier wrap time = which is (0xFFFFFFFF*LLTIMER_TICK_NS)

  Returns (always) the difference since lltimer_stamp
*/
static unsigned int cpu_diff_us(unsigned int lltimer_stamp)
{
    unsigned int diff1, curr;

    /* get current ticks */
    curr = LLTIMER_REG;

    if (curr < lltimer_stamp)
    {
        // wrap case
        diff1 = (0 - lltimer_stamp) + curr;
    }
    else
    {
        diff1 = curr - lltimer_stamp;
    }

    return (diff1 / ONE_LLTIMER_US);
}

static unsigned int cpu_diff_lltimer(unsigned int lltimer_stamp)
{
    unsigned int diff1, curr;

    /* get current ticks */
    curr = LLTIMER_REG;

    if (curr < lltimer_stamp)
    {
        // wrap case
        diff1 = (0 - lltimer_stamp) + curr;
    }
    else
    {
        diff1 = curr - lltimer_stamp;
    }

    return diff1;
}

/*
  cpu_delay_us

  Description:
  cpu specific microsecond delay function

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.delay_us function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_delay_us(unsigned int us)
{
    static unsigned int start, end, diff, wait, wrap;
    static unsigned int tuning;

#ifdef CPU_USDELAY_INST
    unsigned int inst_before, inst_after;
    inst_before = LLTIMER_REG;
#endif //CPU_USDELAY_INST

    if(us > 1)
    {
        us -= CPU_US_TUNING_FOVR;
    }
    else if(us == 0)
    {
        /* short circuit - no error*/
        goto done_exit;
    }

    if(us <= MAX_LLTIMER_US)
    {
        /* we can go directly with ticks! */
        wait = us * ONE_LLTIMER_US;
        start = LLTIMER_REG;
        if((0xFFFFFFFF - start) < wait)
        {
            /* logic to support wrap */
            end = (0xFFFFFFFF - start);
            end = end + (wait - end);
            /* wait for wrap */
            while((LLTIMER_REG <= 0xFFFFFFFF) && (LLTIMER_REG >= start)) {}
        }
        else
        {
            end = start + wait;
        }
        /* now wait until we end the end tick count */
        while(LLTIMER_REG < end) {}
    }
    else
    {
        /* have to go with a looping approach - this logic is a little
           stale since I added the more accurate logic in the if
           block above.*/
        /* tuning algo to gain accuracy - for every CPU_US_TUNING_BASE
           microseconds of delay requested by the caller we subtract
           CPU_US_TUNING_SUB from the outer microsecond loop counter
           - the idea is to basically remove loop and funtion overhead delay.
           - i've tested this in csmdebugshell.c, csmsh_ustest()*/
        tuning = (us / CPU_US_TUNING_BASE) * CPU_US_TUNING_SUB;
        us -= tuning;
        us += ((us / 16)*2);

        /* this code attempts to get as close to a 1 microsecond delay as possible
           amd only going over by as much as 1 timer tick.*/
        for (wait = 0; wait < us; wait++)
        {
            wrap = 0;
            start = LLTIMER_REG;
            diff = 0xFFFFFFFF - start;
            if (diff < ONE_LLTIMER_US)
            {
                /* account for zero */
                end = ONE_LLTIMER_US - diff - 1;
                wrap = 1;
            }
            else
            {
                end = start + ONE_LLTIMER_US;
            }
            if (wrap)
            {
                /* this loop waits until the timer has wrapped */
                while((LLTIMER_REG <= 0xFFFFFFFF) && (LLTIMER_REG >= start)) {}
            }
            while(LLTIMER_REG < end) {}
        }
    }

#ifdef CPU_USDELAY_INST
    inst_after = LLTIMER_REG;
    cpuspec_macops->dbg.pr_ser("%s inst: ns = 0x%x\r\n", __FUNCTION__, (inst_after > inst_before ?
                               (inst_after - inst_before) * LLTIMER_TICK_NS
                               : 0));
#endif //CPU_USDELAY_INST

done_exit:
    return 0;
}

/*
  cpu_reset_watchdog

  Description:
  cpu specific watchdog reset function.

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.reset_watchdog function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_reset_watchdog(void)
{
    uint32_t rstrcd;
    if(LL_ALM_IsActiveReset_RecordC(rstrcd)==RESET)		//判断是否wdt复位
    {
        cpu_beep_ctrl(ON, 3, 500);
    }
    /*Add support for cpu_reset_watchdog */
    LL_WDT_FeedDog(WDT0);
    return 0;
}

/*
  cpu_wr_gpio

  Description:
  cpu specific GPIO write function

  For each bit that is set to 1 in 'mask' the correspoinding
  IO line will be set to the value specified in 'vals' where
  1 == HIGH voltage level and 0 == LOW voltage level.

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.wr_gpio function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_wr_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int vals)
{
    int retval = 0;

    if(vals)
    {
        LL_GPIO_SetOutputPin(GPIOx,PinMask);
    }
    else
    {
        LL_GPIO_ResetOutputPin(GPIOx,PinMask);
    }

    return retval;
}

/*
  cpu_rd_gpio

  Description:
  cpu specific GPIO read function

  TODO: update these docs...

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.rd_gpio function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_rd_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int* vals)
{
    int retval = 0;
	
//	  *         @arg @ref LL_GPIO_DIRECTION_IN
//  *         @arg @ref LL_GPIO_DIRECTION_OUT
	if(LL_GPIO_GetPinDir(GPIOx,PinMask)==LL_GPIO_DIRECTION_IN)
	{
		*vals = LL_GPIO_ReadInputDataBit(GPIOx,PinMask);
	}
	else
	{
		*vals = LL_GPIO_ReadOutputDataBit(GPIOx,PinMask);
	}

    return retval;
}

/*
  cpu_cfg_gpio

  Description:
  cpu specific GPIO configuration function

  This function scans 'mask' for bits set to 1, for each bit set to 1
  the GPIO line is enabled for input or output based on the
  correspoinding bit in 'inout'. Bits in 'inout' set to 1 will configure
  the line for output, bits in 'inout' set to 0 will configure the line
  for input.

  The 'pullupctl' determines if the lines should have internal pullups
  enabled (corresponding mask bit==1) or disabled (corresponding bit==0).

  Note that the safest mode for a pin is generally input with the
  pullup enabled (which is also the default state for
  Atmel AT91SAM7S256 CPUs)

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.cfg_gpio function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_cfg_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask,
                        unsigned int inout,
                        unsigned int pullupctl)
{
    int retval = 0;
    LL_GPIO_SetPinMux(GPIOx,PinMask,LL_GPIO_ALT_GPIO);
    LL_GPIO_SetPinSlewRate(GPIOx,PinMask,LL_GPIO_SLEWRATE_HIGH);
    LL_GPIO_SetPinDir(GPIOx,PinMask,inout);		//LL_GPIO_DIRECTION_IN;LL_GPIO_DIRECTION_OUT
    LL_GPIO_SetPinPull(GPIOx,PinMask,pullupctl);

    if(inout == LL_GPIO_DIRECTION_OUT)
    {
        LL_GPIO_SetPinOD(GPIOx,PinMask,LL_GPIO_OUTPUT_NOOPENDRAIN);
    }

    return retval;
}

/*
  cpu_get_cfg_gpio

  Description:
  cpu specific GPIO configuration get function

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_get_cfg_gpio(GPIO_TypeDef *GPIOx, uint32_t PinMask,
                            unsigned int* inoutCfg, unsigned int* pullupctlCfg)
{
    int retval = 0;
    *inoutCfg = LL_GPIO_GetPinDir(GPIOx,PinMask);
    *pullupctlCfg = LL_GPIO_GetPinPull(GPIOx,PinMask);
    return retval;
}
#endif // BOOT_LOADER

/*
  cpu_wr_nv

  Description:
  Low level non-volatile page oriented write function

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.wr_nv function pointer!

  Modules calling this function must do buffering to avoid
  thrashing flash pages with needless erase/program cycles - or at least
  recognize that flash pages being "written to" will be erased and then
  programmed and that this should be done as sparingly as possible as
  there are only a limited number of times a given page can be
  erased/programmed.

  WARNING - this function does not do a "read-before-write" when the caller's
  is attempting to write bytes that don't align to the end of a page boundary.
  that caller should perform this read-buffer-modify-write using cpu_rd_nv.

  See BOARD_NV_WR_xxx defines (in board header - elkhorn.h)

  All reads / writes to NV memory should be done using the address
  range defined by BOARD_NV_BASEADDR and (BOARD_NV_BASEADDR+BOARD_NV_SIZE-1)

  Argument details:
  addr   - flash page address ( must be BOARD_NV_WR_SIZE_BYTES aligned)
  wrbuff - caller supplied data to be written
  len    - lengh of data, in bytes, from caller's 'wrbuff' to be written.
           This can be less than BOARD_NV_PAGE_SIZE_BYTES, in which case the remaining bytes
           will be left unprogrammed. It is also permissible that 'len' be greater
           than BOARD_NV_PAGE_SIZE_BYTES
           len must also be an even multiple of BOARD_NV_RD_WORD_SIZE

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_wr_nv(unsigned int addr,
                     unsigned char* wrbuff,
                     unsigned int len)
{
    int retval = 0;
    int tmpret = 0;
	
    /* don't enable this unless running from ram! */
#ifdef RAMEXEC_BUILD
#ifdef CPU_NV_WRITES
    cpuspec_macops->dbg.pr_ser("+%s addr=0x%x len=0x%x\r\n",
                               __FUNCTION__, addr, len);
#endif //CPU_NV_WRITES
#endif //RAMEXEC_BUILD

    /* bounds check addr and addr+len */
    tmpret = cpu_is_val_ptr((unsigned char*)addr, CPUSPEC_PTRTYPE_NV);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV;
        goto done_exit;
    }
    tmpret = cpu_is_val_ptr((unsigned char*)(addr+len-1), CPUSPEC_PTRTYPE_NV);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV;
        goto done_exit;
    }
    /* sanity check caller's pointer + len to make sure it resides withing
       physical RAM - just to avoid going off into the weeds */
    tmpret = cpu_is_val_ram(wrbuff, len);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_RAM;
        goto done_exit;
    }
    /* now - make sure the caller's flash address is aligned to start of page*/
    if((addr & (BOARD_NV_WR_SIZE_BYTES-1)) != 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV_ALIGN;
        goto done_exit;
    }
    /* check length alignment */
    if((len < BOARD_NV_RD_WORD_SIZE) ||
            ((len & (BOARD_NV_RD_WORD_SIZE-1)) != 0))
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV_ALIGN;
        goto done_exit;
    }

    /* ok - now start writing to the flash controller buffer, word by word
          - causing the write to go through on page boundaries by sending
            the write command*/
    if(FLASH_Write(addr,(u32*)wrbuff,len/4))
    {
        retval = -1;
        macerrno = IO_NV_PROG_ERR;
        goto done_exit;
    }

done_exit:

    return retval;
}

/*
  cpu_rd_nv

  Description:
  Non-volatile read function (byte oriented)

  See BOARD_NV_RD_xxx defines (in board header - elkhorn.h)

  All reads / writes to NV memory should be done using the address
  range defined by BOARD_NV_BASEADDR and (BOARD_NV_BASEADDR+BOARD_NV_SIZE-1)

  Argument details:
  addr   - must be BOARD_NV_RD_SIZE_BYTES aligned
  rdbuff - caller supplied buffer to recieve data
  len    - lengh of data to be stored in caller's rdbuff. This can be less than
           BOARD_NV_RD_SIZE_BYTES. It is also permissible that this be greater
           than BOARD_NV_RD_SIZE_BYTES

  Note that many mac modules will access this function indirectly
  via the macops->cpuops.rd_nv function pointer!

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_rd_nv(unsigned int addr,
                     unsigned char* rdbuff,
                     unsigned int len)
{
    int retval = 0;

    int tmpret = 0;
    unsigned int x = 0;
    unsigned char* bytesrc = 0;

#ifdef CPU_NV_READS
    cpuspec_macops->dbg.pr_ser("+%s addr=0x%x len=0x%x\r\n",
                               __FUNCTION__, addr, len);
#endif //CPU_NV_READS

    /* bounds check addr and addr+len */
    tmpret = cpu_is_val_ptr((unsigned char*)addr, CPUSPEC_PTRTYPE_NV);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV;
        goto done_exit;
    }
    tmpret = cpu_is_val_ptr((unsigned char*)(addr+len-1), CPUSPEC_PTRTYPE_NV);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_NV;
        goto done_exit;
    }
    /* sanity check their pointer + len to make sure it resides withing
       physical RAM - just to avoid going off into the weeds */
    tmpret = cpu_is_val_ram(rdbuff, len);
    if(tmpret == 0)
    {
        retval = -1;
        macerrno = IO_INVAL_PTR_RAM;
        goto done_exit;
    }

    /* ok, pointers good, setup our source pointer */
    bytesrc = (unsigned char*)addr;
    /* loop - reading byte by byte - if we really needed data
       read optomization we can add a loop to do 32bit reads here and
       have byte reads for the non 32bit remainder bytes*/
    for (x = 0 ; x < len; x++)
    {
        *(rdbuff + x) = *(bytesrc + x);
    }

done_exit:
    return retval;
}

/*
  cpu_is_val_ptr

  Description:
  Performs a pointer check on the 'ptr' arg based on the requested
  type value (see CPUSPEC_PTRTYPE_xxx values in cpuspec.h).

  LIMITATION - currently only one type is allowed at a given type
  more code will have to be added to check multiple types if required.

  Returns on Success:
  0 - ptr is invalid according to type
  1 - ptr falls withing the address range specific by type

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_is_val_ptr(unsigned char* ptr, unsigned int type)
{
    int retval = 1;

    int check = 0;
    check = (unsigned int)ptr;

    switch(type)
    {
    case CPUSPEC_PTRTYPE_RAM:
        if((check < BOARD_RAM_BASEADDR) ||
                (check >= (BOARD_RAM_BASEADDR + BOARD_RAM_SIZE)))
        {
            retval = 0;
        }
        break;

    case CPUSPEC_PTRTYPE_NV:
        if((check < BOARD_NV_BASEADDR) ||
                (check >= (BOARD_NV_BASEADDR + BOARD_NV_SIZE)))
        {
            retval = 0;
        }
        break;

    case CPUSPEC_PTRTYPE_NV_BL:
        if((check < BOARD_NV_BOOT_BASEADDR) ||
                (check >= (BOARD_NV_BOOT_BASEADDR + BOARD_NV_BOOT_SECTOR_SIZE)))
        {
            retval = 0;
        }
        break;

    default:
        retval = -1;
    }

    return retval;
}

/*
  cpu_is_val_ram

  Description:
  Validates that the pointer + length falls withing RAM memory

  ramptr - the base address
  len    - length in bytes to check

  Returns on Success:
  0 - invalid ram - falls OUTSIDE valid ram ranges
  1 - valid ram - falls WITHIN valid ram ranges

  Returns on Failure:
  -1 and macerrno set appropriately
 */
static int cpu_is_val_ram(unsigned char* ramptr, unsigned int bytelen)
{
    int retval = 1;

    int tmpret = 0;
    tmpret = cpu_is_val_ptr(ramptr, CPUSPEC_PTRTYPE_RAM);
    if(tmpret == 0)
    {
        retval = 0;
        goto done_exit;
    }

    tmpret = cpu_is_val_ptr((ramptr + (bytelen - 1)), CPUSPEC_PTRTYPE_RAM);
    if(tmpret == 0)
    {
        retval = 0;
        goto done_exit;
    }

done_exit:

    return retval;
}

/*
  cpu_reset_device

  Description:
  Central function for resetting the device - cpu and board specific!

  magickey MUST be ==  RESET_DEVICE_MAGIC_KEY - this is just a safety measure
  so that if this function is called accidentally (i.e. via incorrect ptr it will return
  a -1 error )

  Never returns on success: reboots the device
  Returns on failure: -1 and macerrno set appropriately

*/
static int cpu_reset_device(unsigned int magickey)
{
    int retval = 0;
    if(magickey != RESET_DEVICE_MAGIC_KEY)
    {
        retval = -1;
        macerrno = CSM_ERR_BAD_RESET_KEY;
        goto done_exit;
    }
#if 0
#ifndef BOOT_LOADER
    /* ensure OEM config is flushed - this should be changed
     to provide a better abstraction in the future */
    cpuspec_macops->oemcfg.flush();
#endif
#endif
    /* store the macerrno so the last error can be reported by
       the bootloader if requested */
    cpuspec_macops->handshakeif.setLastError(LAST_ERROR_KEY, macerrno);
    /* wait 200 milliseconds for good measure - hack hack */
    cpuspec_macops->cpu.delay_ms(200);
    NVIC_SystemReset();
    /* if we get here something bad happened and we didn't reset */
    retval = -1;
    macerrno = CSM_ERR_DEV_RESET_FAILED;

done_exit:
    return retval;
}

/*
  cpu_memcpy
  Local memory copy routine that skips any sanity checks if the bflag parameter is non-zero or
  performs the sanity checks if the bflag parameter is zero.

  Returns on success
  0 - the memory was copied

  Returns on failure
  -1 - the memory range failed sanity check
*/
static int cpu_memcpy(void* to, void* from, unsigned int len, unsigned char bflag )
{
    int retval = 0;

    unsigned int x;
    unsigned char* toaddr = (unsigned char*)to;
    unsigned char* fromaddr = (unsigned char*)from;

    if( bflag )
    {
        /* check "to" range */
        for (x = 0; x < len; x++)
        {
            if(cpuspec_macops->cpu.is_val_ptr((toaddr + x),CPUSPEC_PTRTYPE_RAM) != 1)
            {
                retval = -1;
                macerrno = CSM_ERR_NVMEMUPD_INT_MEMBNDS;
                goto done_exit;
            }
        }

        /* check "from" range */
        for (x = 0; x < len; x++)
        {
            if(cpuspec_macops->cpu.is_val_ptr((fromaddr + x),CPUSPEC_PTRTYPE_RAM) != 1)
            {
                retval = -1;
                macerrno = CSM_ERR_NVMEMUPD_INT_MEMBNDS;
                goto done_exit;
            }
        }
    }

    /* if we get here we are good to copy */
    for (x = 0; x < len; x++)
    {
        *(toaddr + x) = *(fromaddr + x);
    }

done_exit:

    return retval;
}



/*
  cpu_lock_nv_sector

  Description:
  Low level non-volatile sector lock function

  The input sector will be validated and the flash sector lock sequence will
  be performed.

  Argument details:
  sector  - flash sector/region (0-15) to be locked

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int cpu_lock_nv_sector(unsigned int sector)
{
    int retval = 0;
    return retval;
}


/*
  cpu_unlock_nv_sector

  Description:
  Low level non-volatile sector unlock function

  The input sector will be validated and the flash sector unlock sequence will
  be performed.

  Argument details:
  sector  - flash sector/region (0-15) to be unlocked

  Returns on Success:
  0

  Returns on Failure:
  -1 and macerrno set appropriately
*/
static int cpu_unlock_nv_sector(unsigned int sector)
{
    int retval = 0;
    return retval;

}


/* EOF - cpuspec.c */


