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
#ifndef __MAC_H__
#define __MAC_H__

/* global mac error value - can be set by almost any module
   values and ranges MUST be as defined in this file (macerror.h)*/
#define MACERRDIAG_SIZE 3
extern unsigned int macerrno;
extern unsigned int macerrdiag[];
extern unsigned int led_beep_flag;
extern unsigned int hw_ver_flag;
extern unsigned int watch_dog_flag;
extern int fast_write_status;
extern unsigned int psam_online_flag;


extern unsigned int host_interface_type;
struct macops;

#include <macfeat.h>  /* always include macfeat.h first!*/
#include <trace.h>
#include <debug.h>
#include <debugshell.h>
#include <engtest.h>
#include <macerror.h>
#include <macregs.h>
#include <csm.h>
#include <maccmds.h>
//#include <hostuart.h>
#include <host_cmd.h>
#include <host_uart.h>
#include <host_usb.h>
#include <host_antparm.h>

#include <hostif.h>
#include <hostpkts.h>
#include <nvmemupd.h>
#include <nvmemupdmac.h>
#include <macdebug.h>
#include <cpuspec.h>
#include <macbist.h>
#include <macversion.h>
#include <prot18k6c.h>
#ifdef SUPPORT_29K					
        #include <prot29k.h>
				#include <seccom29k.h>
#endif
#ifdef SUPPORT_6B				
        #include <prot6b.h>
#endif
#include <gpio.h>
#include <oemcfg.h>
#include <oemcfgmac.h>
#include <oemcfgregs.h>
#include <rftc_init.h>
#include <oemhwopts.h>
#include <hostifregs_init.h>
#include <hostregion.h>
#include <hostplatform.h>
#include <handshakeif.h>
#include <rftc_types.h>


#include <crc.h>
#include <util.h>
#include <flash.h>
#include "uart.h"
#include "fm15f3xx.h"
#include "fm15f3xx_conf.h"
#include "fm13rd.h"
#include "timer_task_queue.h"

/***************hw****************/
#include "host_hw.h"
#include "s2lp_config.h"
#include "s2lp_spi.h"
/*********************************/

#define MACERRDIAG_SIZE 3

struct macops
{
    /* cpu related hardware access functions */
    struct cpu_ops cpu;

    /* CSM functions / state data */
    struct csm_ops csm;
    
    /* host interface access fucntions / state data */
    struct hostif_ops hostif;
    
    /* FM13RD interface ops struct */
    struct FM13RDif_ops FM13RDif;
    
    /* RF tranceiver control ops struct*/
    rftc_ops_t rftc;
    
    /* bist access functions */
    struct bist_ops bist;

    /* protocol functions */
    struct prot18k6c_ops proto;
	
#ifdef SUPPORT_29K					
        struct prot29k_ops proto29k;
#endif

#ifdef SUPPORT_6B			
        struct prot6b_ops proto6b;
#endif


	/* gpio ops struct - for high level GPIO commands*/
	struct gpioops gpio;

    /* debug output access functions */
    struct dbg_ops dbg;
    /* gpio ops struct - for high level GPIO commands*/
    //struct gpioops gpio;
		
    /* oemcfg ops struct for both host and local oem configuratoin access*/
    struct oemcfgops oemcfg;   

    /* NV mem update ops */
    struct nvmemupdops nvmemupd;

    /* boot options (read in from oemcfg)*/
    unsigned int bootopts;

    /* Diagnostics Flags */
    unsigned int hst_cmndiags;
    unsigned int hst_dbg1;
		
		/* Trace Flags */
		struct trace_ops trace;
		
    /* Mac Command Start Time */
    unsigned int macCommandStartTimeMs;

		/* Debug Data Buffers*/
		struct debugdata_ops debugdata[DEBUG_ID_SIZE];

    /* Init time determined RO data */
    unsigned short lastBypassAddress;   /* determined from MAC_RFTRANSINFO register */

    /* Xcvr Health Check */
    //xcvrHealthCheckConfig_t xcvrHealthCheckConfiguration;

    /* RSSI Filtering */
    rssiFilterConfig_t rssiFilterConfig;
    rssiFilterThreshold_t rssiFilterThreshold;

    unsigned int rssiFilterCount;
		
		/* Handshake Interface access */
    struct handshakeif_ops handshakeif;
		
    unsigned int criticalInitError;
		
		
};

#define ENABLECMD_ENGTEST
extern uint8_t led_on_flag;
extern uint8_t led_flash_flag;
extern uint16_t led_ctrl_handle;
extern unsigned char smode;
#endif
