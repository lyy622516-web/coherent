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

/* Table of region string names */
const char *host_region_name_strings[NUM_REGIONS] =
{
    "FCC",
    "ETSI",
    "CHINA840",
    "CHINA920",
    "FCCEXPAND0"
};

/*****************************************************************************/
/* Default Values for HST_RFTC_FRQCH_CFG                                     */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_rftc_frqch_cfg[NUM_REGIONS] =
{
    /* This table is used to populate the MAC register HST_RFTC_FRQCH_CFG.
    * The values below indicate the number of channels to enable
    * starting from the first element of the banked register.
    */
    NUM_FCC_CHANNELS,         /* Number of enabled channels for FCC */
    NUM_ETSI_CHANNELS,        /* Number of enabled channels for ETSI */
    NUM_CHINA_CHANNELS_840,   /* Number of enabled channels for China 840 */
    NUM_CHINA_CHANNELS_920,   /* Number of enabled channels for China 920 */
    NUM_JAPAN_CHANNELS,       /* Number of enabled channels for JAPAN */
    NUM_FCCEXPAND0_CHANNELS   /* Number of enabled channels for FCCEXPAND0 */
};

/*****************************************************************************/
/* Default Values for HST_RFTC_FRQCH_DESC_PLLDIVMULT                         */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_rftc_frqch_desc_plldivmult[NUM_REGIONS][MAX_AVAILABLE_CHANNELS] =
{
    {
        /*  */
        PLLDIVMULT_FCC_CHANNEL(26), /* 915.75 MHz 0*/
        PLLDIVMULT_FCC_CHANNEL(25), /* 915.25 MHz 1*/
        PLLDIVMULT_FCC_CHANNEL(1),  /* 903.25 MHz 2*/
        PLLDIVMULT_FCC_CHANNEL(48), /* 926.75 MHz 3*/
        PLLDIVMULT_FCC_CHANNEL(47), /* 926.25 MHz 4*/
        PLLDIVMULT_FCC_CHANNEL(3),  /* 904.25 MHz 5*/
        PLLDIVMULT_FCC_CHANNEL(49), /* 927.25 MHz 6*/
        PLLDIVMULT_FCC_CHANNEL(35), /* 920.25 MHz 7*/
        PLLDIVMULT_FCC_CHANNEL(33), /* 919.25 MHz 8*/
        PLLDIVMULT_FCC_CHANNEL(13), /* 909.25 MHz 9*/
        PLLDIVMULT_FCC_CHANNEL(32), /* 918.75 MHz 10*/
        PLLDIVMULT_FCC_CHANNEL(30), /* 917.75 MHz 11*/
        PLLDIVMULT_FCC_CHANNEL(5),  /* 905.25 MHz 12*/
        PLLDIVMULT_FCC_CHANNEL(4),  /* 904.75 MHz 13*/
        PLLDIVMULT_FCC_CHANNEL(45), /* 925.25 MHz 14*/
        PLLDIVMULT_FCC_CHANNEL(38), /* 921.75 MHz 15*/
        PLLDIVMULT_FCC_CHANNEL(24), /* 914.75 MHz 16*/
        PLLDIVMULT_FCC_CHANNEL(8),  /* 906.75 MHz 17*/
        PLLDIVMULT_FCC_CHANNEL(22), /* 913.75 MHz 18*/
        PLLDIVMULT_FCC_CHANNEL(39), /* 922.25 MHz 19*/
        PLLDIVMULT_FCC_CHANNEL(17), /* 911.25 MHz 20*/
        PLLDIVMULT_FCC_CHANNEL(18), /* 911.75 MHz 21*/
        PLLDIVMULT_FCC_CHANNEL(2),  /* 903.75 MHz 22*/
        PLLDIVMULT_FCC_CHANNEL(12), /* 908.75 MHz 23*/
        PLLDIVMULT_FCC_CHANNEL(6),  /* 905.75 MHz 24*/
        PLLDIVMULT_FCC_CHANNEL(19), /* 912.25 MHz 25*/
        PLLDIVMULT_FCC_CHANNEL(7),  /* 906.25 MHz 26*/
        PLLDIVMULT_FCC_CHANNEL(29), /* 917.25 MHz 27*/
        PLLDIVMULT_FCC_CHANNEL(23), /* 914.25 MHz 28*/
        PLLDIVMULT_FCC_CHANNEL(9),  /* 907.25 MHz 29*/
        PLLDIVMULT_FCC_CHANNEL(31), /* 918.25 MHz 30*/
        PLLDIVMULT_FCC_CHANNEL(27), /* 916.25 MHz 31*/
        PLLDIVMULT_FCC_CHANNEL(15), /* 910.25 MHz 32*/
        PLLDIVMULT_FCC_CHANNEL(16), /* 910.75 MHz 33*/
        PLLDIVMULT_FCC_CHANNEL(10), /* 907.75 MHz 34*/
        PLLDIVMULT_FCC_CHANNEL(44), /* 924.75 MHz 35*/
        PLLDIVMULT_FCC_CHANNEL(14), /* 909.75 MHz 36*/
        PLLDIVMULT_FCC_CHANNEL(34), /* 919.75 MHz 37*/
        PLLDIVMULT_FCC_CHANNEL(28), /* 916.75 MHz 38*/
        PLLDIVMULT_FCC_CHANNEL(21), /* 913.25 MHz 39*/
        PLLDIVMULT_FCC_CHANNEL(42), /* 923.75 MHz 40*/
        PLLDIVMULT_FCC_CHANNEL(11), /* 908.25 MHz 41*/
        PLLDIVMULT_FCC_CHANNEL(46), /* 925.75 MHz 42*/
        PLLDIVMULT_FCC_CHANNEL(20), /* 912.75 MHz 43*/
        PLLDIVMULT_FCC_CHANNEL(43), /* 924.25 MHz 44*/
        PLLDIVMULT_FCC_CHANNEL(37), /* 921.25 MHz 45*/
        PLLDIVMULT_FCC_CHANNEL(36), /* 920.75 MHz 46*/
        PLLDIVMULT_FCC_CHANNEL(40), /* 922.75 MHz 47*/
        PLLDIVMULT_FCC_CHANNEL(0),  /* 902.75 MHz 48*/
        PLLDIVMULT_FCC_CHANNEL(41)  /* 923.25 MHz 49*/
    },
    {
        /* ETSI Channel list */
        PLLDIVMULT_ETSI_CHANNEL(3),  /* 865.7 MHz */
        PLLDIVMULT_ETSI_CHANNEL(6),  /* 866.3 MHz */
        PLLDIVMULT_ETSI_CHANNEL(9),  /* 866.9 MHz */
        PLLDIVMULT_ETSI_CHANNEL(12), /* 867.5 MHz */
        PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL
    },
    {
        /* China Channel 840MHz list */
        PLLDIVMULT_CHINA_CHANNEL_840(9),  /* 842.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(8),  /* 842.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(10), /* 842.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(7),  /* 841.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(11), /* 842.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(6),  /* 841.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(12), /* 843.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(5),  /* 841.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(13), /* 843.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(4),  /* 841.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(14), /* 843.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(3),  /* 840.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(15), /* 843.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(2),  /* 840.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(16), /* 844.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(1),  /* 840.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(17), /* 844.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(0),  /* 840.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(18), /* 844.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_840(19), /* 844.875 MHz */
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL
    },
    {
        /* China Channel 920MHz list */
        PLLDIVMULT_CHINA_CHANNEL_920(9),  /* 922.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(8),  /* 922.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(10), /* 922.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(7),  /* 921.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(11), /* 922.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(6),  /* 921.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(12), /* 923.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(5),  /* 921.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(13), /* 923.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(4),  /* 921.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(14), /* 923.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(3),  /* 920.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(15), /* 923.875 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(2),  /* 920.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(16), /* 924.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(1),  /* 920.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(17), /* 924.375 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(0),  /* 920.125 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(18), /* 924.625 MHz */
        PLLDIVMULT_CHINA_CHANNEL_920(19), /* 924.875 MHz */
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL
    },
   {
        /* JAPAN Channel list */
        PLLDIVMULT_JAPAN_CHANNEL(0), /* 952.2 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(1), /* 952.4 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(2), /* 952.6 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(3), /* 952.8 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(4), /* 953.0 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(5), /* 953.2 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(6), /* 953.4 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(7), /* 953.6 MHz */
        PLLDIVMULT_JAPAN_CHANNEL(8), /* 953.8 MHz */
        PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL,
        PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL, PLLDIVMULT_NULL
  },
  {
        /* FCC_Expand0 Channel list */
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(26), /* 0*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(25), /* 1*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(1),  /* 2*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(48), /* 3*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(47), /* 4*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(3),  /* 5*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(49), /* 6*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(35), /* 7*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(33), /* 8*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(13), /* 9*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(32), /* 10*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(30), /* 11*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(5),  /* 12*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(4),  /* 13*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(45), /* 14*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(38), /* 15*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(24), /* 16*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(8),  /* 17*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(22), /* 18*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(39), /* 19*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(17), /* 20*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(18), /* 21*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(2),  /* 22*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(12), /* 23*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(6),  /* 24*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(19), /* 25*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(7),  /* 26*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(29), /* 27*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(23), /* 28*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(9),  /* 29*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(31), /* 30*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(27), /* 31*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(15), /* 32*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(16), /* 33*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(10), /* 34*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(44), /* 35*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(14), /* 36*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(34), /* 37*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(28), /* 38*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(21), /* 39*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(42), /* 40*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(11), /* 41*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(46), /* 42*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(20), /* 43*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(43), /* 44*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(37), /* 45*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(36), /* 46*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(40), /* 47*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(0),  /* 48*/
        PLLDIVMULT_FCC_CHANNEL_EXPAND0(41)  /* 49*/
    },
};

