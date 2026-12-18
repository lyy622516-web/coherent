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
#ifndef __CSM_H__
#define __CSM_H__

#include <mac.h>

/* core state machine operations struct
   contains function pointers for CSM functionality
   available to other firmware modules while they are operating*/
struct csm_ops
{
    /* current outer most state of the MAC state machine */
    unsigned int state;
    void (*entry)(unsigned int entryflags);
    void (*waitstate_clrsavreg)(unsigned short regaddr);
    /* mode is one of the HST_PWRMGMT_MODE_xxx values in macregs.h */
    int  (*setPwrMgmtMode)(unsigned int mode);
    int  (*SetMacErrorDiags)(unsigned int code0, unsigned int code1, unsigned int code2);
    unsigned int auto_low_power_config;
    unsigned int auto_low_power_cmd_0;
    unsigned int auto_low_power_cmd_1;
    unsigned int auto_low_power_cmd_2;
};
/* values return by csm_ops.csm_yield() function */
#define CSM_YIELD_CONTINUE 0x00000000
#define CSM_YIELD_CANCEL   0x00000001
#define CSM_YIELD_FREQ_HOP 0x00000002
#define CSM_YIELD_ANT_HOP  0x00000004
#define CSM_YIELD_PWRDWN   0x00000008

/* ****************************************************************************
   Core state machine state values / info:

   On Entry -> [WAIT]
   [WAIT]   -> [EXEC]    on HST_CTL.HSTCTL_EXEC =1
   [WAIT]   -> [FAIL]    on critical failure
   [EXEC]   -> [WAIT]    on exec complete
   [EXEC]   -> [FAIL]    on critical failure

   See macmain.c, main() for the state machine loop
   See macwait.c, state_wait() for WAIT state.
   See macexec.c, state_exec() for EXEC state.
   see macfail.c, state_fail() for FAIL state.
*/
#define MACSTATE_NONE    0
#define MACSTATE_WAIT    1
#define MACSTATE_EXEC    2
#define MACSTATE_FAIL    3

/* state_trans_ent struct
   A container that holds address, previos register data and next state
   values that state machine handler functions use to determine
   if a state transition is needed, based on register data, and which
   state to transition to */
struct state_trans_ent
{
    unsigned short regaddr;
    unsigned int   regprevval;
    unsigned int   nextstate; /* see MACSTATE_xxxx values */
};

/* CSMENTRYFLG_xxx - bit values OR'd and passed to csm_statemachine() */
#define CSMENTRYFLG_NONE        0x00000000
#define CSMENTRYFLG_PREBIST     0x00000001
#define CSMENTRYFLG_BIST        0x00000002
#define CSMENTRYFLG_POSTBIST    0x00000004
#define CSMENTRYFLG_OEMFAIL     0x00000008

/* exec_sched_ent
   Container that holds command highlevel CSM scheduling functions
   This allows us to create a fast access table with real-time
   scheduling that is custom to various classes of commands */
struct exec_sched_ent
{
    unsigned int command;
    int (*scheduler)(struct macops* themacops, int init_flag);
};

/* Protocol Scheduler - State Machine States */
enum PROTSCHED_STATE_VALS
{
    PROTSCHED_STATE_IDLE = 0,
    PROTSCHED_STATE_CFGFREQ,
    PROTSCHED_STATE_CFGANT,
    PROTSCHED_STATE_CMD,
    PROTSCHED_STATE_LBT,
    PROTSCHED_STATE_EXIT,
};

/* protocol scheduelr events - sent to other modules
   PROTSCHED_EVT_ANT - sent prior to an antenna config
   PROTSCHED_EVT_FREQ - sent priot to a frequency config */
#define PROTSCHED_EVT_ANTCFG     0x00000001
#define PROTSCHED_EVT_FREQCFG    0x00000002

/* protocol scheduler CW flags */
#define PROTSCHED_CWFLAG_NONE    0
#define PROTSCHED_CWFLAG_CWON    1

/* protocol scheduler ANT flags */
#define PROTSCHED_ANTFLAG_NONE   0
#define PROTSCHED_ANTFLAG_START  1

