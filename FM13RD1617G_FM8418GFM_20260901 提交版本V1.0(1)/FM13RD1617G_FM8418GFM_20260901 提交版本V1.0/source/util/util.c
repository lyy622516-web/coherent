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
#include "fm15f3xx_ll_cmu.h"
#include "util.h"

/* cycles per microsecond */
uint32_t us_ticks;
uint32_t ms_ticks;

/**
 * Initialises the Timer used by DELAY functions.
 *
 * \return always zero (success)
 */

int32_t DELAY_Init(void)
{
    us_ticks = LL_CMU_GetSysClock() / 1000000;
    ms_ticks = us_ticks * 1000;
	  
    /* turn on access to the DWT registers */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    /* enable the CPU cycle counter */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    return 0;
}

/**
 * Waits for a specific number of uS
 *
 * Example:<BR>
 * \code
 *   // Wait for 500 uS
 *   DELAY_Wait_uS(500);
 * \endcode
 * \param[in] uS delay
 * \return < 0 on errors
 */
int32_t DELAY_WaituS(uint32_t uS)
{
    uint32_t elapsed    = 0;
    uint32_t last_count = DWT->CYCCNT;
  
    for (;;) {
        uint32_t current_count = DWT->CYCCNT;
        uint32_t elapsed_uS;
        
        /* measure the time elapsed since the last time we checked */
        elapsed   += current_count - last_count;
        last_count = current_count;
    
        /* convert to microseconds */
        elapsed_uS = elapsed / us_ticks;
        if (elapsed_uS >= uS) {
            break;
        }
    
        /* reduce the delay by the elapsed time */
        uS -= elapsed_uS;
        
        /* keep fractional microseconds for the next iteration */
        elapsed %= us_ticks;
    }
    
    /* No error */
    return 0;
}

/**
 * Waits for a specific number of mS
 *
 * Example:<BR>
 * \code
 *   // Wait for 500 mS
 *   DELAY_Wait_mS(500);
 * \endcode
 * \param[in] mS delay
 * \return < 0 on errors
 */
int32_t DELAY_WaitmS(uint32_t mS)
{
    while (mS--)
    {
        DELAY_WaituS(1000);
    }

    /* No error */
    return 0;
}

/**
 * @brief Query the Delay timer for the current uS
 * @return A microsecond value
 */
uint32_t DELAY_GetuS(void)
{
    return DWT->CYCCNT / us_ticks;
}

/**
 * @brief Calculate time in microseconds since a previous time
 * @param[in] t previous time
 * @return time in us since previous time t.
 */
uint32_t DELAY_GetuSSince(uint32_t t)
{
    return DELAY_GetuS() - t;
}

/**
 * @brief Get the raw delay timer, useful for timing
 * @return Unitless value (uint32 wrap around)
 */
uint32_t DELAY_GetRaw(void)
{
    return DWT->CYCCNT;
}

/**
 * @brief Compare to raw times to and convert to us
 * @return A microsecond value
 */
uint32_t DELAY_DiffuS(uint32_t raw)
{
    uint32_t diff = DWT->CYCCNT - raw;  // 10-0xFFFFFFFF = 11, in 32bit system

    return diff / us_ticks;
}

/**
 * @brief Subtract two raw times and convert to us.
 * @return Interval between raw times in microseconds
 */
uint32_t DELAY_DiffuS2(uint32_t raw, uint32_t later)
{
    return (later - raw) / us_ticks;
}

/**
 * @brief Compare to raw times to and convert to ms
 * @return A ms value
 */
uint32_t DELAY_DiffmS(uint32_t raw)
{
    uint32_t diff = DWT->CYCCNT - raw;
    
    return diff / us_ticks / 1000;
}
