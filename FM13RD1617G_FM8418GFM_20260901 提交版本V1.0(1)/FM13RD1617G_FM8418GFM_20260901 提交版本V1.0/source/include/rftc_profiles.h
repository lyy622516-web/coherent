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
#ifndef __RFTC_PROFILES_H__
#define __RFTC_PROFILES_H__
#include "macfeat.h"

/* The following defines the maximum count of registers for the FM13RD Devices.
 * This define is used to size the Xcvr RAM tables.
 */
#define XCVR_REG_MAX_COUNT 327

#define RFTC_NUM_DEFAULT_PROFILES  20

#define RFTC_NUM_CUSTOM_PROFILES   0
#define RFTC_NUM_PROFILES          (RFTC_NUM_DEFAULT_PROFILES + RFTC_NUM_CUSTOM_PROFILES)

/* Profile Selector/Index Macros 
 *  - Indices are zero based
 *  - Arrangement is:
 *    [0 .. (RFTC_NUM_DEFAULT_PROFILES-1),  RFTC_NUM_DEFAULT_PROFILES .. (RFTC_NUM_PROFILES-1)]
 *         Default Profile Range                             Custom Profile Range
 */
#define RFTC_CUSTOM_LPROF_START_INDEX  RFTC_NUM_DEFAULT_PROFILES
#define RFTC_CUSTOM_LPROF_END_INDEX    (RFTC_CUSTOM_LPROF_START_INDEX - 1)

#define RFTC_DEFAULT_PROFILE_INDEX_CHECK(__i) (((signed)__i >= 0) && (__i < RFTC_CUSTOM_LPROF_START_INDEX))
#define RFTC_CUSTOM_PROFILE_INDEX_CHECK(__i) ((__i >= RFTC_CUSTOM_LPROF_START_INDEX) && (__i <= RFTC_CUSTOM_LPROF_END_INDEX))

/* Default Link Profile (if OEM config default is disabled or invalid) */
#define RFTC_DEFAULT_LINK_PROFILE   2 //23

/* Given a selector index [0..RFTC_NUM_PROFILES-1], the following macro returns the 
 * index offset from the start of the CUSTOM range
 */
#define RFTC_GET_CUSTOM_PROFILE_INDEX_OFFSET(__i) (__i - RFTC_CUSTOM_LPROF_START_INDEX)

#define PROFILE_MAC_REG_MAX_COUNT      19

#define RFTC_LINKPROF_PROT_18K6C 0

#define RFTC_LINKPROF_18K6C_R2TMODTYPE_DSBASK   0
#define RFTC_LINKPROF_18K6C_R2TMODTYPE_SSBASK   1
#define RFTC_LINKPROF_18K6C_R2TMODTYPE_PRASK    2

#define RFTC_LINKPROF_18K6C_X_0_5   0
#define RFTC_LINKPROF_18K6C_X_1_0   1

#define RFTC_LINKPROF_18K6C_DR_8    0
#define RFTC_LINKPROF_18K6C_DR_64_3 1

#define RFTC_LINKPROF_18K6C_FM0     0
#define RFTC_LINKPROF_18K6C_M2      1
#define RFTC_LINKPROF_18K6C_M4      2
#define RFTC_LINKPROF_18K6C_M8      3

#define RFTC_LINKPROF_CFG_FLAG_ACTIVE   0x00000001
//#define RFTC_LINKPROF_CFG_FLAG_DRM      0x00000002
#define RFTC_LINKPROF_CFG_FLAG_HOSTMOD  0x00000004
#define RFTC_LINKPROF_CFG_FLAG_ALL      0x00000007

typedef struct rftc_xcvrregs_s {
    unsigned short address;
    unsigned short data;
} rftc_xcvrregs_t;

typedef struct rftc_macregs_s {
    unsigned short address;
    unsigned int   data;
} rftc_macregs_t;

typedef struct rftc_link_profile_hdr_s {
    unsigned int ID_high;       /* Upper 32 bits of the 64-bit Link-profile ID */
    unsigned int ID_low;        /* Lower 32 bits of the 64-bit Link-profile ID */
    unsigned int Cfg;
    unsigned int protocol;      /* 0=iso_18k6c, 1=gb29768, 2=gjb7377.1 */
    union {
        struct {
            unsigned int R2T_mod_type;  /* 0=DSB-ASK, 1=SSB-ASK, 2=PR-ASK */
            unsigned int Tari_nsecs;    /* Tari that gets implemented by the link profile, in nsecs */
            unsigned int X;             /* X that gets implemented by the link profile. 0 means 0.5, 1 means 1 */
            unsigned int PW_nsecs;      /* Pulse-width that gets implemented by the link profile, in nsecs */
            unsigned int RTCal_nsecs;   /* RTCal that gets implemented by the link profile, in nsecs */
            unsigned int TRCal_nsecs;   /* TRCal that gets implemented by the link profile, in nsecs */
            unsigned int divide_ratio;  /* 0 means 8, while 1 means 64/3 */
            unsigned int miller_num;    /* 0=FM0, 1=M2, 2=M4, 3=M8 */
            unsigned int T2R_link_freq; /* specified in Hz. This is the frequency  */
            unsigned int var_T2_delay_usecs;  /* specifies the amount of additional delay needed for T2 */
            unsigned int RX_delay;      /* Specifies the value that will be used in the EOT.rx_delay field */
            unsigned int tx_prop_latency_usecs; /* Specifies the number of usecs needed to propagate TX signals */
        } iso_18k6c;
    } prot;
} rftc_link_profile_hdr_t;

typedef struct rftc_link_profile_xcvr_regs_s {
    unsigned int number_valid_entries; /* Number of valid entries in the RAM table */
    rftc_xcvrregs_t *reglist;
} rftc_link_profile_xcvr_regs_t;

typedef struct FM13RD_ADDR_RANGE_s {
    unsigned short addrRangeStart;
    unsigned short addrRangeEnd;
} FM13RD_ADDR_RANGE_t;

int rftc_updatelinkprofile(struct macops* themacops);
int rftc_getlinkprofile(struct macops* themacops,
                        unsigned int nSelector,
                        rftc_link_profile_hdr_t *pLinkProfileHdr,
                        rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs);

int rftc_profile_init(struct macops* themacops);

int rftc_profile_readxcvrreg(struct macops* themacops);
int rftc_profile_writexcvrreg(struct macops* themacops);

#endif