/* protocol scheduler FREQ flags */
#define PROTSCHED_FREQFLAG_NONE           0x00000000
#define PROTSCHED_FREQFLAG_START          0x00000001
#define PROTSCHED_FREQFLAG_UPDTIMER       0x00000002
#define PROTSCHED_FREQFLAG_CONTINUOUSTX   0x00000004
#define PROTSCHED_FREQFLAG_AUTO_INVENTORY 0x00000008  /* Scoped to this inventory command. */

/* Bound a stalled transport without requiring PC-side heartbeat frames. */
#define INVENTORY_TX_WAIT_MS 250U

/* 盘点停止后仍可读取最近一次普通盘点的判定及开场结果。 */
#define INV_STATUS_INFINITE    0x01U
#define INV_STATUS_FIXED       0x02U
#define INV_STATUS_SINGLE_ANT  0x04U
#define INV_STATUS_FIELD_ON    0x08U
#define INV_STATUS_FAULT       0x10U
#define INV_STATUS_NORMAL      0x20U
#define INV_STATUS_REQUIRED    (INV_STATUS_INFINITE | INV_STATUS_FIXED | INV_STATUS_SINGLE_ANT)

/* misc protocol scheduler mode flags */
#define PROTSCHED_MODEFLAG_NONE         0x00000000
#define PROTSCHED_MODEFLAG_SCAN         0x00000001
#define PROTSCHED_MODEFLAG_LBT          0x00000002
#define PROTSCHED_MODEFLAG_LBT_HIGHGAIN 0x00000010

/* generic event flags */
#define PROTSCHED_EVTFLAG_NONE        0
#define PROTSCHED_EVTFLAG_PROTALGRST  1

/* protocol scheduler host interface link manager
   schedule interval (ms) */
#define PROTSCHED_HOST_LNK_MS 2000

/* instrumentation indexes */
enum PSINST
{
   PSINST_CWON = 0,
   PSINST_INTF_NEG,
   PSINST_NUM
};
/* extern for common instrumentation data */
extern unsigned int* protsched_inst;


/* protsched_sm_ops
 * Protocol scheduler state machine ops definition.
 * Container for state machine functions.
 */
struct protsched_state_data;
struct protsched_sm_ops;
struct protsched_sm_ops
{
    int (*proc_state)(int init_flag);
    int (*svc_host)(void);
    int (*ant_begin)(unsigned int antidx,unsigned char* pktbuff);
    int (*ant_end)(unsigned int antidx,unsigned char* pktbuff);
    int (*cyc_begin)(unsigned char* pktbuff);
    int (*cyc_end)(unsigned char* pktbuff);
    int (*is_ant_switch)(void);
    int (*is_freq_cfg)(void);
    int (*is_svc_host)(void);
    int (*find_en_freq)(unsigned int listzero,
                        unsigned int listlast,
                        unsigned int findstart,
                        unsigned int *foundidx);
    int (*cfg_ant)(struct protsched_sm_ops* smops,
                   unsigned int trans_norm,
                   unsigned int trans_exit);
    int (*carrier_info)(unsigned char* pktbuff, unsigned short cw_flags,
                        unsigned int chanidx);
    int (*pre_prot_cfg)(void);
    int (*post_prot_cfg)(void);
    int (*idle_state)(void);
    int (*adjcw)(void);
    int (*calc_prot_time)(unsigned int* prot_time_ms);
    int (*wait_freqoff_exp)(void);
};

/* protsched_state_data
   container for various protocol scheduler state
   including timers and tx buffers */
struct protsched_state_data
{
    /* protocol scheduler's current state value
       Note that PROTSCHED_STATE_IDLE is the only *required* state
       that all state machines must implement*/
    unsigned int state;

    /* protocol state machine related members
     * - state machine specific operations
     */
    struct protsched_sm_ops smops;

    /* current command being executed by the protocol scheduler */
    unsigned int curr_cmd;

    /* max number of antenna cycles
       used by antenna switching logic
       see is_ant_switch() ops functions*/
    unsigned int max_antcycs;

