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

#ifndef __MACFEAT_H__
#define __MACFEAT_H__

#ifndef __inline
#define __inline inline
#endif //ifndef __inline

/******************************************************************************
                        MAC FIRMWARE DEBUG MODULE SECTION
 ****************************************************************************/
//#define FAST_WRITE_MODE 0     //0：只有普通模式操作    1：先普通模式，再快写模式

//#define WATCH_DOG_EN 1

/* EN_MACDBGSER - enable MACDBGSER serial port output */
#define EN_MACDBGSER 1

/* EN_MACDBGLED - enable MACDBGLED LED toggling */
#define EN_MACDBGLED 1

/* INCLUDE_TRACE_MECHANISM - enabled Trace mechanism */
#define INCLUDE_TRACE_MECHANISM 1

/* RFTC_DBGPLLLOCK - outputs information related to locking the PLL */
#define RFTC_DBGPLLLOCK 0

/* RFTC_DBGCWON - outputs information related to the steps involved in turning on carrier wave */
#define RFTC_DBGCWON 0

/*  RFTC_USE_MAX_TX_GAIN - use the maximum possible gain setting for TX mixer and PA power.
 *  comment this line out if you are using spectrum analyzers that require attenuated signal.
 */
#define RFTC_USE_MAX_TX_GAIN 1

/* RFTC_PER_TAG_RSSI - when this is defined, RSSI is computed and reported on a
 * per-tag basis. Having it in there will expand the code size, and will add a
 * little bit of overhead for the protocol code to package up and send the data.
 */
#define RFTC_PER_TAG_RSSI 1

/* RFTC_SENS_USELUT_FWDPWRDETCALC
 * Allocates a 1024-entry lookup table for the converting the forward-power
 * detector ADC value into a dBm value. Saves about 20usec per iteration of the
 * closed-loop power control, at the expense of code size.
 */
//#define RFTC_SENS_USELUT_FWDPWRDETCALC 0


/*PROTSCHED_SMCHANGE - output a message when the state machine selection is changed */
//#define PROTSCHED_SMCHANGE 1

/*PROTSCHED_HOSTSVC - output a message every time the host interface is serviced */
//#define PROTSCHED_HOSTSVC 1

/*PROTSCHED_ANTDWELL - output a message every time the antenna dwell time expires */
#define PROTSCHED_ANTDWELL 1

/*PROTSCHED_ADJCW - output messages every time the carrier adjust time expires */
//#define PROTSCHED_ADJCW 1

/* PROTSCHED_FREQTIME - output a message when frequency timer expires */
#define PROTSCHED_FREQTIME 1

/*PROTSCHED_INVCNT - output a message every time the inventory counter is reached */
#define PROTSCHED_INVCNT 1

/*PROTSCHED_ANTDESC - output a message indicating which antenna descriptor is in use */
#define PROTSCHED_ANTDESC 1

/*PROTSCHED_ANTMUX - output a message indicating the Antenna mux settings */
//#define PROTSCHED_ANTMUX 1

/*PROTSCHED_PORTDEF - output a message indicating port def problems */
//#define PROTSCHED_PORTDEF 1

/*PROTSCHED_KEEPCW - output a message when we keep CW on due to new channel having
  the same freq as the prior*/
//#define PROTSCHED_SAMEFREQ 1

/*PROTSCHED_FRQCHAN - output a message when we switch to another enabled freq channel*/
//#define PROTSCHED_FRQCHAN 1

/*PROTSCHED_PMS_INV - output protocol run ms for inventory */
//#define PROTSCHED_PMS_INV 1

/* PROTSCHED_STATETRANS - enable protocol scheduler state transition messages */
//#define PROTSCHED_STATETRANS 1

/* PROTSCHED_EXIT_COND - output protocol scheduler exit condition messages*/
//#define PROTSCHED_EXIT_COND 1

/* RFTC_ENABLE_PREDISTORTION_FOR_RIPPLE_REDUCTION
 * Works around an issue wherein the symbol-to-symbol peak output power
 * ripples by up to 0.5dB. The workaround involves calibrating and enabling
 * predistortion coefficient 0 on the Q channel.
 */
#define RFTC_ENABLE_PREDISTORTION_FOR_RIPPLE_REDUCTION 1

#define SECONDARY_PROTOCOL_SUPPORT  1
 
#include <board.h>

#define EN_FM15F366 1

#ifdef EN_FM15F366
/* EN_FM15F366 - enable fmsh Debug Uart support */
#define EN_FM15F366_DBGU 	1
#endif

/* Enable Debug shells*/
#define MAC_DEBUGSHELL 0
#define CSM_DEBUGSHELL 0
#define RFTC_DEBUGSHELL 0

/* HOSTIF_DBG_INIT - output initialization debug messages */
//#define HOSTIF_DBG_INIT 1

/* DBGDBG_INIT - MAC Debug Initialization debug output */
#define DBGDBG_INIT  1

/* CSMDBG_EXTRACANCEL - messages indicating when extraneous CANCELs
   are recieved */
//#define CSMDBG_EXTRACANCEL 1

/* CSMDBG_EXTRAABORT - messages indicating when extraneous ABORTs
   are recieved */
//#define CSMDBG_EXTRAABORT 1

/* CSMDBG_FUNCS - entry/exit debug msgs for CSM fuctions */
//#define CSMDBG_FUNCS 1

/* CSMDBG_STATETRANS - output CSM state transition messages */
//#define CSMDBG_STATETRANS 1

/* CSMDBG_WAITSTATE - WAIT State related debug messages */
//#define CSMDBG_WAITSTATE  1

/* CSMDBG_EXECSTATE - EXEC State related debug messages */
//#define CSMDBG_EXECSTATE  1

/* CSMDBG_PWRMGMT_DBG - output power management messages */
#define CSMDBG_PWRMGMT_DBG 1

//#define MACDBG_VCP		1

/* CSMDBG_WAITSTATE - WAIT State related debug messages */
//#define CSMDBG_WAITSTATE  1

/* CSMDBG_EXECSTATE - EXEC State related debug messages */
//#define CSMDBG_EXECSTATE  1


/*PROTSCHED_FUNCS - output function entry/exit messages for protocol scheduler */
//#define PROTSCHED_FUNCS 1


/* OEMCFG_FUNCS - enable function entry/exit messages */
//#define OEMCFG_FUNCS 1

/* OEMCFG_READS - enable RDOEM command messages */
//#define OEMCFG_READS 1

/* OEMCFG_WRITES - enable WROEM command messages */
//#define OEMCFG_WRITES 1

/* OEMCFG_FLUSHES - enable write flush messages*/
//#define OEMCFG_FLUSHES 1

/* OEMCFG_ADDRS - causes the init routine to dump the OEM config area addres range*/
#define OEMCFG_ADDRS 1

/* OEMCFG_HDRSANITY - outputs a serial port message when page header sanity checks fail*/
#define OEMCFG_HDRSANITY 1


#ifdef SUPPORT_29K
#define GB_SECCOMM     	1   // GB安全通信功能
#endif

#define TX_POW_DYNAMIC_TUNE	1   // 动态调整TX开关场时间

#define FM8418_BOARD  0 //Demo Board = 0, CH Board = 1;
#endif
