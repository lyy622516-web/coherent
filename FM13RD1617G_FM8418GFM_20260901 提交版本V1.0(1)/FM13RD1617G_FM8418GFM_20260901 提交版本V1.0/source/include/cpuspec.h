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
#ifndef __CPUSPEC_H__
#define __CPUSPEC_H__

#include <mac.h>

/* Used in conjunction with the bFlag parameter of the memcpy routine. Indicates whether to
   perform a sanity check of the destination and source copy locations before doing the memcopy op. */
#define CPU_MEMCPY_CHECK   1
#define CPU_MEMCPY_NOCHECK 0

/* read only pointer definition ..for use with special purpose
   non-volatile memory stuff */
typedef const char* READONLYPTR;

/* Pointer type value for use with cpu_ops.is_val_ptr() function */
#define CPUSPEC_PTRTYPE_RAM       0x00000001
#define CPUSPEC_PTRTYPE_NV        0x00000002
#define CPUSPEC_PTRTYPE_NV_BL     0x00000003 /* bootloader pointer type */
/* FYI - we could also add CPUSPEC_PTRTYPE_PERIPH for cpu peripherals */

/* magic value for calling the cpu_ops.reset_device() function - to make it safer */
#define RESET_DEVICE_MAGIC_KEY 0x123537

/* CPU operations struct
   contains function pointers to abstract embedded CPU
   hardware peripherals and logic */
struct cpu_ops
{
  /* see cpuspec.c, cpu_get_msctr() for details*/
  int (*get_msctr)(unsigned int* timestamp);

  /* see cpuspec.c, cpu_get_timer0() for details*/
  int (*get_lltimer)(unsigned int* timestamp);
    
  /* returns the number of milliseconds since lltimer_stamp
     - use with get_lltimer */
  unsigned int (*diff_ms)(unsigned int lltimer_stamp);

  /* see cpuspec.c, cpu_delay_ms() for details*/
  int (*delay_ms)(unsigned int ms);

#ifndef BOOT_LOADER
  /* returns the number of microseconds since lltimer_stamp
     - use with get_lltimer */
  unsigned int (*diff_us) (unsigned int lltimer_stamp);

  /* returns the number of lltimer ticks since lltimer_stamp
     - use with get_lltimer */
  unsigned int (*diff_lltimer) (unsigned int lltimer_stamp);

  /* see cpuspec.c, cpu_delay_us() for details*/
  int (*delay_us)(unsigned int us);

  /* see cpuspec.c, cpu_reset_watchdog() for details */
  int (*reset_watchdog)(void);

  /* see cpuspec.c, cpu_wr_gpio() for details */
  int (*wr_gpio)(GPIO_TypeDef *GPIOx, uint32_t PinMask,unsigned int vals);

  /* see cpuspec.c, cpu_rd_gpio() for details */
  int (*rd_gpio)(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int* vals);

  /* see cpuspec.c, cpu_cfg_gpio() for details */
  int (*cfg_gpio)(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int inout, unsigned int pullupctl);

  /* see cpuspec.c, get_cfg_gpio() for details */
  int (*get_cfg_gpio)(GPIO_TypeDef *GPIOx, uint32_t PinMask, unsigned int* inoutCfg, unsigned int* pullupctlCfg);
#endif // BOOT_LOADER

  /* see cpuspec.c, cpu_wr_nv() for details */
  int (*wr_nv)(unsigned int addr, unsigned char* wrbuff,
               unsigned int len);

  /* see cpuspec.c, cpu_rd_nv() for details */
  int (*rd_nv)(unsigned int addr, unsigned char* rdbuff,
               unsigned int len);

  /* does a basic check on the pointer address to ensure it
     withing range of the requested type flags
     - see CPUSPEC_PTRTYPE_xxx defines*/
  int (*is_val_ptr)(unsigned char* ptr, unsigned int type);

  /* performs a basic check to see if the buffer
     falls within valid RAM ranges (not for NV or peripherals!)*/
  int (*is_val_ram)(unsigned char* ramptr, unsigned int bytelen);

  /* peforms a board and cpu specific reset!
     - called by low level host interface modules
     - called by nv mem update module */
  int (*reset_device)(unsigned int magickey);

  /* performs memcpy operation with an optional sanity check of the to/from pointers. */
  int (*memcpy)(void* to, void* from, unsigned int len, unsigned char bflag );

  /* see cpuspec.c, cpu_lock_nv_sector() for details */
  int (*lock_sector)(unsigned int sector);

  /* see cpuspec.c, cpu_unlock_nv_sector() for details */
  int (*unlock_sector)(unsigned int sector);
	
	int (*beep_ctrl)(unsigned int sw, unsigned int level, unsigned int t);
	
};

/* LLTIMER_TICK_NS - The number of nanoseconds in one
   "low level timer" tick!
    On Atmel we use the Periodic interval timer (aka PIT) as the main
    low level timer/counter the our time related functionality.
    The PIT gives us pretty good nanosecond granularity.
    See cpuspec_init() for exact details on this timer's
    setup */
#define LLTIMER_TICK_NS 6  

/* ONE_LLTIMER_US - Number of low level timer ticks in one microsecond.
   See cpuspec.c, cpuspec_init()
   Note that this is rounded up ever so slightly to assure
   delay functions wait at least 1 micro-second - (1000/ONE_LLTIMER_TICK_NS)*/
#define ONE_LLTIMER_US us_ticks

/* The maxumim number of microseconds in the low level timer */
#define MAX_LLTIMER_US 0x55555555

/* ONE_LLTIMER_MS - Number of low level timer ticks in one millisecond
   This is used by cpu_get_msctr - see cpuspec.c, cpu_get_msctr() */
#define ONE_LLTIMER_MS ms_ticks

/* ONE_LLTIMER_S - Number of low level timer ticks in 1 second */
#define ONE_LLTIMER_S  ms_ticks*1000

/* some defines used by cpu_delay_us */
#define CPU_US_TUNING_BASE 4 /* WARNING - this should be a multiple of 2 */
#define CPU_US_TUNING_SUB  2
#define CPU_US_TUNING_FOVR 1

/* CPU init function */
int cpuspec_init(struct macops* themacops);
void IWDG_Configuration(void);
unsigned int cpu_diff_ms_once(unsigned int lltimer_stamp);
extern uint8_t dwtFlagvh;
extern uint8_t dwtZeroCrossing;
extern uint32_t system_clk;
int cpu_delay_ms(unsigned int ms);
#endif
