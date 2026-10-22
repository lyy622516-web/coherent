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
#ifndef __HOSTREGION_H__
#define __HOSTREGION_H__

/* Enumeration of available regions.
 * The values must match how the regions are enumerated in the following registers:
 *     - MAC Register HST_REGULATORY_REGION
 *     - OEM Register OEMCFGADDR_REGULATORY_REGION
 */
enum
{
    REGION_FCC = (0),
    REGION_ETSI,
    REGION_CHINA_840,
    REGION_CHINA_920,
	  REGION_JAPAN,
    REGION_FCC_EXPAND0,    
    NUM_REGIONS,
    REGION_UNDEFINED = (0x7FFFFFFF)
};

#define NUM_VALID_REGIONS (NUM_REGIONS)

typedef struct hostregion_formatoemdata_s
{
    unsigned int address;
    unsigned int data;
} hostregion_formatoemdata_t;

/* Frequency Config Table Defines */
#define MAX_AVAILABLE_CHANNELS     (50)
#define NUM_FCC_CHANNELS           (50)
#define NUM_ETSI_CHANNELS          (4)
#define NUM_CHINA_CHANNELS_840     (20)
#define NUM_CHINA_CHANNELS_920     (20)
#define NUM_JAPAN_CHANNELS         (9)
#define NUM_FCCEXPAND0_CHANNELS    (50)
/*****************************************************************************/
/* Defines for HST_RFTC_FRQCH_CFG                                            */
/*****************************************************************************/
#define CHANNEL_ENABLED    1
#define CHANNEL_DISABLED   0

/*****************************************************************************/
/* Defines for HST_RFTC_FRQCH_DESC_PLLDIVMULT                                */
/*****************************************************************************/

#define DIVIDE_RATIO_FCC          (48)
#define BASE_MULTIPLY_RATIO_FCC   (3611) /* (902.75 * DIVIDE_RATIO_FCC / 12) */
#define MULTIPLIER_SPACING_FCC    (2)

#define PLLDIVMULT_FCC_CHANNEL(__ch) (HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_FCC + MULTIPLIER_SPACING_FCC * __ch) | \
                                      HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_FCC) | \
                                      HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0))

#define DIVIDE_RATIO_FCC_EXPAND0          (48)
#define BASE_MULTIPLY_RATIO_FCC_EXPAND0   (3203) /* (800.75 * DIVIDE_RATIO_FCC_EXPAND / 12) */
#define MULTIPLIER_SPACING_FCC_EXPAND0    (8)

#define PLLDIVMULT_FCC_CHANNEL_EXPAND0(__ch) (HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_FCC_EXPAND0 + MULTIPLIER_SPACING_FCC_EXPAND0 * __ch) | \
                                      HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_FCC_EXPAND0) | \
                                      HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0))

#define DIVIDE_RATIO_ETSI         (120)
#define BASE_MULTIPLY_RATIO_ETSI  (8651) /* (865.1 * DIVIDE_RATIO_ETSI / 12) */
#define MULTIPLIER_SPACING_ETSI   (2)

#define PLLDIVMULT_ETSI_CHANNEL(__ch) (HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_ETSI + MULTIPLIER_SPACING_ETSI * __ch) | \
                                       HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_ETSI) | \
                                       HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0))

#define DIVIDE_RATIO_CHINA            (96)
#define BASE_MULTIPLY_RATIO_CHINA_840 (6721) /* (920.125 * DIVIDE_RATIO_FCC / 12) - 48M tcxo */
#define BASE_MULTIPLY_RATIO_CHINA_920 (7361) /* (840.125 * DIVIDE_RATIO_FCC / 12) - 48M tcxo */
#define MULTIPLIER_SPACING_CHINA      (2)

#define PLLDIVMULT_CHINA_CHANNEL_840(__ch) (HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_CHINA_840 + MULTIPLIER_SPACING_CHINA * __ch) | \
                                            HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_CHINA) | \
                                            HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0))

#define PLLDIVMULT_CHINA_CHANNEL_920(__ch) (HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_CHINA_920 + MULTIPLIER_SPACING_CHINA * __ch) | \
                                            HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_CHINA) | \
                                            HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0))

#define DIVIDE_RATIO_JAPAN        (1200)
#define BASE_MULTIPLY_RATIO_JAPAN (9522) /* (952.2 * DIVIDE_RATIO_JAPAN / 12) */
#define MULTIPLIER_SPACING_JAPAN  (2)

#define PLLDIVMULT_JAPAN_CHANNEL(__ch) (  HST_RFTC_FRQCH_DESC_PLLDIVMULT_MULTRAT(BASE_MULTIPLY_RATIO_JAPAN + MULTIPLIER_SPACING_JAPAN * __ch) \
                                        | HST_RFTC_FRQCH_DESC_PLLDIVMULT_DIVRAT(DIVIDE_RATIO_JAPAN) \
                                        | HST_RFTC_FRQCH_DESC_PLLDIVMULT_RFU1(0) )

