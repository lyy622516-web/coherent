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
 
#ifndef H_RFLBT_H
#define H_RFLBT_H

#include "macfeat.h"

/* access macros for LBT config data
   - note that these look similar to the OEMCFG_LBT_REGCFG_xxx values
     but either data struct could change so don't mix and match the
     access macros*/
#define LBT_REG_ENT_GET_EN(cfg)      ((cfg & 0x80000000) >> 31)
#define LBT_REG_ENT_GET_RESTFLG(cfg) ((cfg & 0x30000000) >> 28)
#define LBT_REG_ENT_GET_ADDR(cfg)    ((cfg & 0x0FFF0000) >> 16)
#define LBT_REG_ENT_GET_DATA(cfg)    (cfg & 0x0000FFFF)

#define LBT_REG_ENT_SET_EN(cfg,val)      (cfg = (cfg & ~0x80000000) | ((val & 0x00000001) << 31))
#define LBT_REG_ENT_SET_RESTFLG(cfg,val) (cfg = (cfg & ~0x30000000) | ((val & 0x00000003) << 28))
#define LBT_REG_ENT_SET_ADDR(cfg,val)    (cfg = (cfg & ~0x0FFF0000) | ((val & 0x00000FFF) << 16))
#define LBT_REG_ENT_SET_DATA(cfg,val)    (cfg = (cfg & ~0x0000FFFF) | (val & 0x0000FFFF))

#define LBT_CORDIC_GET_H(cfg) ((cfg & 0xFFFF0000) >>16)
#define LBT_CORDIC_GET_L(cfg) (cfg & 0x0000FFFF)

/* these "RESTORE_FLAGS" values control how the tilden configuration is restored
   after LBT operations are complete
   NOTE: if you change the restore flag values then you also need
   to update all the tools that generate the oem configuration entries
   so - it is recommended these values not change */
enum RESTORE_FLAGS
{
  RESTFLAG_RFTC = 0,
  RESTFLAG_TIL,
};

/* LBT configuration settling delay (ms) */
#define RFSENSE_LBT_CFG_SETTLE_TIME 10

/* LBT CORDIC / LO settle time (us) */
#define RFSENSE_LBT_CORDIC_SETTLE_TIME 750

/* for listen time logic in is_intf_present() */
#define RFSENSE_LBT_FTIME_MAX 0x0B

/* CORDIC Defines for shifting LO during LBT
   for +10Khz, +75KHz, -75KHz input signals required
   for ETSI cert testing */
#define CORDIC_P_10KHZ_H 0x0600
#define CORDIC_P_10KHZ_L 0x0000
#define CORDIC_P_85KHZ_H 0x3600
#define CORDIC_P_85KHZ_L 0x0000
#define CORDIC_M_85KHZ_H 0xC940
#define CORDIC_M_85KHZ_L 0x0000

  /* DRM Profile 1 values */
  #define RFTC_LBT_TUNE_R_RXFILTER   15
  #define RFTC_LBT_TUNE_R_TXFILTER   1


typedef struct lbt_reg_ent
{
  unsigned int reg_cfg;
  unsigned short rest_val;
} lbt_reg_ent_t;

typedef struct lbt_cordic_ent
{
  unsigned int cordic_cfg;
} lbt_cordic_ent_t;

typedef struct lbt_params_s
{
    unsigned int lbt_enabled    : 1;
    unsigned int scan_enabled   : 1;
    unsigned int lbt_chans      : 2;
    unsigned int lbt_gain       : 1;
    unsigned int rssi_threshold : 8;
    int          n_mult_offset  : 8;
    unsigned int rfu            : 11;

} lbt_params_t;

typedef union lbt_gains_s
{
    unsigned short raw;
    struct
    {

    unsigned short ifagc_gain      : 3,
                   iflna_gain      : 3,
                   rflna_gain      : 2,
                   rflna_high_comp : 1,
                   rfu             : 7;
    } fld;
} lbt_gains_t;

typedef struct lbt_result_s
{
    unsigned char    intf_present;
    unsigned char    rssi;
    unsigned char    lbt_chans_offset;
    lbt_gains_t      lbt_gains;

} lbt_result_t;

typedef struct lbt_formatoemdata_s 
{
    unsigned int address;
    unsigned int data;
} lbt_formatoemdata_t;

/* OEM Config LBT Entries */

extern const lbt_formatoemdata_t     rftc_lbt_profile_FM13RD[];

int rftc_lbt_is_intf_present(struct macops* themacops, lbt_result_t* lbt_result_p);

int rftc_lbt_listen_on_channel(struct macops* themacops,
                               unsigned int *intfPresent,
                               unsigned int *rssi,
                               unsigned int listenTimeMs,
                               unsigned int cordicOverride,
                               unsigned int cordicOverrideValue);

int rftc_lbt_pre_listen_on_channel(struct macops* themacops);

int rftc_lbt_post_listen_on_channel(struct macops* themacops);

int rftc_lbt_init_params(struct macops* themacops);

#endif /* ifndef H_RFLBT_H */