/*****************************************************************************/
/* Default Values for HST_PROTSCH_TXTIME_ON                                  */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_protsch_txtime_on[NUM_REGIONS] =
{
    TXTIME_ON_FCC,
    TXTIME_ON_ETSI,
    TXTIME_ON_CHINA,
    TXTIME_ON_CHINA,
    TXTIME_ON_JAPAN,
    TXTIME_ON_FCCEXPAND0
};

/*****************************************************************************/
/* Default Values for HST_PROTSCH_TXTIME_OFF                                 */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_protsch_txtime_off[NUM_REGIONS] =
{
    TXTIME_OFF_FCC,
    TXTIME_OFF_ETSI,
    TXTIME_OFF_CHINA,
    TXTIME_OFF_CHINA,
    TXTIME_OFF_JAPAN,
    TXTIME_OFF_FCCEXPAND0
};

/*****************************************************************************/
/* Default Values for HST_PROTSCH_TXTIME_ON                                  */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_protsch_txtime_on_ovhd[NUM_REGIONS] =
{
    TXTIME_ON_OVHD_FCC,
    TXTIME_ON_OVHD_ETSI,
    TXTIME_ON_OVHD_CHINA,
    TXTIME_ON_OVHD_CHINA,
    TXTIME_ON_OVHD_JAPAN,
    TXTIME_ON_OVHD_FCCEXPAND0
};

/*****************************************************************************/
/* Default Values for HST_PROTSCH_TXTIME_OFF                                 */
/*****************************************************************************/
const unsigned int host_region_defaults_hst_protsch_txtime_off_ovhd[NUM_REGIONS] =
{
    TXTIME_OFF_OVHD_FCC,
    TXTIME_OFF_OVHD_ETSI,
    TXTIME_OFF_OVHD_CHINA,
    TXTIME_OFF_OVHD_CHINA,
    TXTIME_OFF_OVHD_JAPAN,
    TXTIME_OFF_OVHD_FCCEXPAND0
};