    /* counter indicating the current antenna cycle
       - used by protsched_cmd_state()*/
    unsigned int curr_antcycs;

    /* flags that control turning on / off Carrier
       see - PROTSCHED_CWFLAG_xxx defines*/
    unsigned int cw_flag;

    /* flags that control antenna switching behaviour
       - see is_ant_switch() ops function
       - see PROTSCHED_ANTFLAG_xxx defines*/
    unsigned int ant_flag;

    /* Host link timer
       - the host interface link manager will be run when the current
         time passes this value.
       - this allows protocol scheduler to handle control commands and exit early
         if the link dies
       see: is_svc_host() ops function too*/
    unsigned int host_lnk_timer;

    /* flags that impact freq configuration and control
       see - PROTSCHED_FREQFLAG_xxx defines*/
    unsigned int freq_flag;
    unsigned int inventory_fault;  /* Latched until the held inventory finishes. */
    unsigned int inventory_status; /* INV_STATUS_* */

    /* frequency configuration values
       - a frequency configuration will occur when current
         time is >= to this value
       Note that each protocol scheduler state machine may use this differently
       for example - the FCC state mahine uses this to detemine when frequency
       hopping should be done while the ETSI uses this to determine when the
       LBT logic should kick in.*/
    unsigned int freq_timer;
    /* time when freq was turned off - used
       by state machines that have a min off time requirement*/
    unsigned int freq_off_timer;
    /* remaining time before config. */
    unsigned int freq_rem;
    /* max freq on time */
    unsigned int freq_on_time;
    /* min freq off time */
    unsigned int freq_off_time;
    /* current freq descriptor idx - see MAC EDS for details about what
       is included in a "frequency configuratio descriptor"*/
    unsigned int curr_freq_idx;
    /* last freq descriptor idx - of the last enabled descriptor*/
    unsigned int last_freq_idx;

    /* current ftime register index */
    unsigned int curr_ftime_idx;

    /* Carrier adjust time and timer
       This is the max number of ms that can elapse
       before the RFTC carrier adjust logic is run */
    unsigned int adjcw_time;
    unsigned int adjcw_timer;
    unsigned int adjcw_rem;

    /* some misc mode flags that control behaviour of the protocol scheduler
       see - PROTSCHED_MODEFLAG_xxx */
    unsigned int modeflags;

    /* ANTENNA CONFIGURATION CONTROL - value control how and when and antenna
       switch should occur
       see is_ant_switch() ops fucntions*/
    /* an antenna switch will occur when the current time is >= this timer value*/
    unsigned int ant_dwell_timer;
    /* remaining ant_dwell time */
    unsigned int ant_dwell_rem;
    /* antenna dwell value - used in conjunction with ant_dwell_timer */
    unsigned int ant_dwell;
    /* current antennda descriptor idx */
    unsigned int curr_ant_idx;
    /* last antennda descriptor idx - of the last enabled descriptor*/
    unsigned int last_ant_idx;

    /* inventory counter related values */
    /* maximum number of inventory runs to be made before switching antennas
       - see protsched_is_ant_switch() */
    unsigned int max_inv_cnt;
    /* used in conjunction with max_inv_cnt
       see - individual state machine logic for processing commands and switching
       antennas.*/
    unsigned int curr_inv_cnt;

    /* generic event flags - one time events cleared
       after they are detected */
    unsigned int eventflags;

    /* threshold value use during LBT (currently only for ETSI)*/
    unsigned int lbt_threash;

    /* LBT listen channels */
    unsigned int lbt_chans;

    /* last protocol status */
    unsigned int last_prot_stat;

    /* protocol module flags */
    unsigned int protflags;

    unsigned int prot_inv_cfg;
    unsigned int prot_query_cfg;
    unsigned int prot_parm2;

    /* pointer to the protocol scheduler's common packet buffer
       use for the various diagnostic packets that the protocol scheduler
       sends */
    unsigned char* ppktbuff;
};
extern struct protsched_state_data protsched_state;
int csm_init(struct macops* themacops);

#endif

