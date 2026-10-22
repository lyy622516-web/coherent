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

struct macops;

#include <macfeat.h>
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



#define MACERRDIAG_SIZE 3

#define printf SEGGER_RTT_printf0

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


extern uint32_t  ack_check_count;
extern uint32_t  expand_write_cflag;
extern uint32_t macerrno;
extern uint32_t macerrdiag[];
extern uint32_t led_beep_flag;
extern uint32_t hw_ver_flag;
extern uint32_t watch_dog_flag;
extern uint32_t run_mode_cfg;
extern int fast_write_status;
extern uint32_t psam_online_flag;
extern uint32_t rip_cfg;

extern uint32_t host_interface_type;

#define ENABLECMD_ENGTEST
extern uint8_t led_on_flag;
extern uint8_t led_flash_flag;
extern uint16_t led_ctrl_handle;
extern unsigned char smode;
#endif