#define PLLDIVMULT_NULL           (0)
#define PLLDIVMULT_INVALID        (0xFFFFFFFF)

/*****************************************************************************/
/* Defines for HST_RFTC_FRQCH_DESC_PLLDACCTL                                 */
/*****************************************************************************/
/* PLLDACCTL parameters for FCC
*  bits 31:24 - Guard band    = 20 MHz
*  bits 23:16 - Max CDAC band = 7
*  bits  15:8 - Affinity band = 1
*  bits   7:0 - Min CDAC band = 0
*/
#define PLLDACCTL_FCC  (HST_RFTC_FRQCH_DESC_PLLDACCTL_MINBAND(0)    | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_PREFERBAND(1) | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_MAXBAND(7)    | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_GUARDBAND(20))

/* PLLDACCTL parameters for ETSI
*  bits 31:24 - Guard band    = 20 MHz
*  bits 23:16 - Max CDAC band = 7
*  bits  15:8 - Affinity band = 2
*  bits   7:0 - Min CDAC band = 0
*/
#define PLLDACCTL_ETSI (HST_RFTC_FRQCH_DESC_PLLDACCTL_MINBAND(0)    | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_PREFERBAND(2) | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_MAXBAND(7)    | \
                        HST_RFTC_FRQCH_DESC_PLLDACCTL_GUARDBAND(20))

  /* PLLDACCTL parameters for JAPAN
   *  bits 31:24 - Guard band    = 20 MHz
   *  bits 23:16 - Max CDAC band = 7
   *  bits  15:8 - Affinity band = 0
   *  bits   7:0 - Min CDAC band = 0
   */
#define PLLDACCTL_JAPAN    (  HST_RFTC_FRQCH_DESC_PLLDACCTL_MINBAND(0) \
                            | HST_RFTC_FRQCH_DESC_PLLDACCTL_PREFERBAND(0) \
                            | HST_RFTC_FRQCH_DESC_PLLDACCTL_MAXBAND(7) \
                            | HST_RFTC_FRQCH_DESC_PLLDACCTL_GUARDBAND(20) )
/*****************************************************************************/
/* Defines for HST_PROTSCH_TXTIME_ON                                         */
/*****************************************************************************/
/* TX ON Times:
* - FCC:           400 ms
* - ETSI:          4000 ms
* - CHINA:         4000 ms
*/
#define TXTIME_ON_FCC        0x0000003D //200ms //3D 60ms
#define TXTIME_ON_ETSI       0x00000FA0  
#define TXTIME_ON_CHINA      0x000007D0  //0x00000FA0 <2000
#define TXTIME_ON_JAPAN      0x00000FA0
#define TXTIME_ON_FCCEXPAND0 0x0000003D //200ms //3D 60ms
/*****************************************************************************/
/* Defines for HST_PROTSCH_TXTIME_OFF                                        */
/*****************************************************************************/
/* TX OFF Times:
* - FCC:           0 ms
* - ETSI:          100 ms
* - CHINA:         50 ms
*/
#define TXTIME_OFF_FCC        0x00000009
#define TXTIME_OFF_ETSI       0x00000064
#define TXTIME_OFF_CHINA      0x00000064
#define TXTIME_OFF_JAPAN      0x00000032
#define TXTIME_OFF_FCCEXPAND0 0x00000009
/*****************************************************************************/
/* Defines for HST_PROTSCH_TXTIME_ON_OVHD                                    */
/*****************************************************************************/
/* TX ON Overhead Times:
* - FCC:           4 ms
* - ETSI:          4 ms
* - CHINA:         4 ms
*/
#define TXTIME_ON_OVHD_FCC        4
#define TXTIME_ON_OVHD_ETSI       4
#define TXTIME_ON_OVHD_CHINA      4
#define TXTIME_ON_OVHD_JAPAN      4
#define TXTIME_ON_OVHD_FCCEXPAND0 4
/*****************************************************************************/
/* Defines for HST_PROTSCH_TXTIME_OFF_OVHD                                   */
/*****************************************************************************/
/* TX ON Times:
* - FCC:           0 ms
* - ETSI:          12 ms
* - CHINA:         12 ms
*/
#define TXTIME_OFF_OVHD_FCC        0
#define TXTIME_OFF_OVHD_ETSI       12
#define TXTIME_OFF_OVHD_CHINA      12
#define TXTIME_OFF_OVHD_JAPAN      12
#define TXTIME_OFF_OVHD_FCCEXPAND0 0

extern const char*        host_region_name_strings[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_rftc_frqch_cfg[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_rftc_frqch_desc_plldivmult[NUM_REGIONS][MAX_AVAILABLE_CHANNELS];
extern const unsigned int host_region_defaults_hst_rftc_frqch_desc_plldacctl[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_protsch_txtime_on[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_protsch_txtime_off[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_protsch_txtime_on_ovhd[NUM_REGIONS];
extern const unsigned int host_region_defaults_hst_protsch_txtime_off_ovhd[NUM_REGIONS];

#endif
