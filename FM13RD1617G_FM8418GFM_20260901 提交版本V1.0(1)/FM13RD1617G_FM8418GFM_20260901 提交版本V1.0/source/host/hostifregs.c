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

/* Register Data
   Array of actual data values which are initialized to their power on defaults */

static unsigned int regdata_0x0000[1] = { 0x00000000 }; // MAC_VER
static unsigned int regdata_0x0001[1] = { 0x00000000 }; // MAC_INFO
static unsigned int regdata_0x0002[1] = { 0x00000000 }; // MAC_RFTRANSINFO
static unsigned int regdata_0x0003[1] = { 0xA5A55A5A }; // MAC_DBG1
static unsigned int regdata_0x0004[1] = { 0x00000000 }; // MAC_DBG2
static unsigned int regdata_0x0005[1] = { 0x00000000 }; // MAC_ERROR
static unsigned int regdata_0x0006[1] = { 0x00000000 }; // MAC_LAST_ERROR
static unsigned int regdata_0x0007[1] = { 0x00000000 }; // MAC_STATE
static unsigned int regdata_0x0008[1] = { 0x00000000 }; // MAC_XCVR_HEALTH_CHECK_FAIL_COUNT
static unsigned int regdata_0x0009[1] = { 0x00000000 }; // MAC_LAST_COMMAND_DURATION
static unsigned int regdata_0x000A[1] = { 0x00000000 }; // MAC_KEY
static unsigned int regdata_0x000B[2] = { 0x00000000, 0x00000000 }; // MAC_ERROR_DIAGNOSTIC_SEL
static unsigned int regdata_0x000C[3] = { 0x00000000, 0x00000000, 0x00000000 }; // MAC_ERROR_DIAGNOSTIC
static unsigned int regdata_0x000D[1] = { 0x00000000 }; // MAC_FW_DEFAULT_VALUE_SOURCE
static unsigned int regdata_0x000E[1] = { 0x00000000 }; // MAC_NV_UPDATE_CONTROL
static unsigned int regdata_0x000F[1] = { 0x00000000 }; // MAC_BL_VER
static unsigned int regdata_0x0010[1] = { 0x00000000 }; // MAC_ACTIVE_FW
static unsigned int regdata_0x0011[1] = { 0x00000000 }; // MAC_FW_CRC
static unsigned int regdata_0x0012[1] = { 0x00000000 }; // MAC_MICROPROCESSOR_ID
static unsigned int regdata_0x0013[1] = { 0x00000000 }; // MAC_FW_CREATE_TIME
static unsigned int regdata_0x0100[1] = { 0x00000000 }; // HST_ENGTEST_ARG0
static unsigned int regdata_0x0101[1] = { 0x00000000 }; // HST_ENGTEST_ARG1
static unsigned int regdata_0x0102[1] = { 0x00000002 }; // HST_DBG1
static unsigned int regdata_0x0103[1] = { 0xFFFFFFFF }; // RESERVED_0x0103
static unsigned int regdata_0x0104[1] = { 0x00000000 }; // HST_TX_RANDOM_DATA_DURATION
static unsigned int regdata_0x0105[1] = { 0x00000000 }; // HST_TX_RANDOM_DATA_CONTROL
static unsigned int regdata_0x0106[1] = { 0x00000000 }; // HST_TX_RANDOM_DATA_ON_TIME
static unsigned int regdata_0x0107[1] = { 0x00000000 }; // HST_TX_RANDOM_DATA_OFF_TIME
static unsigned int regdata_0x0108[1] = { 0x00000000 }; // HST_SET_FREQUENCY_CFG
static unsigned int regdata_0x0109[1] = { 0x00000000 }; // HST_SET_FREQUENCY_CHANNEL
static unsigned int regdata_0x010A[1] = { 0x000df732 }; // HST_SET_FREQUENCY_KHZ
static unsigned int regdata_0x010B[1] = { 0x00000000 }; // HST_SET_FREQUENCY_PLLDIVMULT
static unsigned int regdata_0x010C[1] = { 0x00000000 }; // HST_SET_FREQUENCY_PLLDACCTL
static unsigned int regdata_0x010D[1] = { 0x00000000 }; // HST_TEST_FREQUENCY_PLLDIVMULT
static unsigned int regdata_0x010E[1] = { 0x00000000 }; // HST_TEST_FREQUENCY_PLLDACCTL
static unsigned int regdata_0x010F[1] = { 0xFFFFFFFF }; // RESERVED_0x010F
static unsigned int regdata_0x0110[1] = { 0x00000000 }; // HST_TEST_INVENTORY_CFG
static unsigned int regdata_0x0111[2] = { 0x00000000, 0x00000000 }; // HST_ENGTEST_RESULT_SEL
static unsigned int regdata_0x0112[2] = { 0x00000000, 0x00000000 }; // HST_ENGTEST_RESULT
static unsigned int regdata_0x0113[1] = { 0x00000000 }; // HST_TEST_ANTENNA
static unsigned int regdata_0x0114[1] = { 0x0000012C }; // HST_TEST_RFPOWER
static unsigned int regdata_0x0115[1] = { 0x00000000 }; // HST_INJECT_RANDOM_TX_COUNT
static unsigned int regdata_0x0116[1] = { 0x00000000 }; // HST_TEST_MANUAL_OVERRIDE
static unsigned int regdata_0x0117[1] = { 0x00000500 }; // HST_MAX_PC_EPC_LEN
static unsigned int regdata_0x0118[1] = { 0x00000238 }; // HST_MAX_READ_LEN
static unsigned int regdata_0x0119[1] = { 0xFFFFFFFF }; // RESERVED_0x0119
static unsigned int regdata_0x011A[1] = { 0xFFFFFFFF }; // RESERVED_0x011A
static unsigned int regdata_0x011B[1] = { 0xFFFFFFFF }; // RESERVED_0x011B
static unsigned int regdata_0x011C[1] = { 0xFFFFFFFF }; // RESERVED_0x011C
static unsigned int regdata_0x011D[1] = { 0xFFFFFFFF }; // RESERVED_0x011D
static unsigned int regdata_0x011E[1] = { 0xFFFFFFFF }; // RESERVED_0x011E
static unsigned int regdata_0x011F[1] = { 0xFFFFFFFF }; // RESERVED_0x011F
static unsigned int regdata_0x0120[1] = { 0x00000311 }; // HST_FORMAT_OEM_CONFIGURATION
static unsigned int regdata_0x0121[1] = { 0x00000000 }; // HST_FORMAT_OEM_KEY_CHECK
static unsigned int regdata_0x0122[1] = { 0xFFFFFFFF }; // RESERVED_0x0122
static unsigned int regdata_0x0123[1] = { 0x00000000 }; // HST_CALIBRATION_CONTROL
static unsigned int regdata_0x0124[1] = { 0x00000003 }; // HST_CAL_PA_BIAS_CONFIG
static unsigned int regdata_0x0125[1] = { 0x00000000 }; // HST_CAL_PA_BIAS_MEASUREMENT
static unsigned int regdata_0x0126[1] = { 0x00000000 }; // HST_CAL_PA_BIAS_TARGET_CURRENT
static unsigned int regdata_0x0127[1] = { 0x00000000 }; // HST_CAL_PA_BIAS_CURRENT_PER_LSB
static unsigned int regdata_0x0128[1] = { 0xFFFFFFFF }; // RESERVED_0x0128
static unsigned int regdata_0x0200[1] = { 0x00000000 }; // HST_PWRMGMT
static unsigned int regdata_0x0201[1] = { 0x00000210 }; // HST_CMNDIAGS
static unsigned int regdata_0x0202[1] = { 0x00000000 }; // HST_TRACE
static unsigned int regdata_0x0203[1] = { 0x00000000 }; // HST_FMSH_EXTENSIONS
static unsigned int regdata_0x0204[1] = { 0x00000000 }; // HST_PWRMGMT_STATUS
static unsigned int regdata_0x0205[1] = { 0x00000000 }; // HST_INVENTORY_PACKET_CONTROL
static unsigned int regdata_0x0300[1] = { 0x00000000 }; // HST_REGULATORY_REGION
static unsigned int regdata_0x0301[1] = { 0x00000000 }; // HST_PROTSCH_LBTCFG
static unsigned int regdata_0x0302[1] = { 0xFFFFFFFF }; // RESERVED_0x0302
static unsigned int regdata_0x0303[1] = { 0x00000000 }; // HST_PROTSCH_FTIME
static unsigned int regdata_0x0304[1] = { 0xFFFFFFFF }; // RESERVED_0x0304
static unsigned int regdata_0x0305[1] = { 0xFFFFFFFF }; // RESERVED_0x0305
static unsigned int regdata_0x0306[1] = { 0x00000000 }; // HST_PROTSCH_TXTIME_ON
static unsigned int regdata_0x0307[1] = { 0x00000000 }; // HST_PROTSCH_TXTIME_OFF
static unsigned int regdata_0x0308[1] = { 0xFFFFFFFF }; // RESERVED_0x0308
static unsigned int regdata_0x0309[1] = { 0xFFFFFFFF }; // RESERVED_0x0309
static unsigned int regdata_0x030A[1] = { 0x00000000 }; // HST_PROTSCH_ADJCW
static unsigned int regdata_0x030B[1] = { 0xFFFFFFFF }; // RESERVED_0x030B
static unsigned int regdata_0x030C[1] = { 0x00000000 }; // HST_PROTSCH_TXTIME_ON_OVHD
static unsigned int regdata_0x030D[1] = { 0x00000000 }; // HST_PROTSCH_TXTIME_OFF_OVHD
static unsigned int regdata_0x030E[1] = { 0x000000FF }; // HST_PROTSCH_LBTRSSI
static unsigned int regdata_0x0400[1] = { 0x00000000 }; // HST_MBP_ADDR
static unsigned int regdata_0x0401[1] = { 0x00000000 }; // HST_MBP_DATA
static unsigned int regdata_0x0402[1] = { 0xFFFFFFFF }; // HST_LBT_RESULT_RSSI
static unsigned int regdata_0x0403[1] = { 0xFFFFFFFF }; // RESERVED_0x0403
static unsigned int regdata_0x0404[1] = { 0xFFFFFFFF }; // RESERVED_0x0404
static unsigned int regdata_0x0405[1] = { 0xFFFFFFFF }; // RESERVED_0x0405
static unsigned int regdata_0x0406[1] = { 0xFFFFFFFF }; // RESERVED_0x0406
static unsigned int regdata_0x0407[1] = { 0xFFFFFFFF }; // RESERVED_0x0407
static unsigned int regdata_0x0408[1] = { 0x00000000 }; // HST_LPROF_SEL
static unsigned int regdata_0x0409[1] = { 0x00000000 }; // HST_LPROF_ADDR
static unsigned int regdata_0x040A[1] = { 0x00000000 }; // HST_LPROF_DATA
static unsigned int regdata_0x0500[1] = { 0x00000000 }; // HST_OEM_ADDR
static unsigned int regdata_0x0501[1] = { 0x00000000 }; // HST_OEM_DATA
static unsigned int regdata_0x0502[1] = { 0x00000000 }; // HST_OEM_STRING_TYPE
static unsigned int regdata_0x0503[1] = { 0x00000000 }; // HST_OEM_STRING_LENGTH
static unsigned int regdata_0x0504[2] = { 0x00000000, 0x00000000 }; // HST_OEM_STRING_CHAR_SEL
static unsigned int regdata_0x0505[79] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_OEM_STRING_CHAR
static unsigned int regdata_0x0600[1] = { 0x00000000 }; // HST_GPIO_INMSK
static unsigned int regdata_0x0601[1] = { 0x00000000 }; // HST_GPIO_OUTMSK
static unsigned int regdata_0x0602[1] = { 0x00000000 }; // HST_GPIO_OUTVAL
static unsigned int regdata_0x0603[1] = { 0x00000000 }; // HST_GPIO_CFG
static unsigned int regdata_0x0700[1] = { 0x00000001 }; // HST_ANT_CYCLES
static unsigned int regdata_0x0701[2] = { 0x00000000, 0x00000000 }; // HST_ANT_DESC_SEL
static unsigned int regdata_0x0702[16] = { 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_ANT_DESC_CFG
static unsigned int regdata_0x0703[16] = { 0x00000000, 0x00000001, 0x00000002, 0x00000003, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_ANT_DESC_STAT
static unsigned int regdata_0x0704[16] = { 0x00000000, 0x00000001, 0x00000002, 0x00000003, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_ANT_DESC_PORTDEF
static unsigned int regdata_0x0705[16] = { 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0, 0x000007D0 }; // HST_ANT_DESC_DWELL
static unsigned int regdata_0x0706[16] = { 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C, 0x0000012C }; // HST_ANT_DESC_RFPOWER
static unsigned int regdata_0x0707[16] = { 0x00000000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000, 0x00002000 }; // HST_ANT_DESC_INV_CNT
static unsigned int regdata_0x0800[2] = { 0x00000000, 0x00000000 }; // HST_TAGMSK_DESC_SEL
static unsigned int regdata_0x0801[8] = { 0x00000005, 0x00000005, 0x00000005, 0x00000005, 0x00000005, 0x00000005, 0x00000005, 0x00000005 }; // HST_TAGMSK_DESC_CFG
static unsigned int regdata_0x0802[8] = { 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001, 0x00000001 }; // HST_TAGMSK_BANK
static unsigned int regdata_0x0803[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_PTR
static unsigned int regdata_0x0804[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_LEN
static unsigned int regdata_0x0805[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_0_3
static unsigned int regdata_0x0806[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_4_7
static unsigned int regdata_0x0807[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_8_11
static unsigned int regdata_0x0808[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_12_15
static unsigned int regdata_0x0809[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_16_19
static unsigned int regdata_0x080A[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_20_23
static unsigned int regdata_0x080B[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_24_27
static unsigned int regdata_0x080C[8] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGMSK_28_31
static unsigned int regdata_0x0900[1] = { 0x000000C0 }; // HST_QUERY_CFG
static unsigned int regdata_0x0901[1] = { 0x00004001 }; // HST_INV_CFG
static unsigned int regdata_0x0902[2] = { 0x00000001, 0x00000001 }; // HST_INV_SEL
static unsigned int regdata_0x0903[4] = { 0x00000004, 0x000040F4, 0x00006443, 0x00006443 }; // HST_INV_ALG_PARM_0
static unsigned int regdata_0x0904[4] = { 0x00000000, 0x00000005, 0x00000000, 0x0000000B }; // HST_INV_ALG_PARM_1 retry
static unsigned int regdata_0x0905[4] = { 0x00000003, 0x00000001, 0x00000003, 0x00000001 }; // HST_INV_ALG_PARM_2
static unsigned int regdata_0x0906[4] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_INV_ALG_PARM_3
static unsigned int regdata_0x0907[1] = { 0x00000000 }; // HST_INV_RSSI_FILTERING_CONFIG
static unsigned int regdata_0x0908[1] = { 0x00000000 }; // HST_INV_RSSI_FILTERING_THRESHOLD
static unsigned int regdata_0x0909[1] = { 0x00000000 }; // HST_INV_RSSI_FILTERING_COUNT
static unsigned int regdata_0x090A[1] = { 0xFFFFFFFF }; // RESERVED_0x090A
static unsigned int regdata_0x090B[1] = { 0xFFFFFFFF }; // RESERVED_0x090B
static unsigned int regdata_0x090C[1] = { 0xFFFFFFFF }; // RESERVED_0x090C
static unsigned int regdata_0x090D[1] = { 0xFFFFFFFF }; // RESERVED_0x090D
static unsigned int regdata_0x090E[1] = { 0xFFFFFFFF }; // RESERVED_0x090E
static unsigned int regdata_0x090F[1] = { 0xFFFFFFFF }; // RESERVED_0x090F
static unsigned int regdata_0x0910[1] = { 0xFFFFFFFF }; // RESERVED_0x0910
static unsigned int regdata_0x0911[1] = { 0x00000000 }; // HST_INV_EPC_MATCH_CFG
static unsigned int regdata_0x0912[1] = { 0x00000000 }; // HST_INV_EPCDAT_0_3
static unsigned int regdata_0x0913[1] = { 0x00000000 }; // HST_INV_EPCDAT_4_7
static unsigned int regdata_0x0914[1] = { 0x00000000 }; // HST_INV_EPCDAT_8_11
static unsigned int regdata_0x0915[1] = { 0x00000000 }; // HST_INV_EPCDAT_12_15
static unsigned int regdata_0x0916[1] = { 0x00000000 }; // HST_INV_EPCDAT_16_19
static unsigned int regdata_0x0917[1] = { 0x00000000 }; // HST_INV_EPCDAT_20_23
static unsigned int regdata_0x0918[1] = { 0x00000000 }; // HST_INV_EPCDAT_24_27
static unsigned int regdata_0x0919[1] = { 0x00000000 }; // HST_INV_EPCDAT_28_31
static unsigned int regdata_0x091A[1] = { 0x00000000 }; // HST_INV_EPCDAT_32_35
static unsigned int regdata_0x091B[1] = { 0x00000000 }; // HST_INV_EPCDAT_36_39
static unsigned int regdata_0x091C[1] = { 0x00000000 }; // HST_INV_EPCDAT_40_43
static unsigned int regdata_0x091D[1] = { 0x00000000 }; // HST_INV_EPCDAT_44_47
static unsigned int regdata_0x091E[1] = { 0x00000000 }; // HST_INV_EPCDAT_48_51
static unsigned int regdata_0x091F[1] = { 0x00000000 }; // HST_INV_EPCDAT_52_55
static unsigned int regdata_0x0920[1] = { 0x00000000 }; // HST_INV_EPCDAT_56_59
static unsigned int regdata_0x0921[1] = { 0x00000000 }; // HST_INV_EPCDAT_60_63
static unsigned int regdata_0x0922[1] = { 0xFFFFFFFF }; // RESERVED_0x0922
static unsigned int regdata_0x0923[1] = { 0xFFFFFFFF }; // RESERVED_0x0923
static unsigned int regdata_0x0924[1] = { 0xFFFFFFFF }; // RESERVED_0x0924
static unsigned int regdata_0x0925[1] = { 0xFFFFFFFF }; // RESERVED_0x0925
static unsigned int regdata_0x0926[1] = { 0xFFFFFFFF }; // RESERVED_0x0926
static unsigned int regdata_0x0927[1] = { 0xFFFFFFFF }; // RESERVED_0x0927
static unsigned int regdata_0x0928[1] = { 0xFFFFFFFF }; // RESERVED_0x0928
static unsigned int regdata_0x0929[1] = { 0xFFFFFFFF }; // RESERVED_0x0929
static unsigned int regdata_0x092A[1] = { 0xFFFFFFFF }; // RESERVED_0x092A
static unsigned int regdata_0x092B[1] = { 0xFFFFFFFF }; // RESERVED_0x092B
static unsigned int regdata_0x092C[1] = { 0xFFFFFFFF }; // RESERVED_0x092C
static unsigned int regdata_0x092D[1] = { 0xFFFFFFFF }; // RESERVED_0x092D
static unsigned int regdata_0x092E[1] = { 0xFFFFFFFF }; // RESERVED_0x092E
static unsigned int regdata_0x092F[1] = { 0xFFFFFFFF }; // RESERVED_0x092F
static unsigned int regdata_0x0930[1] = { 0x00000000 }; // HST_INV_STATS_DURATION
static unsigned int regdata_0x0931[1] = { 0x00000000 }; // HST_INV_STATS_QUERY
static unsigned int regdata_0x0932[1] = { 0x00000000 }; // HST_INV_STATS_RN16RCV
static unsigned int regdata_0x0933[1] = { 0x00000000 }; // HST_INV_STATS_RN16TO
static unsigned int regdata_0x0934[1] = { 0x00000000 }; // HST_INV_STATS_EPCTO
static unsigned int regdata_0x0935[1] = { 0x00000000 }; // HST_INV_STATS_TAGREADS
static unsigned int regdata_0x0936[1] = { 0x00000000 }; // HST_INV_STATS_EPCCRC
static unsigned int regdata_0x0937[1] = { 0x00000000 }; // HST_LBT_STATS_INTF_DURATION
static unsigned int regdata_0x0938[1] = { 0x00000000 }; // HST_LBT_STATS_INTF_COUNT
static unsigned int regdata_0x0A00[1] = { 0xFFFFFFFF }; // RESERVED_0x0A00
static unsigned int regdata_0x0A01[1] = { 0x00000006 }; // HST_TAGACC_DESC_CFG
static unsigned int regdata_0x0A02[1] = { 0x00000001 }; // HST_TAGACC_BANK
static unsigned int regdata_0x0A03[1] = { 0x00000002 }; // HST_TAGACC_PTR
static unsigned int regdata_0x0A04[1] = { 0x00000001 }; // HST_TAGACC_CNT
static unsigned int regdata_0x0A05[1] = { 0x00000000 }; // HST_TAGACC_LOCKCFG
static unsigned int regdata_0x0A06[1] = { 0x00000000 }; // HST_TAGACC_ACCPWD
static unsigned int regdata_0x0A07[1] = { 0x00000000 }; // HST_TAGACC_KILLPWD
static unsigned int regdata_0x0A08[2] = { 0x00000000, 0x00000000 }; // HST_TAGWRDAT_SEL
static unsigned int regdata_0x0A09[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_0
static unsigned int regdata_0x0A0A[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_1
static unsigned int regdata_0x0A0B[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_2
static unsigned int regdata_0x0A0C[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_3
static unsigned int regdata_0x0A0D[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_4
static unsigned int regdata_0x0A0E[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_5
static unsigned int regdata_0x0A0F[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_6
static unsigned int regdata_0x0A10[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_7
static unsigned int regdata_0x0A11[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_8
static unsigned int regdata_0x0A12[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_9
static unsigned int regdata_0x0A13[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_10
static unsigned int regdata_0x0A14[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_11
static unsigned int regdata_0x0A15[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_12
static unsigned int regdata_0x0A16[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_13
static unsigned int regdata_0x0A17[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_14
static unsigned int regdata_0x0A18[16] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_TAGWRDAT_15
static unsigned int regdata_0x0A19[1] = { 0x00000000 }; // HST_TAGQTDAT
static unsigned int regdata_0x0A1A[1] = { 0x00001006 }; // HST_TAGMEASOPT
static unsigned int regdata_0x0A1B[1] = { 0x00000000 }; // HST_TAGTLOGOPT_0
static unsigned int regdata_0x0A1C[1] = { 0x00000000 }; // HST_TAGTLOGOPT_1
static unsigned int regdata_0x0A1D[1] = { 0x000803E8 }; // HST_TAGTLOGOPT_2
static unsigned int regdata_0x0A1E[1] = { 0x00000000 }; // HST_TAGTLOGOPT_3
static unsigned int regdata_0x0B00[1] = { 0x00000000 }; // MAC_RFTC_PAPWRLEV
static unsigned int regdata_0x0B01[1] = { 0x000003B6 }; // HST_RFTC_PAPWRCTL_PGAIN
static unsigned int regdata_0x0B02[1] = { 0x0000044C }; // HST_RFTC_PAPWRCTL_IGAIN
static unsigned int regdata_0x0B03[1] = { 0x00000082 }; // MAC_RFTC_AUTO_REVPWRLEV
static unsigned int regdata_0x0B04[1] = { 0x00000000 }; // MAC_RFTC_REVPWRLEV
static unsigned int regdata_0x0B05[1] = { 0x0000001E }; // HST_RFTC_REVPWRTHRSH
static unsigned int regdata_0x0B06[1] = { 0x00000000 }; // MAC_RFTC_AMBIENTTEMP
static unsigned int regdata_0x0B07[1] = { 0x00000046 }; // HST_RFTC_AMBIENTTEMPTHRSH
static unsigned int regdata_0x0B08[1] = { 0x00000000 }; // MAC_RFTC_XCVRTEMP
static unsigned int regdata_0x0B09[1] = { 0x00000046 }; // HST_RFTC_XCVRTEMPTHRESH
static unsigned int regdata_0x0B0A[1] = { 0x00000000 }; // MAC_RFTC_PATEMP
static unsigned int regdata_0x0B0B[1] = { 0x0000007D }; // HST_RFTC_PATEMPTHRSH
static unsigned int regdata_0x0B0C[1] = { 0xFFFFFFFF }; // RESERVED_0x0B0C
static unsigned int regdata_0x0B0D[1] = { 0x00000005 }; // HST_RFTC_PAPWRCTL_AIWDELAY
static unsigned int regdata_0x0B0E[1] = { 0x00000000 }; // MAC_RFTC_PAPWRCTL_STAT0
static unsigned int regdata_0x0B0F[1] = { 0x00000000 }; // MAC_RFTC_PAPWRCTL_STAT1
static unsigned int regdata_0x0B10[1] = { 0x00000000 }; // MAC_RFTC_PAPWRCTL_STAT2
static unsigned int regdata_0x0B11[1] = { 0x00000000 }; // MAC_RFTC_PAPWRCTL_STAT3
static unsigned int regdata_0x0B12[1] = { 0x000FFFFF }; // HST_RFTC_ANTSENSRESTHRSH
static unsigned int regdata_0x0B13[1] = { 0x00000003 }; // HST_RFTC_IFLNAAGCRANGE
static unsigned int regdata_0x0B14[1] = { 0x00000000 }; // MAC_RFTC_LAST_ANARXGAINNORM
static unsigned int regdata_0x0B15[1] = { 0x00000000 }; // HST_RFTC_OPENLOOPPWRCTRL
static unsigned int regdata_0x0B16[1] = { 0x00000000 }; // HST_RFTC_SIR_CFG
static unsigned int regdata_0x0B17[1] = { 0xFFFFFFFF }; // RESERVED_0x0B17
static unsigned int regdata_0x0B18[1] = { 0xFFFFFFFF }; // RESERVED_0x0B18
static unsigned int regdata_0x0B19[1] = { 0xFFFFFFFF }; // RESERVED_0x0B19
static unsigned int regdata_0x0B1A[1] = { 0x00000000 }; // HST_RFTC_DC_OFFSET_COEFF
static unsigned int regdata_0x0B1B[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_BIAS_DAC
static unsigned int regdata_0x0B1C[1] = { 0x00000000 }; // HST_RFTC_ANT_STA_CHK
static unsigned int regdata_0x0B1D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B1D
static unsigned int regdata_0x0B1E[1] = { 0xFFFFFFFF }; // RESERVED_0x0B1E
static unsigned int regdata_0x0B1F[1] = { 0xFFFFFFFF }; // RESERVED_0x0B1F
static unsigned int regdata_0x0B20[1] = { 0xFFFFFFFF }; // RESERVED_0x0B20
static unsigned int regdata_0x0B21[1] = { 0xFFFFFFFF }; // RESERVED_0x0B21
static unsigned int regdata_0x0B22[1] = { 0xFFFFFFFF }; // RESERVED_0x0B22
static unsigned int regdata_0x0B23[1] = { 0xFFFFFFFF }; // RESERVED_0x0B23
static unsigned int regdata_0x0B24[1] = { 0xFFFFFFFF }; // RESERVED_0x0B24
static unsigned int regdata_0x0B25[1] = { 0xFFFFFFFF }; // RESERVED_0x0B25
static unsigned int regdata_0x0B26[1] = { 0xFFFFFFFF }; // RESERVED_0x0B26
static unsigned int regdata_0x0B27[1] = { 0xFFFFFFFF }; // RESERVED_0x0B27
static unsigned int regdata_0x0B28[1] = { 0xFFFFFFFF }; // RESERVED_0x0B28
static unsigned int regdata_0x0B29[1] = { 0x00000000 }; // HST_RFTC_CAL_RFFWDPWR_A2
static unsigned int regdata_0x0B2A[1] = { 0x00000000 }; // HST_RFTC_CAL_RFFWDPWR_A1
static unsigned int regdata_0x0B2B[1] = { 0x00000000 }; // HST_RFTC_CAL_RFFWDPWR_A0
static unsigned int regdata_0x0B2C[1] = { 0x00000032 }; // HST_RFTC_FWDPWRTHRSH
static unsigned int regdata_0x0B2D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B2D
static unsigned int regdata_0x0B2E[1] = { 0xFFFFFFFF }; // RESERVED_0x0B2E
static unsigned int regdata_0x0B2F[1] = { 0xFFFFFFFF }; // RESERVED_0x0B2F
static unsigned int regdata_0x0B30[1] = { 0xFFFFFFFF }; // RESERVED_0x0B30
static unsigned int regdata_0x0B31[1] = { 0xFFFFFFFF }; // RESERVED_0x0B31
static unsigned int regdata_0x0B32[1] = { 0xFFFFFFFF }; // RESERVED_0x0B32
static unsigned int regdata_0x0B33[1] = { 0xFFFFFFFF }; // RESERVED_0x0B33
static unsigned int regdata_0x0B34[1] = { 0xFFFFFFFF }; // RESERVED_0x0B34
static unsigned int regdata_0x0B35[1] = { 0xFFFFFFFF }; // RESERVED_0x0B35
static unsigned int regdata_0x0B36[1] = { 0xFFFFFFFF }; // RESERVED_0x0B36
static unsigned int regdata_0x0B37[1] = { 0xFFFFFFFF }; // RESERVED_0x0B37
static unsigned int regdata_0x0B38[1] = { 0xFFFFFFFF }; // RESERVED_0x0B38
static unsigned int regdata_0x0B39[1] = { 0xFFFFFFFF }; // RESERVED_0x0B39
static unsigned int regdata_0x0B3A[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3A
static unsigned int regdata_0x0B3B[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3B
static unsigned int regdata_0x0B3C[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3C
static unsigned int regdata_0x0B3D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3D
static unsigned int regdata_0x0B3E[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3E
static unsigned int regdata_0x0B3F[1] = { 0xFFFFFFFF }; // RESERVED_0x0B3F
static unsigned int regdata_0x0B40[1] = { 0x00000000 }; // HST_RFTC_FRQHOPMODE
static unsigned int regdata_0x0B41[1] = { 0x00000001 }; // HST_RFTC_FRQHOPENTRYCNT
static unsigned int regdata_0x0B42[1] = { 0x00000000 }; // HST_RFTC_FRQHOPTABLEINDEX
static unsigned int regdata_0x0B43[1] = { 0x00000000 }; // MAC_RFTC_HOPCNT
static unsigned int regdata_0x0B44[1] = { 0x00000000 }; // HST_RFTC_MINHOPDUR
static unsigned int regdata_0x0B45[1] = { 0x00000190 }; // HST_RFTC_MAXHOPDUR
static unsigned int regdata_0x0B46[1] = { 0x00000000 }; // HST_RFTC_FRQHOPRANDSEED
static unsigned int regdata_0x0B47[1] = { 0x00000000 }; // MAC_RFTC_FRQHOPSHFTREGVAL
static unsigned int regdata_0x0B48[1] = { 0x00000000 }; // MAC_RFTC_FRQHOPRANDNUMCNT
static unsigned int regdata_0x0B49[1] = { 0x00000000 }; // HST_RFTC_FRQCHINDEX
static unsigned int regdata_0x0B4A[1] = { 0x000007D0 }; // HST_RFTC_PLLLOCKTIMEOUT
static unsigned int regdata_0x0B4B[1] = { 0xFFFFFFFF }; // RESERVED_0x0B4B
static unsigned int regdata_0x0B4C[1] = { 0xFFFFFFFF }; // RESERVED_0x0B4C
static unsigned int regdata_0x0B4D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B4D
static unsigned int regdata_0x0B4E[1] = { 0x000001AE }; // HST_RFTC_BERREADDELAY
static unsigned int regdata_0x0B4F[1] = { 0xFFFFFFFF }; // RESERVED_0x0B4F
static unsigned int regdata_0x0B50[1] = { 0x00000000 }; // MAC_RFTC_FWDRFPWRRAWADC
static unsigned int regdata_0x0B51[1] = { 0x00000000 }; // MAC_RFTC_REVRFPWRRAWADC
static unsigned int regdata_0x0B52[1] = { 0x00000000 }; // MAC_RFTC_ANTSENSERAWADC
static unsigned int regdata_0x0B53[1] = { 0x00000000 }; // MAC_RFTC_AMBTEMPRAWADC
static unsigned int regdata_0x0B54[1] = { 0x00000000 }; // MAC_RFTC_PATEMPRAWADC
static unsigned int regdata_0x0B55[1] = { 0x00000000 }; // MAC_RFTC_XCVRTEMPRAWADC
static unsigned int regdata_0x0B56[1] = { 0x00000000 }; // MAC_RFTC_PACURRENT
static unsigned int regdata_0x0B57[1] = { 0x00000000 }; // MAC_RFTC_PACURRENTADC
static unsigned int regdata_0x0B58[1] = { 0xFFFFFFFF }; // RESERVED_0x0B58
static unsigned int regdata_0x0B59[1] = { 0xFFFFFFFF }; // RESERVED_0x0B59
static unsigned int regdata_0x0B5A[1] = { 0xFFFFFFFF }; // RESERVED_0x0B5A
static unsigned int regdata_0x0B5B[1] = { 0xFFFFFFFF }; // RESERVED_0x0B5B
static unsigned int regdata_0x0B5C[1] = { 0xFFFFFFFF }; // RESERVED_0x0B5C
static unsigned int regdata_0x0B5D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B5D
static unsigned int regdata_0x0B5E[1] = { 0xFFFFFFFF }; // RESERVED_0x0B5E
static unsigned int regdata_0x0B5F[1] = { 0x00000001 }; // HST_RFTC_ACTIVE_PROFILE
static unsigned int regdata_0x0B60[1] = { 0x00000000 }; // HST_RFTC_CURRENT_PROFILE
static unsigned int regdata_0x0B61[2] = { 0x00000001, 0x00000001 }; // HST_RFTC_PROF_SEL
static unsigned int regdata_0x0B62[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_CFG
static unsigned int regdata_0x0B63[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_ID_HIGH
static unsigned int regdata_0x0B64[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_ID_LOW
static unsigned int regdata_0x0B65[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_IDVER
static unsigned int regdata_0x0B66[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_PROTOCOL
static unsigned int regdata_0x0B67[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_R2TMODTYPE
static unsigned int regdata_0x0B68[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_TARI
static unsigned int regdata_0x0B69[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_X
static unsigned int regdata_0x0B6A[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_PW
static unsigned int regdata_0x0B6B[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_RTCAL
static unsigned int regdata_0x0B6C[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_TRCAL
static unsigned int regdata_0x0B6D[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_DIVIDERATIO
static unsigned int regdata_0x0B6E[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_MILLERNUM
static unsigned int regdata_0x0B6F[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_T2RLINKFREQ
static unsigned int regdata_0x0B70[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_VART2DELAY
static unsigned int regdata_0x0B71[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_RXDELAY
static unsigned int regdata_0x0B72[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_MINTOTT2DELAY
static unsigned int regdata_0x0B73[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_TXPROPDELAY
static unsigned int regdata_0x0B74[RFTC_NUM_DEFAULT_PROFILES] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_PROF_RSSIAVECFG
static unsigned int regdata_0x0B75[1] = { 0xFFFFFFFF }; // RESERVED_0x0B75
static unsigned int regdata_0x0B76[1] = { 0xFFFFFFFF }; // RESERVED_0x0B76
static unsigned int regdata_0x0B77[1] = { 0xFFFFFFFF }; // RESERVED_0x0B77
static unsigned int regdata_0x0B78[1] = { 0xFFFFFFFF }; // RESERVED_0x0B78
static unsigned int regdata_0x0B79[1] = { 0xFFFFFFFF }; // RESERVED_0x0B79
static unsigned int regdata_0x0B7A[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7A
static unsigned int regdata_0x0B7B[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7B
static unsigned int regdata_0x0B7C[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7C
static unsigned int regdata_0x0B7D[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7D
static unsigned int regdata_0x0B7E[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7E
static unsigned int regdata_0x0B7F[1] = { 0xFFFFFFFF }; // RESERVED_0x0B7F
static unsigned int regdata_0x0B80[1] = { 0x00000000 }; // HST_RFTC_CAL_RFREVPWR_A2
static unsigned int regdata_0x0B81[1] = { 0x00000000 }; // HST_RFTC_CAL_RFREVPWR_A1
static unsigned int regdata_0x0B82[1] = { 0x00000000 }; // HST_RFTC_CAL_RFREVPWR_A0
static unsigned int regdata_0x0B83[1] = { 0x00000000 }; // HST_RFTC_CAL_AMBIENT_TEMP_A2
static unsigned int regdata_0x0B84[1] = { 0x00000000 }; // HST_RFTC_CAL_AMBIENT_TEMP_A1
static unsigned int regdata_0x0B85[1] = { 0x00000000 }; // HST_RFTC_CAL_AMBIENT_TEMP_A0
static unsigned int regdata_0x0B86[1] = { 0x00000000 }; // HST_RFTC_CAL_XCVR_TEMP_A2
static unsigned int regdata_0x0B87[1] = { 0x00000000 }; // HST_RFTC_CAL_XCVR_TEMP_A1
static unsigned int regdata_0x0B88[1] = { 0x00000000 }; // HST_RFTC_CAL_XCVR_TEMP_A0
static unsigned int regdata_0x0B89[1] = { 0x00000000 }; // HST_RFTC_CAL_ANT_SENSE_A2
static unsigned int regdata_0x0B8A[1] = { 0x00000000 }; // HST_RFTC_CAL_ANT_SENSE_A1
static unsigned int regdata_0x0B8B[1] = { 0x00000000 }; // HST_RFTC_CAL_ANT_SENSE_A0
static unsigned int regdata_0x0B8C[1] = { 0x00000000 }; // HST_RFTC_SIR_EXTERNALLOTHRSH
static unsigned int regdata_0x0B8D[1] = { 0x00000000 }; // HST_RFTC_PA_CURRENT_TRIM
static unsigned int regdata_0x0B8E[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_TEMP_A2
static unsigned int regdata_0x0B8F[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_TEMP_A1
static unsigned int regdata_0x0B90[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_TEMP_A0
static unsigned int regdata_0x0B91[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_CURRENT_A2
static unsigned int regdata_0x0B92[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_CURRENT_A1
static unsigned int regdata_0x0B93[1] = { 0x00000000 }; // HST_RFTC_CAL_PA_CURRENT_A0
static unsigned int regdata_0x0B94[1] = { 0x00000000 }; // HST_RFTC_CAL_EPC_RSSI
static unsigned int regdata_0x0C00[1] = { 0xFFFFFFFF }; // RESERVED_0x0C00
static unsigned int regdata_0x0C01[2] = { 0x00000000, 0x00000000 }; // HST_RFTC_FRQCH_SEL
static unsigned int regdata_0x0C02[50] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_RFTC_FRQCH_CFG
static unsigned int regdata_0x0C03[50] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_RFTC_FRQCH_DESC_PLLDIVMULT
static unsigned int regdata_0x0C04[50] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // HST_RFTC_FRQCH_DESC_PLLDACCTL
static unsigned int regdata_0x0C05[50] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT0
static unsigned int regdata_0x0C06[50] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1
static unsigned int regdata_0x0C07[1] = { 0xFFFFFFFF }; // RESERVED_0x0C07
static unsigned int regdata_0x0C08[1] = { 0x00000000 }; // HST_RFTC_FRQCH_CMDSTART
static unsigned int regdata_0x0C09[1] = { 0x00000000 }; // HST_RFTC_PLL_LAST_LOCK_FREQ
static unsigned int regdata_0x0F00[1] = { 0x00000000 }; // RESERVED_CUSTOMER
static unsigned int regdata_0xF000[1] = { 0x00000000 }; // HST_CMD

/* Register Info
   Struct of register type info and pointer to regdata */

static struct macreg reginf_0x0000 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0000 }; // MAC_VER
static struct macreg reginf_0x0001 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0001 }; // MAC_INFO
static struct macreg reginf_0x0002 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0002 }; // MAC_RFTRANSINFO
static struct macreg reginf_0x0003 = { REGTYPE_NORMAL, regdata_0x0003 };   // MAC_DBG1
static struct macreg reginf_0x0004 = { REGTYPE_NORMAL, regdata_0x0004 };   // MAC_DBG2
static struct macreg reginf_0x0005 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0005 }; // MAC_ERROR
static struct macreg reginf_0x0006 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0006 }; // MAC_LAST_ERROR
static struct macreg reginf_0x0007 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0007 }; // MAC_STATE
static struct macreg reginf_0x0008 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0008 }; // MAC_XCVR_HEALTH_CHECK_FAIL_COUNT
static struct macreg reginf_0x0009 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0009 }; // MAC_LAST_COMMAND_DURATION
static struct macreg reginf_0x000A = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x000A }; // MAC_KEY
static struct macreg reginf_0x000B = { REGTYPE_SELECTOR | (3    << SELECTOR_SIZE_SHIFT), regdata_0x000B }; // MAC_ERROR_DIAGNOSTIC_SEL
static struct macreg reginf_0x000C = { REGTYPE_BANKED   | REG_READ_ONLY | (0x0B << SELECTOR_ADDRESS_SHIFT), regdata_0x000C }; // MAC_ERROR_DIAGNOSTIC
static struct macreg reginf_0x000D = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x000D }; // MAC_FW_DEFAULT_VALUE_SOURCE
static struct macreg reginf_0x000E = { REGTYPE_NORMAL, regdata_0x000E };   // MAC_NV_UPDATE_CONTROL
static struct macreg reginf_0x000F = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x000F }; // MAC_BL_VER
static struct macreg reginf_0x0010 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0010 }; // MAC_ACTIVE_FW
static struct macreg reginf_0x0011 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0011 }; // MAC_FW_CRC
static struct macreg reginf_0x0012 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0012 }; // MAC_MICROPROCESSOR_ID
static struct macreg reginf_0x0013 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0013 }; // MAC_FW_CREATE_TIME
static struct macreg reginf_0x0100 = { REGTYPE_NORMAL, regdata_0x0100 };   // HST_ENGTEST_ARG0
static struct macreg reginf_0x0101 = { REGTYPE_NORMAL, regdata_0x0101 };   // HST_ENGTEST_ARG1
static struct macreg reginf_0x0102 = { REGTYPE_NORMAL, regdata_0x0102 };   // HST_DBG1
static struct macreg reginf_0x0103 = { REGTYPE_RESERVED, regdata_0x0103 }; // RESERVED_0x0103
static struct macreg reginf_0x0104 = { REGTYPE_NORMAL, regdata_0x0104 };   // HST_TX_RANDOM_DATA_DURATION
static struct macreg reginf_0x0105 = { REGTYPE_NORMAL, regdata_0x0105 };   // HST_TX_RANDOM_DATA_CONTROL
static struct macreg reginf_0x0106 = { REGTYPE_NORMAL, regdata_0x0106 };   // HST_TX_RANDOM_DATA_ON_TIME
static struct macreg reginf_0x0107 = { REGTYPE_NORMAL, regdata_0x0107 };   // HST_TX_RANDOM_DATA_OFF_TIME
static struct macreg reginf_0x0108 = { REGTYPE_NORMAL, regdata_0x0108 };   // HST_SET_FREQUENCY_CFG
static struct macreg reginf_0x0109 = { REGTYPE_NORMAL, regdata_0x0109 };   // HST_SET_FREQUENCY_CHANNEL
static struct macreg reginf_0x010A = { REGTYPE_NORMAL, regdata_0x010A };   // HST_SET_FREQUENCY_KHZ
static struct macreg reginf_0x010B = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x010B }; // HST_SET_FREQUENCY_PLLDIVMULT
static struct macreg reginf_0x010C = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x010C }; // HST_SET_FREQUENCY_PLLDACCTL
static struct macreg reginf_0x010D = { REGTYPE_NORMAL, regdata_0x010D };   // HST_TEST_FREQUENCY_PLLDIVMULT
static struct macreg reginf_0x010E = { REGTYPE_NORMAL, regdata_0x010E };   // HST_TEST_FREQUENCY_PLLDACCTL
static struct macreg reginf_0x010F = { REGTYPE_RESERVED, regdata_0x010F }; // RESERVED_0x010F
static struct macreg reginf_0x0110 = { REGTYPE_NORMAL, regdata_0x0110 };   // HST_TEST_INVENTORY_CFG
static struct macreg reginf_0x0111 = { REGTYPE_SELECTOR | (2    << SELECTOR_SIZE_SHIFT), regdata_0x0111 }; // HST_ENGTEST_RESULT_SEL
static struct macreg reginf_0x0112 = { REGTYPE_BANKED   | REG_READ_ONLY | (0x11 << SELECTOR_ADDRESS_SHIFT), regdata_0x0112 }; // HST_ENGTEST_RESULT
static struct macreg reginf_0x0113 = { REGTYPE_NORMAL, regdata_0x0113 };   // HST_TEST_ANTENNA
static struct macreg reginf_0x0114 = { REGTYPE_NORMAL, regdata_0x0114 };   // HST_TEST_RFPOWER
static struct macreg reginf_0x0115 = { REGTYPE_NORMAL, regdata_0x0115 };   // HST_INJECT_RANDOM_TX_COUNT
static struct macreg reginf_0x0116 = { REGTYPE_NORMAL, regdata_0x0116 };   // HST_TEST_MANUAL_OVERRIDE
static struct macreg reginf_0x0117 = { REGTYPE_NORMAL, regdata_0x0117 };   // HST_MAX_PC_EPC_LEN
static struct macreg reginf_0x0118 = { REGTYPE_NORMAL, regdata_0x0118 };   // HST_MAX_READ_LEN
static struct macreg reginf_0x0119 = { REGTYPE_RESERVED, regdata_0x0119 }; // RESERVED_0x0119
static struct macreg reginf_0x011A = { REGTYPE_RESERVED, regdata_0x011A }; // RESERVED_0x011A
static struct macreg reginf_0x011B = { REGTYPE_RESERVED, regdata_0x011B }; // RESERVED_0x011B
static struct macreg reginf_0x011C = { REGTYPE_RESERVED, regdata_0x011C }; // RESERVED_0x011C
static struct macreg reginf_0x011D = { REGTYPE_RESERVED, regdata_0x011D }; // RESERVED_0x011D
static struct macreg reginf_0x011E = { REGTYPE_RESERVED, regdata_0x011E }; // RESERVED_0x011E
static struct macreg reginf_0x011F = { REGTYPE_RESERVED, regdata_0x011F }; // RESERVED_0x011F
static struct macreg reginf_0x0120 = { REGTYPE_NORMAL, regdata_0x0120 };   // HST_FORMAT_OEM_CONFIGURATION
static struct macreg reginf_0x0121 = { REGTYPE_NORMAL, regdata_0x0121 };   // HST_FORMAT_OEM_KEY_CHECK
static struct macreg reginf_0x0122 = { REGTYPE_RESERVED, regdata_0x0122 }; // RESERVED_0x0122
static struct macreg reginf_0x0123 = { REGTYPE_NORMAL, regdata_0x0123 };   // HST_CALIBRATION_CONTROL
static struct macreg reginf_0x0124 = { REGTYPE_NORMAL, regdata_0x0124 };   // HST_CAL_PA_BIAS_CONFIG
static struct macreg reginf_0x0125 = { REGTYPE_NORMAL, regdata_0x0125 };   // HST_CAL_PA_BIAS_MEASUREMENT
static struct macreg reginf_0x0126 = { REGTYPE_NORMAL, regdata_0x0126 };   // HST_CAL_PA_BIAS_TARGET_CURRENT
static struct macreg reginf_0x0127 = { REGTYPE_NORMAL, regdata_0x0127 };   // HST_CAL_PA_BIAS_CURRENT_PER_LSB
static struct macreg reginf_0x0128 = { REGTYPE_NORMAL, regdata_0x0128 };   // HST_CAL_GROSSGAIN_CONFIG
static struct macreg reginf_0x0200 = { REGTYPE_NORMAL, regdata_0x0200 };   // HST_PWRMGMT
static struct macreg reginf_0x0201 = { REGTYPE_NORMAL, regdata_0x0201 };   // HST_CMNDIAGS
static struct macreg reginf_0x0202 = { REGTYPE_NORMAL, regdata_0x0202 };   // HST_TRACE
static struct macreg reginf_0x0203 = { REGTYPE_NORMAL, regdata_0x0203 };   // HST_FMSH_EXTENSIONS
static struct macreg reginf_0x0204 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0204 }; // HST_PWRMGMT_STATUS
static struct macreg reginf_0x0205 = { REGTYPE_NORMAL, regdata_0x0205 };   // HST_INVENTORY_PACKET_CONTROL
static struct macreg reginf_0x0300 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0300 }; // HST_REGULATORY_REGION
static struct macreg reginf_0x0301 = { REGTYPE_NORMAL, regdata_0x0301 };   // HST_PROTSCH_LBTCFG
static struct macreg reginf_0x0302 = { REGTYPE_RESERVED, regdata_0x0302 }; // RESERVED_0x0302
static struct macreg reginf_0x0303 = { REGTYPE_NORMAL, regdata_0x0303 };   // HST_PROTSCH_FTIME
static struct macreg reginf_0x0304 = { REGTYPE_RESERVED, regdata_0x0304 }; // RESERVED_0x0304
static struct macreg reginf_0x0305 = { REGTYPE_RESERVED, regdata_0x0305 }; // RESERVED_0x0305
static struct macreg reginf_0x0306 = { REGTYPE_NORMAL, regdata_0x0306 };   // HST_PROTSCH_TXTIME_ON
static struct macreg reginf_0x0307 = { REGTYPE_NORMAL, regdata_0x0307 };   // HST_PROTSCH_TXTIME_OFF
static struct macreg reginf_0x0308 = { REGTYPE_RESERVED, regdata_0x0308 }; // RESERVED_0x0308
static struct macreg reginf_0x0309 = { REGTYPE_RESERVED, regdata_0x0309 }; // RESERVED_0x0309
static struct macreg reginf_0x030A = { REGTYPE_NORMAL, regdata_0x030A };   // HST_PROTSCH_ADJCW
static struct macreg reginf_0x030B = { REGTYPE_RESERVED, regdata_0x030B }; // RESERVED_0x030B
static struct macreg reginf_0x030C = { REGTYPE_NORMAL, regdata_0x030C };   // HST_PROTSCH_TXTIME_ON_OVHD
static struct macreg reginf_0x030D = { REGTYPE_NORMAL, regdata_0x030D };   // HST_PROTSCH_TXTIME_OFF_OVHD
static struct macreg reginf_0x030E = { REGTYPE_NORMAL, regdata_0x030E };   // HST_PROTSCH_LBTRSSI
static struct macreg reginf_0x0400 = { REGTYPE_NORMAL, regdata_0x0400 };   // HST_MBP_ADDR
static struct macreg reginf_0x0401 = { REGTYPE_NORMAL, regdata_0x0401 };   // HST_MBP_DATA
static struct macreg reginf_0x0402 = { REGTYPE_NORMAL, regdata_0x0402 }; // RESERVED_0x0402
static struct macreg reginf_0x0403 = { REGTYPE_RESERVED, regdata_0x0403 }; // RESERVED_0x0403
static struct macreg reginf_0x0404 = { REGTYPE_RESERVED, regdata_0x0404 }; // RESERVED_0x0404
static struct macreg reginf_0x0405 = { REGTYPE_RESERVED, regdata_0x0405 }; // RESERVED_0x0405
static struct macreg reginf_0x0406 = { REGTYPE_RESERVED, regdata_0x0406 }; // RESERVED_0x0406
static struct macreg reginf_0x0407 = { REGTYPE_RESERVED, regdata_0x0407 }; // RESERVED_0x0407
static struct macreg reginf_0x0408 = { REGTYPE_NORMAL, regdata_0x0408 };   // HST_LPROF_SEL
static struct macreg reginf_0x0409 = { REGTYPE_NORMAL, regdata_0x0409 };   // HST_LPROF_ADDR
static struct macreg reginf_0x040A = { REGTYPE_NORMAL, regdata_0x040A };   // HST_LPROF_DATA
static struct macreg reginf_0x0500 = { REGTYPE_NORMAL, regdata_0x0500 };   // HST_OEM_ADDR
static struct macreg reginf_0x0501 = { REGTYPE_NORMAL, regdata_0x0501 };   // HST_OEM_DATA
static struct macreg reginf_0x0502 = { REGTYPE_NORMAL, regdata_0x0502 };   // HST_OEM_STRING_TYPE
static struct macreg reginf_0x0503 = { REGTYPE_NORMAL, regdata_0x0503 };   // HST_OEM_STRING_LENGTH
static struct macreg reginf_0x0504 = { REGTYPE_SELECTOR | (79   << SELECTOR_SIZE_SHIFT), regdata_0x0504 }; // HST_OEM_STRING_CHAR_SEL
static struct macreg reginf_0x0505 = { REGTYPE_BANKED   | (0x04 << SELECTOR_ADDRESS_SHIFT), regdata_0x0505 }; // HST_OEM_STRING_CHAR
static struct macreg reginf_0x0600 = { REGTYPE_NORMAL, regdata_0x0600 };   // HST_GPIO_INMSK
static struct macreg reginf_0x0601 = { REGTYPE_NORMAL, regdata_0x0601 };   // HST_GPIO_OUTMSK
static struct macreg reginf_0x0602 = { REGTYPE_NORMAL, regdata_0x0602 };   // HST_GPIO_OUTVAL
static struct macreg reginf_0x0603 = { REGTYPE_NORMAL, regdata_0x0603 };   // HST_GPIO_CFG
static struct macreg reginf_0x0700 = { REGTYPE_NORMAL, regdata_0x0700 };   // HST_ANT_CYCLES
static struct macreg reginf_0x0701 = { REGTYPE_SELECTOR | (16   << SELECTOR_SIZE_SHIFT), regdata_0x0701 }; // HST_ANT_DESC_SEL
static struct macreg reginf_0x0702 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0702 }; // HST_ANT_DESC_CFG
static struct macreg reginf_0x0703 = { REGTYPE_BANKED   | REG_READ_ONLY | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0703 }; // MAC_ANT_DESC_STAT
static struct macreg reginf_0x0704 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0704 }; // HST_ANT_DESC_PORTDEF
static struct macreg reginf_0x0705 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0705 }; // HST_ANT_DESC_DWELL
static struct macreg reginf_0x0706 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0706 }; // HST_ANT_DESC_RFPOWER
static struct macreg reginf_0x0707 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0707 }; // HST_ANT_DESC_INV_CNT
static struct macreg reginf_0x0800 = { REGTYPE_SELECTOR | (8    << SELECTOR_SIZE_SHIFT), regdata_0x0800 }; // HST_TAGMSK_DESC_SEL
static struct macreg reginf_0x0801 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0801 }; // HST_TAGMSK_DESC_CFG
static struct macreg reginf_0x0802 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0802 }; // HST_TAGMSK_BANK
static struct macreg reginf_0x0803 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0803 }; // HST_TAGMSK_PTR
static struct macreg reginf_0x0804 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0804 }; // HST_TAGMSK_LEN
static struct macreg reginf_0x0805 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0805 }; // HST_TAGMSK_0_3
static struct macreg reginf_0x0806 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0806 }; // HST_TAGMSK_4_7
static struct macreg reginf_0x0807 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0807 }; // HST_TAGMSK_8_11
static struct macreg reginf_0x0808 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0808 }; // HST_TAGMSK_12_15
static struct macreg reginf_0x0809 = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x0809 }; // HST_TAGMSK_16_19
static struct macreg reginf_0x080A = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x080A }; // HST_TAGMSK_20_23
static struct macreg reginf_0x080B = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x080B }; // HST_TAGMSK_24_27
static struct macreg reginf_0x080C = { REGTYPE_BANKED   | (0x00 << SELECTOR_ADDRESS_SHIFT), regdata_0x080C }; // HST_TAGMSK_28_31
static struct macreg reginf_0x0900 = { REGTYPE_NORMAL, regdata_0x0900 };   // HST_QUERY_CFG
static struct macreg reginf_0x0901 = { REGTYPE_NORMAL, regdata_0x0901 };   // HST_INV_CFG
static struct macreg reginf_0x0902 = { REGTYPE_SELECTOR | (4    << SELECTOR_SIZE_SHIFT), regdata_0x0902 }; // HST_INV_SEL
static struct macreg reginf_0x0903 = { REGTYPE_BANKED   | (0x02 << SELECTOR_ADDRESS_SHIFT), regdata_0x0903 }; // HST_INV_ALG_PARM_0
static struct macreg reginf_0x0904 = { REGTYPE_BANKED   | (0x02 << SELECTOR_ADDRESS_SHIFT), regdata_0x0904 }; // HST_INV_ALG_PARM_1
static struct macreg reginf_0x0905 = { REGTYPE_BANKED   | (0x02 << SELECTOR_ADDRESS_SHIFT), regdata_0x0905 }; // HST_INV_ALG_PARM_2
static struct macreg reginf_0x0906 = { REGTYPE_BANKED   | (0x02 << SELECTOR_ADDRESS_SHIFT), regdata_0x0906 }; // HST_INV_ALG_PARM_3
static struct macreg reginf_0x0907 = { REGTYPE_NORMAL, regdata_0x0907 };   // HST_INV_RSSI_FILTERING_CONFIG
static struct macreg reginf_0x0908 = { REGTYPE_NORMAL, regdata_0x0908 };   // HST_INV_RSSI_FILTERING_THRESHOLD
static struct macreg reginf_0x0909 = { REGTYPE_NORMAL, regdata_0x0909 };   // HST_INV_RSSI_FILTERING_COUNT
static struct macreg reginf_0x090A = { REGTYPE_RESERVED, regdata_0x090A }; // RESERVED_0x090A
static struct macreg reginf_0x090B = { REGTYPE_RESERVED, regdata_0x090B }; // RESERVED_0x090B
static struct macreg reginf_0x090C = { REGTYPE_RESERVED, regdata_0x090C }; // RESERVED_0x090C
static struct macreg reginf_0x090D = { REGTYPE_RESERVED, regdata_0x090D }; // RESERVED_0x090D
static struct macreg reginf_0x090E = { REGTYPE_RESERVED, regdata_0x090E }; // RESERVED_0x090E
static struct macreg reginf_0x090F = { REGTYPE_RESERVED, regdata_0x090F }; // RESERVED_0x090F
static struct macreg reginf_0x0910 = { REGTYPE_RESERVED, regdata_0x0910 }; // RESERVED_0x0910
static struct macreg reginf_0x0911 = { REGTYPE_NORMAL, regdata_0x0911 };   // HST_INV_EPC_MATCH_CFG
static struct macreg reginf_0x0912 = { REGTYPE_NORMAL, regdata_0x0912 };   // HST_INV_EPCDAT_0_3
static struct macreg reginf_0x0913 = { REGTYPE_NORMAL, regdata_0x0913 };   // HST_INV_EPCDAT_4_7
static struct macreg reginf_0x0914 = { REGTYPE_NORMAL, regdata_0x0914 };   // HST_INV_EPCDAT_8_11
static struct macreg reginf_0x0915 = { REGTYPE_NORMAL, regdata_0x0915 };   // HST_INV_EPCDAT_12_15
static struct macreg reginf_0x0916 = { REGTYPE_NORMAL, regdata_0x0916 };   // HST_INV_EPCDAT_16_19
static struct macreg reginf_0x0917 = { REGTYPE_NORMAL, regdata_0x0917 };   // HST_INV_EPCDAT_20_23
static struct macreg reginf_0x0918 = { REGTYPE_NORMAL, regdata_0x0918 };   // HST_INV_EPCDAT_24_27
static struct macreg reginf_0x0919 = { REGTYPE_NORMAL, regdata_0x0919 };   // HST_INV_EPCDAT_28_31
static struct macreg reginf_0x091A = { REGTYPE_NORMAL, regdata_0x091A };   // HST_INV_EPCDAT_32_35
static struct macreg reginf_0x091B = { REGTYPE_NORMAL, regdata_0x091B };   // HST_INV_EPCDAT_36_39
static struct macreg reginf_0x091C = { REGTYPE_NORMAL, regdata_0x091C };   // HST_INV_EPCDAT_40_43
static struct macreg reginf_0x091D = { REGTYPE_NORMAL, regdata_0x091D };   // HST_INV_EPCDAT_44_47
static struct macreg reginf_0x091E = { REGTYPE_NORMAL, regdata_0x091E };   // HST_INV_EPCDAT_48_51
static struct macreg reginf_0x091F = { REGTYPE_NORMAL, regdata_0x091F };   // HST_INV_EPCDAT_52_55
static struct macreg reginf_0x0920 = { REGTYPE_NORMAL, regdata_0x0920 };   // HST_INV_EPCDAT_56_59
static struct macreg reginf_0x0921 = { REGTYPE_NORMAL, regdata_0x0921 };   // HST_INV_EPCDAT_60_63
static struct macreg reginf_0x0922 = { REGTYPE_RESERVED, regdata_0x0922 }; // RESERVED_0x0922
static struct macreg reginf_0x0923 = { REGTYPE_RESERVED, regdata_0x0923 }; // RESERVED_0x0923
static struct macreg reginf_0x0924 = { REGTYPE_RESERVED, regdata_0x0924 }; // RESERVED_0x0924
static struct macreg reginf_0x0925 = { REGTYPE_RESERVED, regdata_0x0925 }; // RESERVED_0x0925
static struct macreg reginf_0x0926 = { REGTYPE_RESERVED, regdata_0x0926 }; // RESERVED_0x0926
static struct macreg reginf_0x0927 = { REGTYPE_RESERVED, regdata_0x0927 }; // RESERVED_0x0927
static struct macreg reginf_0x0928 = { REGTYPE_RESERVED, regdata_0x0928 }; // RESERVED_0x0928
static struct macreg reginf_0x0929 = { REGTYPE_RESERVED, regdata_0x0929 }; // RESERVED_0x0929
static struct macreg reginf_0x092A = { REGTYPE_RESERVED, regdata_0x092A }; // RESERVED_0x092A
static struct macreg reginf_0x092B = { REGTYPE_RESERVED, regdata_0x092B }; // RESERVED_0x092B
static struct macreg reginf_0x092C = { REGTYPE_RESERVED, regdata_0x092C }; // RESERVED_0x092C
static struct macreg reginf_0x092D = { REGTYPE_RESERVED, regdata_0x092D }; // RESERVED_0x092D
static struct macreg reginf_0x092E = { REGTYPE_RESERVED, regdata_0x092E }; // RESERVED_0x092E
static struct macreg reginf_0x092F = { REGTYPE_RESERVED, regdata_0x092F }; // RESERVED_0x092F
static struct macreg reginf_0x0930 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0930 }; // HST_INV_STATS_DURATION
static struct macreg reginf_0x0931 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0931 }; // HST_INV_STATS_QUERY
static struct macreg reginf_0x0932 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0932 }; // HST_INV_STATS_RN16RCV
static struct macreg reginf_0x0933 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0933 }; // HST_INV_STATS_RN16TO
static struct macreg reginf_0x0934 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0934 }; // HST_INV_STATS_EPCTO
static struct macreg reginf_0x0935 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0935 }; // HST_INV_STATS_TAGREADS
static struct macreg reginf_0x0936 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0936 }; // HST_INV_STATS_EPCCRC
static struct macreg reginf_0x0937 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0937 }; // HST_LBT_STATS_INTF_DURATION
static struct macreg reginf_0x0938 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0938 }; // HST_LBT_STATS_INTF_COUNT
static struct macreg reginf_0x0A00 = { REGTYPE_RESERVED, regdata_0x0A00 }; // RESERVED_0x0A00
static struct macreg reginf_0x0A01 = { REGTYPE_NORMAL, regdata_0x0A01 };   // HST_TAGACC_DESC_CFG
static struct macreg reginf_0x0A02 = { REGTYPE_NORMAL, regdata_0x0A02 };   // HST_TAGACC_BANK
static struct macreg reginf_0x0A03 = { REGTYPE_NORMAL, regdata_0x0A03 };   // HST_TAGACC_PTR
static struct macreg reginf_0x0A04 = { REGTYPE_NORMAL, regdata_0x0A04 };   // HST_TAGACC_CNT
static struct macreg reginf_0x0A05 = { REGTYPE_NORMAL, regdata_0x0A05 };   // HST_TAGACC_LOCKCFG
static struct macreg reginf_0x0A06 = { REGTYPE_NORMAL   | REG_WRITE_ONLY, regdata_0x0A06 }; // HST_TAGACC_ACCPWD
static struct macreg reginf_0x0A07 = { REGTYPE_NORMAL   | REG_WRITE_ONLY, regdata_0x0A07 }; // HST_TAGACC_KILLPWD
static struct macreg reginf_0x0A08 = { REGTYPE_SELECTOR | (16    << SELECTOR_SIZE_SHIFT), regdata_0x0A08 }; // HST_TAGWRDAT_SEL
static struct macreg reginf_0x0A09 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A09 }; // HST_TAGWRDAT_0
static struct macreg reginf_0x0A0A = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0A }; // HST_TAGWRDAT_1
static struct macreg reginf_0x0A0B = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0B }; // HST_TAGWRDAT_2
static struct macreg reginf_0x0A0C = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0C }; // HST_TAGWRDAT_3
static struct macreg reginf_0x0A0D = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0D }; // HST_TAGWRDAT_4
static struct macreg reginf_0x0A0E = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0E }; // HST_TAGWRDAT_5
static struct macreg reginf_0x0A0F = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A0F }; // HST_TAGWRDAT_6
static struct macreg reginf_0x0A10 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A10 }; // HST_TAGWRDAT_7
static struct macreg reginf_0x0A11 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A11 }; // HST_TAGWRDAT_8
static struct macreg reginf_0x0A12 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A12 }; // HST_TAGWRDAT_9
static struct macreg reginf_0x0A13 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A13 }; // HST_TAGWRDAT_10
static struct macreg reginf_0x0A14 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A14 }; // HST_TAGWRDAT_11
static struct macreg reginf_0x0A15 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A15 }; // HST_TAGWRDAT_12
static struct macreg reginf_0x0A16 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A16 }; // HST_TAGWRDAT_13
static struct macreg reginf_0x0A17 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A17 }; // HST_TAGWRDAT_14
static struct macreg reginf_0x0A18 = { REGTYPE_BANKED   | (0x08 << SELECTOR_ADDRESS_SHIFT), regdata_0x0A18 }; // HST_TAGWRDAT_15
static struct macreg reginf_0x0A19 = { REGTYPE_NORMAL, regdata_0x0A19 };   // HST_TAGQTDAT
static struct macreg reginf_0x0A1A = { REGTYPE_NORMAL, regdata_0x0A1A };   // HST_TAGMEASOPT
static struct macreg reginf_0x0A1B = { REGTYPE_NORMAL, regdata_0x0A1B };   // HST_TAGTLOGOPT_0
static struct macreg reginf_0x0A1C = { REGTYPE_NORMAL, regdata_0x0A1C };   // HST_TAGTLOGOPT_1
static struct macreg reginf_0x0A1D = { REGTYPE_NORMAL, regdata_0x0A1D };   // HST_TAGTLOGOPT_2
static struct macreg reginf_0x0A1E = { REGTYPE_NORMAL, regdata_0x0A1E };   // HST_TAGTLOGOPT_3
static struct macreg reginf_0x0B00 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B00 }; // MAC_RFTC_PAPWRLEV
static struct macreg reginf_0x0B01 = { REGTYPE_NORMAL, regdata_0x0B01 };   // HST_RFTC_PAPWRCTL_PGAIN
static struct macreg reginf_0x0B02 = { REGTYPE_NORMAL, regdata_0x0B02 };   // HST_RFTC_PAPWRCTL_IGAIN
static struct macreg reginf_0x0B03 = { REGTYPE_NORMAL, regdata_0x0B03 }; // RESERVED_0x0B03
static struct macreg reginf_0x0B04 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B04 }; // MAC_RFTC_REVPWRLEV
static struct macreg reginf_0x0B05 = { REGTYPE_NORMAL, regdata_0x0B05 };   // HST_RFTC_REVPWRTHRSH
static struct macreg reginf_0x0B06 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B06 }; // MAC_RFTC_AMBIENTTEMP
static struct macreg reginf_0x0B07 = { REGTYPE_NORMAL, regdata_0x0B07 };   // HST_RFTC_AMBIENTTEMPTHRSH
static struct macreg reginf_0x0B08 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B08 }; // MAC_RFTC_XCVRTEMP
static struct macreg reginf_0x0B09 = { REGTYPE_NORMAL, regdata_0x0B09 };   // HST_RFTC_XCVRTEMPTHRESH
static struct macreg reginf_0x0B0A = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B0A }; // MAC_RFTC_PATEMP
static struct macreg reginf_0x0B0B = { REGTYPE_NORMAL, regdata_0x0B0B };   // HST_RFTC_PATEMPTHRSH
static struct macreg reginf_0x0B0C = { REGTYPE_RESERVED, regdata_0x0B0C }; // RESERVED_0x0B0C
static struct macreg reginf_0x0B0D = { REGTYPE_NORMAL, regdata_0x0B0D };   // HST_RFTC_PAPWRCTL_AIWDELAY
static struct macreg reginf_0x0B0E = { REGTYPE_NORMAL, regdata_0x0B0E };   // MAC_RFTC_PAPWRCTL_STAT0
static struct macreg reginf_0x0B0F = { REGTYPE_NORMAL, regdata_0x0B0F };   // MAC_RFTC_PAPWRCTL_STAT1
static struct macreg reginf_0x0B10 = { REGTYPE_NORMAL, regdata_0x0B10 };   // MAC_RFTC_PAPWRCTL_STAT2
static struct macreg reginf_0x0B11 = { REGTYPE_NORMAL, regdata_0x0B11 };   // MAC_RFTC_PAPWRCTL_STAT3
static struct macreg reginf_0x0B12 = { REGTYPE_NORMAL, regdata_0x0B12 };   // HST_RFTC_ANTSENSRESTHRSH
static struct macreg reginf_0x0B13 = { REGTYPE_NORMAL, regdata_0x0B13 };   // HST_RFTC_IFLNAAGCRANGE
static struct macreg reginf_0x0B14 = { REGTYPE_NORMAL, regdata_0x0B14 };   // MAC_RFTC_LAST_ANARXGAINNORM
static struct macreg reginf_0x0B15 = { REGTYPE_NORMAL, regdata_0x0B15 };   // HST_RFTC_OPENLOOPPWRCTRL
static struct macreg reginf_0x0B16 = { REGTYPE_NORMAL, regdata_0x0B16 };   // HST_RFTC_SIR_CFG
static struct macreg reginf_0x0B17 = { REGTYPE_RESERVED, regdata_0x0B17 }; // RESERVED_0x0B17
static struct macreg reginf_0x0B18 = { REGTYPE_RESERVED, regdata_0x0B18 }; // RESERVED_0x0B18
static struct macreg reginf_0x0B19 = { REGTYPE_RESERVED, regdata_0x0B19 }; // RESERVED_0x0B19
static struct macreg reginf_0x0B1A = { REGTYPE_NORMAL, regdata_0x0B1A };   // HST_RFTC_DC_OFFSET_COEFF
static struct macreg reginf_0x0B1B = { REGTYPE_NORMAL, regdata_0x0B1B };   // HST_RFTC_CAL_PA_BIAS_DAC
static struct macreg reginf_0x0B1C = { REGTYPE_NORMAL, regdata_0x0B1C }; // HST_RFTC_ANT_STA_CHK
static struct macreg reginf_0x0B1D = { REGTYPE_RESERVED, regdata_0x0B1D }; // RESERVED_0x0B1D
static struct macreg reginf_0x0B1E = { REGTYPE_RESERVED, regdata_0x0B1E }; // RESERVED_0x0B1E
static struct macreg reginf_0x0B1F = { REGTYPE_RESERVED, regdata_0x0B1F }; // RESERVED_0x0B1F
static struct macreg reginf_0x0B20 = { REGTYPE_RESERVED, regdata_0x0B20 }; // RESERVED_0x0B20
static struct macreg reginf_0x0B21 = { REGTYPE_RESERVED, regdata_0x0B21 }; // RESERVED_0x0B21
static struct macreg reginf_0x0B22 = { REGTYPE_RESERVED, regdata_0x0B22 }; // RESERVED_0x0B22
static struct macreg reginf_0x0B23 = { REGTYPE_RESERVED, regdata_0x0B23 }; // RESERVED_0x0B23
static struct macreg reginf_0x0B24 = { REGTYPE_RESERVED, regdata_0x0B24 }; // RESERVED_0x0B24
static struct macreg reginf_0x0B25 = { REGTYPE_RESERVED, regdata_0x0B25 }; // RESERVED_0x0B25
static struct macreg reginf_0x0B26 = { REGTYPE_RESERVED, regdata_0x0B26 }; // RESERVED_0x0B26
static struct macreg reginf_0x0B27 = { REGTYPE_RESERVED, regdata_0x0B27 }; // RESERVED_0x0B27
static struct macreg reginf_0x0B28 = { REGTYPE_RESERVED, regdata_0x0B28 }; // RESERVED_0x0B28
static struct macreg reginf_0x0B29 = { REGTYPE_NORMAL, regdata_0x0B29 };   // HST_RFTC_CAL_RFFWDPWR_A2
static struct macreg reginf_0x0B2A = { REGTYPE_NORMAL, regdata_0x0B2A };   // HST_RFTC_CAL_RFFWDPWR_A1
static struct macreg reginf_0x0B2B = { REGTYPE_NORMAL, regdata_0x0B2B };   // HST_RFTC_CAL_RFFWDPWR_A0
static struct macreg reginf_0x0B2C = { REGTYPE_NORMAL, regdata_0x0B2C };   // HST_RFTC_FWDPWRTHRSH
static struct macreg reginf_0x0B2D = { REGTYPE_RESERVED, regdata_0x0B2D }; // RESERVED_0x0B2D
static struct macreg reginf_0x0B2E = { REGTYPE_RESERVED, regdata_0x0B2E }; // RESERVED_0x0B2E
static struct macreg reginf_0x0B2F = { REGTYPE_RESERVED, regdata_0x0B2F }; // RESERVED_0x0B2F
static struct macreg reginf_0x0B30 = { REGTYPE_RESERVED, regdata_0x0B30 }; // RESERVED_0x0B30
static struct macreg reginf_0x0B31 = { REGTYPE_RESERVED, regdata_0x0B31 }; // RESERVED_0x0B31
static struct macreg reginf_0x0B32 = { REGTYPE_RESERVED, regdata_0x0B32 }; // RESERVED_0x0B32
static struct macreg reginf_0x0B33 = { REGTYPE_RESERVED, regdata_0x0B33 }; // RESERVED_0x0B33
static struct macreg reginf_0x0B34 = { REGTYPE_RESERVED, regdata_0x0B34 }; // RESERVED_0x0B34
static struct macreg reginf_0x0B35 = { REGTYPE_RESERVED, regdata_0x0B35 }; // RESERVED_0x0B35
static struct macreg reginf_0x0B36 = { REGTYPE_RESERVED, regdata_0x0B36 }; // RESERVED_0x0B36
static struct macreg reginf_0x0B37 = { REGTYPE_RESERVED, regdata_0x0B37 }; // RESERVED_0x0B37
static struct macreg reginf_0x0B38 = { REGTYPE_RESERVED, regdata_0x0B38 }; // RESERVED_0x0B38
static struct macreg reginf_0x0B39 = { REGTYPE_RESERVED, regdata_0x0B39 }; // RESERVED_0x0B39
static struct macreg reginf_0x0B3A = { REGTYPE_RESERVED, regdata_0x0B3A }; // RESERVED_0x0B3A
static struct macreg reginf_0x0B3B = { REGTYPE_RESERVED, regdata_0x0B3B }; // RESERVED_0x0B3B
static struct macreg reginf_0x0B3C = { REGTYPE_RESERVED, regdata_0x0B3C }; // RESERVED_0x0B3C
static struct macreg reginf_0x0B3D = { REGTYPE_RESERVED, regdata_0x0B3D }; // RESERVED_0x0B3D
static struct macreg reginf_0x0B3E = { REGTYPE_RESERVED, regdata_0x0B3E }; // RESERVED_0x0B3E
static struct macreg reginf_0x0B3F = { REGTYPE_RESERVED, regdata_0x0B3F }; // RESERVED_0x0B3F
static struct macreg reginf_0x0B40 = { REGTYPE_NORMAL, regdata_0x0B40 };   // HST_RFTC_FRQHOPMODE
static struct macreg reginf_0x0B41 = { REGTYPE_NORMAL, regdata_0x0B41 };   // HST_RFTC_FRQHOPENTRYCNT
static struct macreg reginf_0x0B42 = { REGTYPE_NORMAL, regdata_0x0B42 };   // HST_RFTC_FRQHOPTABLEINDEX
static struct macreg reginf_0x0B43 = { REGTYPE_NORMAL, regdata_0x0B43 };   // MAC_RFTC_HOPCNT
static struct macreg reginf_0x0B44 = { REGTYPE_NORMAL, regdata_0x0B44 };   // HST_RFTC_MINHOPDUR
static struct macreg reginf_0x0B45 = { REGTYPE_NORMAL, regdata_0x0B45 };   // HST_RFTC_MAXHOPDUR
static struct macreg reginf_0x0B46 = { REGTYPE_NORMAL, regdata_0x0B46 };   // HST_RFTC_FRQHOPRANDSEED
static struct macreg reginf_0x0B47 = { REGTYPE_NORMAL, regdata_0x0B47 };   // MAC_RFTC_FRQHOPSHFTREGVAL
static struct macreg reginf_0x0B48 = { REGTYPE_NORMAL, regdata_0x0B48 };   // MAC_RFTC_FRQHOPRANDNUMCNT
static struct macreg reginf_0x0B49 = { REGTYPE_NORMAL, regdata_0x0B49 };   // HST_RFTC_FRQCHINDEX
static struct macreg reginf_0x0B4A = { REGTYPE_NORMAL, regdata_0x0B4A };   // HST_RFTC_PLLLOCKTIMEOUT
static struct macreg reginf_0x0B4B = { REGTYPE_RESERVED, regdata_0x0B4B }; // RESERVED_0x0B4B
static struct macreg reginf_0x0B4C = { REGTYPE_RESERVED, regdata_0x0B4C }; // RESERVED_0x0B4C
static struct macreg reginf_0x0B4D = { REGTYPE_RESERVED, regdata_0x0B4D }; // RESERVED_0x0B4D
static struct macreg reginf_0x0B4E = { REGTYPE_NORMAL, regdata_0x0B4E };   // HST_RFTC_BERREADDELAY
static struct macreg reginf_0x0B4F = { REGTYPE_RESERVED, regdata_0x0B4F }; // RESERVED_0x0B4F
static struct macreg reginf_0x0B50 = { REGTYPE_NORMAL, regdata_0x0B50 };   // MAC_RFTC_FWDRFPWRRAWADC
static struct macreg reginf_0x0B51 = { REGTYPE_NORMAL, regdata_0x0B51 };   // MAC_RFTC_REVRFPWRRAWADC
static struct macreg reginf_0x0B52 = { REGTYPE_NORMAL, regdata_0x0B52 };   // MAC_RFTC_ANTSENSERAWADC
static struct macreg reginf_0x0B53 = { REGTYPE_NORMAL, regdata_0x0B53 };   // MAC_RFTC_AMBTEMPRAWADC
static struct macreg reginf_0x0B54 = { REGTYPE_NORMAL, regdata_0x0B54 };   // MAC_RFTC_PATEMPRAWADC
static struct macreg reginf_0x0B55 = { REGTYPE_NORMAL, regdata_0x0B55 };   // MAC_RFTC_XCVRTEMPRAWADC
static struct macreg reginf_0x0B56 = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B56 }; // MAC_RFTC_PACURRENT
static struct macreg reginf_0x0B57 = { REGTYPE_NORMAL, regdata_0x0B57 };   // MAC_RFTC_PACURRENTADC
static struct macreg reginf_0x0B58 = { REGTYPE_RESERVED, regdata_0x0B58 }; // RESERVED_0x0B58
static struct macreg reginf_0x0B59 = { REGTYPE_RESERVED, regdata_0x0B59 }; // RESERVED_0x0B59
static struct macreg reginf_0x0B5A = { REGTYPE_RESERVED, regdata_0x0B5A }; // RESERVED_0x0B5A
static struct macreg reginf_0x0B5B = { REGTYPE_RESERVED, regdata_0x0B5B }; // RESERVED_0x0B5B
static struct macreg reginf_0x0B5C = { REGTYPE_RESERVED, regdata_0x0B5C }; // RESERVED_0x0B5C
static struct macreg reginf_0x0B5D = { REGTYPE_RESERVED, regdata_0x0B5D }; // RESERVED_0x0B5D
static struct macreg reginf_0x0B5E = { REGTYPE_RESERVED, regdata_0x0B5E }; // RESERVED_0x0B5E
static struct macreg reginf_0x0B5F = { REGTYPE_NORMAL   | REG_READ_ONLY, regdata_0x0B5F }; // HST_RFTC_ACTIVE_PROFILE
static struct macreg reginf_0x0B60 = { REGTYPE_NORMAL, regdata_0x0B60 };   // HST_RFTC_CURRENT_PROFILE
static struct macreg reginf_0x0B61 = { REGTYPE_SELECTOR | (RFTC_NUM_DEFAULT_PROFILES   << SELECTOR_SIZE_SHIFT), regdata_0x0B61 }; // HST_RFTC_PROF_SEL
static struct macreg reginf_0x0B62 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B62 }; // MAC_RFTC_PROF_CFG
static struct macreg reginf_0x0B63 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B63 }; // MAC_RFTC_PROF_ID_HIGH
static struct macreg reginf_0x0B64 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B64 }; // MAC_RFTC_PROF_ID_LOW
static struct macreg reginf_0x0B65 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B65 }; // MAC_RFTC_PROF_IDVER
static struct macreg reginf_0x0B66 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B66 }; // MAC_RFTC_PROF_PROTOCOL
static struct macreg reginf_0x0B67 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B67 }; // MAC_RFTC_PROF_R2TMODTYPE
static struct macreg reginf_0x0B68 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B68 }; // MAC_RFTC_PROF_TARI
static struct macreg reginf_0x0B69 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B69 }; // MAC_RFTC_PROF_X
static struct macreg reginf_0x0B6A = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6A }; // MAC_RFTC_PROF_PW
static struct macreg reginf_0x0B6B = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6B }; // MAC_RFTC_PROF_RTCAL
static struct macreg reginf_0x0B6C = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6C }; // MAC_RFTC_PROF_TRCAL
static struct macreg reginf_0x0B6D = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6D }; // MAC_RFTC_PROF_DIVIDERATIO
static struct macreg reginf_0x0B6E = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6E }; // MAC_RFTC_PROF_MILLERNUM
static struct macreg reginf_0x0B6F = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B6F }; // MAC_RFTC_PROF_T2RLINKFREQ
static struct macreg reginf_0x0B70 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B70 }; // MAC_RFTC_PROF_VART2DELAY
static struct macreg reginf_0x0B71 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B71 }; // MAC_RFTC_PROF_RXDELAY
static struct macreg reginf_0x0B72 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B72 }; // MAC_RFTC_PROF_MINTOTT2DELAY
static struct macreg reginf_0x0B73 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B73 }; // MAC_RFTC_PROF_TXPROPDELAY
static struct macreg reginf_0x0B74 = { REGTYPE_BANKED   | (0x61 << SELECTOR_ADDRESS_SHIFT), regdata_0x0B74 }; // MAC_RFTC_PROF_RSSIAVECFG
static struct macreg reginf_0x0B75 = { REGTYPE_RESERVED, regdata_0x0B75 }; // RESERVED_0x0B75
static struct macreg reginf_0x0B76 = { REGTYPE_RESERVED, regdata_0x0B76 }; // RESERVED_0x0B76
static struct macreg reginf_0x0B77 = { REGTYPE_RESERVED, regdata_0x0B77 }; // RESERVED_0x0B77
static struct macreg reginf_0x0B78 = { REGTYPE_RESERVED, regdata_0x0B78 }; // RESERVED_0x0B78
static struct macreg reginf_0x0B79 = { REGTYPE_RESERVED, regdata_0x0B79 }; // RESERVED_0x0B79
static struct macreg reginf_0x0B7A = { REGTYPE_RESERVED, regdata_0x0B7A }; // RESERVED_0x0B7A
static struct macreg reginf_0x0B7B = { REGTYPE_RESERVED, regdata_0x0B7B }; // RESERVED_0x0B7B
static struct macreg reginf_0x0B7C = { REGTYPE_RESERVED, regdata_0x0B7C }; // RESERVED_0x0B7C
static struct macreg reginf_0x0B7D = { REGTYPE_RESERVED, regdata_0x0B7D }; // RESERVED_0x0B7D
static struct macreg reginf_0x0B7E = { REGTYPE_RESERVED, regdata_0x0B7E }; // RESERVED_0x0B7E
static struct macreg reginf_0x0B7F = { REGTYPE_RESERVED, regdata_0x0B7F }; // RESERVED_0x0B7F
static struct macreg reginf_0x0B80 = { REGTYPE_NORMAL, regdata_0x0B80 };   // HST_RFTC_CAL_RFREVPWR_A2
static struct macreg reginf_0x0B81 = { REGTYPE_NORMAL, regdata_0x0B81 };   // HST_RFTC_CAL_RFREVPWR_A1
static struct macreg reginf_0x0B82 = { REGTYPE_NORMAL, regdata_0x0B82 };   // HST_RFTC_CAL_RFREVPWR_A0
static struct macreg reginf_0x0B83 = { REGTYPE_NORMAL, regdata_0x0B83 };   // HST_RFTC_CAL_AMBIENT_TEMP_A2
static struct macreg reginf_0x0B84 = { REGTYPE_NORMAL, regdata_0x0B84 };   // HST_RFTC_CAL_AMBIENT_TEMP_A1
static struct macreg reginf_0x0B85 = { REGTYPE_NORMAL, regdata_0x0B85 };   // HST_RFTC_CAL_AMBIENT_TEMP_A0
static struct macreg reginf_0x0B86 = { REGTYPE_NORMAL, regdata_0x0B86 };   // HST_RFTC_CAL_XCVR_TEMP_A2
static struct macreg reginf_0x0B87 = { REGTYPE_NORMAL, regdata_0x0B87 };   // HST_RFTC_CAL_XCVR_TEMP_A1
static struct macreg reginf_0x0B88 = { REGTYPE_NORMAL, regdata_0x0B88 };   // HST_RFTC_CAL_XCVR_TEMP_A0
static struct macreg reginf_0x0B89 = { REGTYPE_NORMAL, regdata_0x0B89 };   // HST_RFTC_CAL_ANT_SENSE_A2
static struct macreg reginf_0x0B8A = { REGTYPE_NORMAL, regdata_0x0B8A };   // HST_RFTC_CAL_ANT_SENSE_A1
static struct macreg reginf_0x0B8B = { REGTYPE_NORMAL, regdata_0x0B8B };   // HST_RFTC_CAL_ANT_SENSE_A0
static struct macreg reginf_0x0B8C = { REGTYPE_NORMAL, regdata_0x0B8C };   // HST_RFTC_SIR_EXTERNALLOTHRSH
static struct macreg reginf_0x0B8D = { REGTYPE_NORMAL, regdata_0x0B8D };   // HST_RFTC_PA_CURRENT_TRIM
static struct macreg reginf_0x0B8E = { REGTYPE_NORMAL, regdata_0x0B8E };   // HST_RFTC_CAL_PA_TEMP_A2
static struct macreg reginf_0x0B8F = { REGTYPE_NORMAL, regdata_0x0B8F };   // HST_RFTC_CAL_PA_TEMP_A1
static struct macreg reginf_0x0B90 = { REGTYPE_NORMAL, regdata_0x0B90 };   // HST_RFTC_CAL_PA_TEMP_A0
static struct macreg reginf_0x0B91 = { REGTYPE_NORMAL, regdata_0x0B91 };   // HST_RFTC_CAL_PA_CURRENT_A2
static struct macreg reginf_0x0B92 = { REGTYPE_NORMAL, regdata_0x0B92 };   // HST_RFTC_CAL_PA_CURRENT_A1
static struct macreg reginf_0x0B93 = { REGTYPE_NORMAL, regdata_0x0B93 };   // HST_RFTC_CAL_PA_CURRENT_A0
static struct macreg reginf_0x0B94 = { REGTYPE_NORMAL, regdata_0x0B94 };   // HST_RFTC_CAL_EPC_RSSI
static struct macreg reginf_0x0C00 = { REGTYPE_RESERVED, regdata_0x0C00 }; // RESERVED_0x0C00
static struct macreg reginf_0x0C01 = { REGTYPE_SELECTOR | (50   << SELECTOR_SIZE_SHIFT), regdata_0x0C01 }; // HST_RFTC_FRQCH_SEL
static struct macreg reginf_0x0C02 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0C02 }; // HST_RFTC_FRQCH_CFG
static struct macreg reginf_0x0C03 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0C03 }; // HST_RFTC_FRQCH_DESC_PLLDIVMULT
static struct macreg reginf_0x0C04 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0C04 }; // HST_RFTC_FRQCH_DESC_PLLDACCTL
static struct macreg reginf_0x0C05 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0C05 }; // MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT0
static struct macreg reginf_0x0C06 = { REGTYPE_BANKED   | (0x01 << SELECTOR_ADDRESS_SHIFT), regdata_0x0C06 }; // MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1
static struct macreg reginf_0x0C07 = { REGTYPE_RESERVED, regdata_0x0C07 }; // RESERVED_0x0C07
static struct macreg reginf_0x0C08 = { REGTYPE_NORMAL, regdata_0x0C08 };   // HST_RFTC_FRQCH_CMDSTART
static struct macreg reginf_0x0C09 = { REGTYPE_NORMAL, regdata_0x0C09 };   // HST_RFTC_PLL_LAST_LOCK_FREQ
static struct macreg reginf_0x0F00 = { REGTYPE_NORMAL, regdata_0x0F00 };   // RESERVED_CUSTOMER
static struct macreg reginf_0xF000 = { REGTYPE_NORMAL, regdata_0xF000 };   // HST_CMD

/* Block Data
   Array of pointers to reginfo for each block */

static struct macreg* regblock_0x00[0x14] = {  &reginf_0x0000, &reginf_0x0001, &reginf_0x0002, &reginf_0x0003, &reginf_0x0004, &reginf_0x0005, &reginf_0x0006, &reginf_0x0007, &reginf_0x0008, &reginf_0x0009, &reginf_0x000A, &reginf_0x000B, &reginf_0x000C, &reginf_0x000D, &reginf_0x000E, &reginf_0x000F, &reginf_0x0010, &reginf_0x0011, &reginf_0x0012, &reginf_0x0013 }; // General Block
static struct macreg* regblock_0x01[0x29] = {  &reginf_0x0100, &reginf_0x0101, &reginf_0x0102, &reginf_0x0103, &reginf_0x0104, &reginf_0x0105, &reginf_0x0106, &reginf_0x0107, &reginf_0x0108, &reginf_0x0109, &reginf_0x010A, &reginf_0x010B, &reginf_0x010C, &reginf_0x010D, &reginf_0x010E, &reginf_0x010F, &reginf_0x0110, &reginf_0x0111, &reginf_0x0112, &reginf_0x0113, &reginf_0x0114, &reginf_0x0115, &reginf_0x0116, &reginf_0x0117, &reginf_0x0118, &reginf_0x0119, &reginf_0x011A, &reginf_0x011B, &reginf_0x011C, &reginf_0x011D, &reginf_0x011E, &reginf_0x011F, &reginf_0x0120, &reginf_0x0121, &reginf_0x0122, &reginf_0x0123, &reginf_0x0124, &reginf_0x0125, &reginf_0x0126, &reginf_0x0127, &reginf_0x0128 }; // Test Block
static struct macreg* regblock_0x02[0x06] = {  &reginf_0x0200, &reginf_0x0201, &reginf_0x0202, &reginf_0x0203, &reginf_0x0204, &reginf_0x0205 }; // Platform Control Block
static struct macreg* regblock_0x03[0x0F] = {  &reginf_0x0300, &reginf_0x0301, &reginf_0x0302, &reginf_0x0303, &reginf_0x0304, &reginf_0x0305, &reginf_0x0306, &reginf_0x0307, &reginf_0x0308, &reginf_0x0309, &reginf_0x030A, &reginf_0x030B, &reginf_0x030C, &reginf_0x030D, &reginf_0x030E }; // Protocol Scheduler Block
static struct macreg* regblock_0x04[0x0B] = {  &reginf_0x0400, &reginf_0x0401, &reginf_0x0402, &reginf_0x0403, &reginf_0x0404, &reginf_0x0405, &reginf_0x0406, &reginf_0x0407, &reginf_0x0408, &reginf_0x0409, &reginf_0x040A }; // MAC Bypass Block
static struct macreg* regblock_0x05[0x06] = {  &reginf_0x0500, &reginf_0x0501, &reginf_0x0502, &reginf_0x0503, &reginf_0x0504, &reginf_0x0505 }; // OEM Config Block
static struct macreg* regblock_0x06[0x04] = {  &reginf_0x0600, &reginf_0x0601, &reginf_0x0602, &reginf_0x0603 }; // GPIO Block
static struct macreg* regblock_0x07[0x08] = {  &reginf_0x0700, &reginf_0x0701, &reginf_0x0702, &reginf_0x0703, &reginf_0x0704, &reginf_0x0705, &reginf_0x0706, &reginf_0x0707 }; // Antenna Block
static struct macreg* regblock_0x08[0x0D] = {  &reginf_0x0800, &reginf_0x0801, &reginf_0x0802, &reginf_0x0803, &reginf_0x0804, &reginf_0x0805, &reginf_0x0806, &reginf_0x0807, &reginf_0x0808, &reginf_0x0809, &reginf_0x080A, &reginf_0x080B, &reginf_0x080C }; // Tag Select Block
static struct macreg* regblock_0x09[0x39] = {  &reginf_0x0900, &reginf_0x0901, &reginf_0x0902, &reginf_0x0903, &reginf_0x0904, &reginf_0x0905, &reginf_0x0906, &reginf_0x0907, &reginf_0x0908, &reginf_0x0909, &reginf_0x090A, &reginf_0x090B, &reginf_0x090C, &reginf_0x090D, &reginf_0x090E, &reginf_0x090F, &reginf_0x0910, &reginf_0x0911, &reginf_0x0912, &reginf_0x0913, &reginf_0x0914, &reginf_0x0915, &reginf_0x0916, &reginf_0x0917, &reginf_0x0918, &reginf_0x0919, &reginf_0x091A, &reginf_0x091B, &reginf_0x091C, &reginf_0x091D, &reginf_0x091E, &reginf_0x091F, &reginf_0x0920, &reginf_0x0921, &reginf_0x0922, &reginf_0x0923, &reginf_0x0924, &reginf_0x0925, &reginf_0x0926, &reginf_0x0927, &reginf_0x0928, &reginf_0x0929, &reginf_0x092A, &reginf_0x092B, &reginf_0x092C, &reginf_0x092D, &reginf_0x092E, &reginf_0x092F, &reginf_0x0930, &reginf_0x0931, &reginf_0x0932, &reginf_0x0933, &reginf_0x0934, &reginf_0x0935, &reginf_0x0936, &reginf_0x0937, &reginf_0x0938 }; // Inventory Block
static struct macreg* regblock_0x0A[0x1F] = {  &reginf_0x0A00, &reginf_0x0A01, &reginf_0x0A02, &reginf_0x0A03, &reginf_0x0A04, &reginf_0x0A05, &reginf_0x0A06, &reginf_0x0A07, &reginf_0x0A08, &reginf_0x0A09, &reginf_0x0A0A, &reginf_0x0A0B, &reginf_0x0A0C, &reginf_0x0A0D, &reginf_0x0A0E, &reginf_0x0A0F, &reginf_0x0A10, &reginf_0x0A11, &reginf_0x0A12, &reginf_0x0A13, &reginf_0x0A14, &reginf_0x0A15, &reginf_0x0A16, &reginf_0x0A17, &reginf_0x0A18, &reginf_0x0A19, &reginf_0x0A1A, &reginf_0x0A1B, &reginf_0x0A1C, &reginf_0x0A1D, &reginf_0x0A1E }; // Tag Access Block
static struct macreg* regblock_0x0B[0x95] = {  &reginf_0x0B00, &reginf_0x0B01, &reginf_0x0B02, &reginf_0x0B03, &reginf_0x0B04, &reginf_0x0B05, &reginf_0x0B06, &reginf_0x0B07, &reginf_0x0B08, &reginf_0x0B09, &reginf_0x0B0A, &reginf_0x0B0B, &reginf_0x0B0C, &reginf_0x0B0D, &reginf_0x0B0E, &reginf_0x0B0F, &reginf_0x0B10, &reginf_0x0B11, &reginf_0x0B12, &reginf_0x0B13, &reginf_0x0B14, &reginf_0x0B15, &reginf_0x0B16, &reginf_0x0B17, &reginf_0x0B18, &reginf_0x0B19, &reginf_0x0B1A, &reginf_0x0B1B, &reginf_0x0B1C, &reginf_0x0B1D, &reginf_0x0B1E, &reginf_0x0B1F, &reginf_0x0B20, &reginf_0x0B21, &reginf_0x0B22, &reginf_0x0B23, &reginf_0x0B24, &reginf_0x0B25, &reginf_0x0B26, &reginf_0x0B27, &reginf_0x0B28, &reginf_0x0B29, &reginf_0x0B2A, &reginf_0x0B2B, &reginf_0x0B2C, &reginf_0x0B2D, &reginf_0x0B2E, &reginf_0x0B2F, &reginf_0x0B30, &reginf_0x0B31, &reginf_0x0B32, &reginf_0x0B33, &reginf_0x0B34, &reginf_0x0B35, &reginf_0x0B36, &reginf_0x0B37, &reginf_0x0B38, &reginf_0x0B39, &reginf_0x0B3A, &reginf_0x0B3B, &reginf_0x0B3C, &reginf_0x0B3D, &reginf_0x0B3E, &reginf_0x0B3F, &reginf_0x0B40, &reginf_0x0B41, &reginf_0x0B42, &reginf_0x0B43, &reginf_0x0B44, &reginf_0x0B45, &reginf_0x0B46, &reginf_0x0B47, &reginf_0x0B48, &reginf_0x0B49, &reginf_0x0B4A, &reginf_0x0B4B, &reginf_0x0B4C, &reginf_0x0B4D, &reginf_0x0B4E, &reginf_0x0B4F, &reginf_0x0B50, &reginf_0x0B51, &reginf_0x0B52, &reginf_0x0B53, &reginf_0x0B54, &reginf_0x0B55, &reginf_0x0B56, &reginf_0x0B57, &reginf_0x0B58, &reginf_0x0B59, &reginf_0x0B5A, &reginf_0x0B5B, &reginf_0x0B5C, &reginf_0x0B5D, &reginf_0x0B5E, &reginf_0x0B5F, &reginf_0x0B60, &reginf_0x0B61, &reginf_0x0B62, &reginf_0x0B63, &reginf_0x0B64, &reginf_0x0B65, &reginf_0x0B66, &reginf_0x0B67, &reginf_0x0B68, &reginf_0x0B69, &reginf_0x0B6A, &reginf_0x0B6B, &reginf_0x0B6C, &reginf_0x0B6D, &reginf_0x0B6E, &reginf_0x0B6F, &reginf_0x0B70, &reginf_0x0B71, &reginf_0x0B72, &reginf_0x0B73, &reginf_0x0B74, &reginf_0x0B75, &reginf_0x0B76, &reginf_0x0B77, &reginf_0x0B78, &reginf_0x0B79, &reginf_0x0B7A, &reginf_0x0B7B, &reginf_0x0B7C, &reginf_0x0B7D, &reginf_0x0B7E, &reginf_0x0B7F, &reginf_0x0B80, &reginf_0x0B81, &reginf_0x0B82, &reginf_0x0B83, &reginf_0x0B84, &reginf_0x0B85, &reginf_0x0B86, &reginf_0x0B87, &reginf_0x0B88, &reginf_0x0B89, &reginf_0x0B8A, &reginf_0x0B8B, &reginf_0x0B8C, &reginf_0x0B8D, &reginf_0x0B8E, &reginf_0x0B8F, &reginf_0x0B90, &reginf_0x0B91, &reginf_0x0B92, &reginf_0x0B93, &reginf_0x0B94 }; // RFTC Block
static struct macreg* regblock_0x0C[0x0A] = {  &reginf_0x0C00, &reginf_0x0C01, &reginf_0x0C02, &reginf_0x0C03, &reginf_0x0C04, &reginf_0x0C05, &reginf_0x0C06, &reginf_0x0C07, &reginf_0x0C08, &reginf_0x0C09 }; // Frequency Block
static struct macreg* regblock_0x0F[0x01] = {  &reginf_0x0F00 }; // Reserved Customer Block
static struct macreg* regblock_0xF0[0x01] = {  &reginf_0xF000 }; // Host Command Block

/* Block Info
   Struct of block type info and pointer to regblock */

static struct reg_block blockinf_0x00 = {  20 | (0x00 << BLOCK_ADDRESS_SHIFT), regblock_0x00 }; // General Block
static struct reg_block blockinf_0x01 = {  41 | (0x01 << BLOCK_ADDRESS_SHIFT), regblock_0x01 }; // Test Block
static struct reg_block blockinf_0x02 = {   6 | (0x02 << BLOCK_ADDRESS_SHIFT), regblock_0x02 }; // Platform Control Block
static struct reg_block blockinf_0x03 = {  15 | (0x03 << BLOCK_ADDRESS_SHIFT), regblock_0x03 }; // Protocol Scheduler Block
static struct reg_block blockinf_0x04 = {  11 | (0x04 << BLOCK_ADDRESS_SHIFT), regblock_0x04 }; // MAC Bypass Block
static struct reg_block blockinf_0x05 = {   6 | (0x05 << BLOCK_ADDRESS_SHIFT), regblock_0x05 }; // OEM Config Block
static struct reg_block blockinf_0x06 = {   4 | (0x06 << BLOCK_ADDRESS_SHIFT), regblock_0x06 }; // GPIO Block
static struct reg_block blockinf_0x07 = {   8 | (0x07 << BLOCK_ADDRESS_SHIFT), regblock_0x07 }; // Antenna Block
static struct reg_block blockinf_0x08 = {  13 | (0x08 << BLOCK_ADDRESS_SHIFT), regblock_0x08 }; // Tag Select Block
static struct reg_block blockinf_0x09 = {  57 | (0x09 << BLOCK_ADDRESS_SHIFT), regblock_0x09 }; // Inventory Block
static struct reg_block blockinf_0x0A = {  31 | (0x0A << BLOCK_ADDRESS_SHIFT), regblock_0x0A }; // Tag Access Block
static struct reg_block blockinf_0x0B = { 149 | (0x0B << BLOCK_ADDRESS_SHIFT), regblock_0x0B }; // RFTC Block
static struct reg_block blockinf_0x0C = {  10 | (0x0C << BLOCK_ADDRESS_SHIFT), regblock_0x0C }; // Frequency Block
static struct reg_block blockinf_0x0F = {   1 | (0x0F << BLOCK_ADDRESS_SHIFT), regblock_0x0F }; // Reserved Customer Block
static struct reg_block blockinf_0xF0 = {   1 | (0xF0 << BLOCK_ADDRESS_SHIFT), regblock_0xF0 }; // Host Command Block

/* Register Block
   Array of pointers to blockinf */

struct reg_block* reg_blocks[0x100] =
{
    &blockinf_0x00,
    &blockinf_0x01,
    &blockinf_0x02,
    &blockinf_0x03,
    &blockinf_0x04,
    &blockinf_0x05,
    &blockinf_0x06,
    &blockinf_0x07,
    &blockinf_0x08,
    &blockinf_0x09,
    &blockinf_0x0A,
    &blockinf_0x0B,
    &blockinf_0x0C,
    RESERVED_BLOCK, // 0x0D
    RESERVED_BLOCK, // 0x0E
    &blockinf_0x0F,
    RESERVED_BLOCK, // 0x10
    RESERVED_BLOCK, // 0x11
    RESERVED_BLOCK, // 0x12
    RESERVED_BLOCK, // 0x13
    RESERVED_BLOCK, // 0x14
    RESERVED_BLOCK, // 0x15
    RESERVED_BLOCK, // 0x16
    RESERVED_BLOCK, // 0x17
    RESERVED_BLOCK, // 0x18
    RESERVED_BLOCK, // 0x19
    RESERVED_BLOCK, // 0x1A
    RESERVED_BLOCK, // 0x1B
    RESERVED_BLOCK, // 0x1C
    RESERVED_BLOCK, // 0x1D
    RESERVED_BLOCK, // 0x1E
    RESERVED_BLOCK, // 0x1F
    RESERVED_BLOCK, // 0x20
    RESERVED_BLOCK, // 0x21
    RESERVED_BLOCK, // 0x22
    RESERVED_BLOCK, // 0x23
    RESERVED_BLOCK, // 0x24
    RESERVED_BLOCK, // 0x25
    RESERVED_BLOCK, // 0x26
    RESERVED_BLOCK, // 0x27
    RESERVED_BLOCK, // 0x28
    RESERVED_BLOCK, // 0x29
    RESERVED_BLOCK, // 0x2A
    RESERVED_BLOCK, // 0x2B
    RESERVED_BLOCK, // 0x2C
    RESERVED_BLOCK, // 0x2D
    RESERVED_BLOCK, // 0x2E
    RESERVED_BLOCK, // 0x2F
    RESERVED_BLOCK, // 0x30
    RESERVED_BLOCK, // 0x31
    RESERVED_BLOCK, // 0x32
    RESERVED_BLOCK, // 0x33
    RESERVED_BLOCK, // 0x34
    RESERVED_BLOCK, // 0x35
    RESERVED_BLOCK, // 0x36
    RESERVED_BLOCK, // 0x37
    RESERVED_BLOCK, // 0x38
    RESERVED_BLOCK, // 0x39
    RESERVED_BLOCK, // 0x3A
    RESERVED_BLOCK, // 0x3B
    RESERVED_BLOCK, // 0x3C
    RESERVED_BLOCK, // 0x3D
    RESERVED_BLOCK, // 0x3E
    RESERVED_BLOCK, // 0x3F
    RESERVED_BLOCK, // 0x40
    RESERVED_BLOCK, // 0x41
    RESERVED_BLOCK, // 0x42
    RESERVED_BLOCK, // 0x43
    RESERVED_BLOCK, // 0x44
    RESERVED_BLOCK, // 0x45
    RESERVED_BLOCK, // 0x46
    RESERVED_BLOCK, // 0x47
    RESERVED_BLOCK, // 0x48
    RESERVED_BLOCK, // 0x49
    RESERVED_BLOCK, // 0x4A
    RESERVED_BLOCK, // 0x4B
    RESERVED_BLOCK, // 0x4C
    RESERVED_BLOCK, // 0x4D
    RESERVED_BLOCK, // 0x4E
    RESERVED_BLOCK, // 0x4F
    RESERVED_BLOCK, // 0x50
    RESERVED_BLOCK, // 0x51
    RESERVED_BLOCK, // 0x52
    RESERVED_BLOCK, // 0x53
    RESERVED_BLOCK, // 0x54
    RESERVED_BLOCK, // 0x55
    RESERVED_BLOCK, // 0x56
    RESERVED_BLOCK, // 0x57
    RESERVED_BLOCK, // 0x58
    RESERVED_BLOCK, // 0x59
    RESERVED_BLOCK, // 0x5A
    RESERVED_BLOCK, // 0x5B
    RESERVED_BLOCK, // 0x5C
    RESERVED_BLOCK, // 0x5D
    RESERVED_BLOCK, // 0x5E
    RESERVED_BLOCK, // 0x5F
    RESERVED_BLOCK, // 0x60
    RESERVED_BLOCK, // 0x61
    RESERVED_BLOCK, // 0x62
    RESERVED_BLOCK, // 0x63
    RESERVED_BLOCK, // 0x64
    RESERVED_BLOCK, // 0x65
    RESERVED_BLOCK, // 0x66
    RESERVED_BLOCK, // 0x67
    RESERVED_BLOCK, // 0x68
    RESERVED_BLOCK, // 0x69
    RESERVED_BLOCK, // 0x6A
    RESERVED_BLOCK, // 0x6B
    RESERVED_BLOCK, // 0x6C
    RESERVED_BLOCK, // 0x6D
    RESERVED_BLOCK, // 0x6E
    RESERVED_BLOCK, // 0x6F
    RESERVED_BLOCK, // 0x70
    RESERVED_BLOCK, // 0x71
    RESERVED_BLOCK, // 0x72
    RESERVED_BLOCK, // 0x73
    RESERVED_BLOCK, // 0x74
    RESERVED_BLOCK, // 0x75
    RESERVED_BLOCK, // 0x76
    RESERVED_BLOCK, // 0x77
    RESERVED_BLOCK, // 0x78
    RESERVED_BLOCK, // 0x79
    RESERVED_BLOCK, // 0x7A
    RESERVED_BLOCK, // 0x7B
    RESERVED_BLOCK, // 0x7C
    RESERVED_BLOCK, // 0x7D
    RESERVED_BLOCK, // 0x7E
    RESERVED_BLOCK, // 0x7F
    RESERVED_BLOCK, // 0x80
    RESERVED_BLOCK, // 0x81
    RESERVED_BLOCK, // 0x82
    RESERVED_BLOCK, // 0x83
    RESERVED_BLOCK, // 0x84
    RESERVED_BLOCK, // 0x85
    RESERVED_BLOCK, // 0x86
    RESERVED_BLOCK, // 0x87
    RESERVED_BLOCK, // 0x88
    RESERVED_BLOCK, // 0x89
    RESERVED_BLOCK, // 0x8A
    RESERVED_BLOCK, // 0x8B
    RESERVED_BLOCK, // 0x8C
    RESERVED_BLOCK, // 0x8D
    RESERVED_BLOCK, // 0x8E
    RESERVED_BLOCK, // 0x8F
    RESERVED_BLOCK, // 0x90
    RESERVED_BLOCK, // 0x91
    RESERVED_BLOCK, // 0x92
    RESERVED_BLOCK, // 0x93
    RESERVED_BLOCK, // 0x94
    RESERVED_BLOCK, // 0x95
    RESERVED_BLOCK, // 0x96
    RESERVED_BLOCK, // 0x97
    RESERVED_BLOCK, // 0x98
    RESERVED_BLOCK, // 0x99
    RESERVED_BLOCK, // 0x9A
    RESERVED_BLOCK, // 0x9B
    RESERVED_BLOCK, // 0x9C
    RESERVED_BLOCK, // 0x9D
    RESERVED_BLOCK, // 0x9E
    RESERVED_BLOCK, // 0x9F
    RESERVED_BLOCK, // 0xA0
    RESERVED_BLOCK, // 0xA1
    RESERVED_BLOCK, // 0xA2
    RESERVED_BLOCK, // 0xA3
    RESERVED_BLOCK, // 0xA4
    RESERVED_BLOCK, // 0xA5
    RESERVED_BLOCK, // 0xA6
    RESERVED_BLOCK, // 0xA7
    RESERVED_BLOCK, // 0xA8
    RESERVED_BLOCK, // 0xA9
    RESERVED_BLOCK, // 0xAA
    RESERVED_BLOCK, // 0xAB
    RESERVED_BLOCK, // 0xAC
    RESERVED_BLOCK, // 0xAD
    RESERVED_BLOCK, // 0xAE
    RESERVED_BLOCK, // 0xAF
    RESERVED_BLOCK, // 0xB0
    RESERVED_BLOCK, // 0xB1
    RESERVED_BLOCK, // 0xB2
    RESERVED_BLOCK, // 0xB3
    RESERVED_BLOCK, // 0xB4
    RESERVED_BLOCK, // 0xB5
    RESERVED_BLOCK, // 0xB6
    RESERVED_BLOCK, // 0xB7
    RESERVED_BLOCK, // 0xB8
    RESERVED_BLOCK, // 0xB9
    RESERVED_BLOCK, // 0xBA
    RESERVED_BLOCK, // 0xBB
    RESERVED_BLOCK, // 0xBC
    RESERVED_BLOCK, // 0xBD
    RESERVED_BLOCK, // 0xBE
    RESERVED_BLOCK, // 0xBF
    RESERVED_BLOCK, // 0xC0
    RESERVED_BLOCK, // 0xC1
    RESERVED_BLOCK, // 0xC2
    RESERVED_BLOCK, // 0xC3
    RESERVED_BLOCK, // 0xC4
    RESERVED_BLOCK, // 0xC5
    RESERVED_BLOCK, // 0xC6
    RESERVED_BLOCK, // 0xC7
    RESERVED_BLOCK, // 0xC8
    RESERVED_BLOCK, // 0xC9
    RESERVED_BLOCK, // 0xCA
    RESERVED_BLOCK, // 0xCB
    RESERVED_BLOCK, // 0xCC
    RESERVED_BLOCK, // 0xCD
    RESERVED_BLOCK, // 0xCE
    RESERVED_BLOCK, // 0xCF
    RESERVED_BLOCK, // 0xD0
    RESERVED_BLOCK, // 0xD1
    RESERVED_BLOCK, // 0xD2
    RESERVED_BLOCK, // 0xD3
    RESERVED_BLOCK, // 0xD4
    RESERVED_BLOCK, // 0xD5
    RESERVED_BLOCK, // 0xD6
    RESERVED_BLOCK, // 0xD7
    RESERVED_BLOCK, // 0xD8
    RESERVED_BLOCK, // 0xD9
    RESERVED_BLOCK, // 0xDA
    RESERVED_BLOCK, // 0xDB
    RESERVED_BLOCK, // 0xDC
    RESERVED_BLOCK, // 0xDD
    RESERVED_BLOCK, // 0xDE
    RESERVED_BLOCK, // 0xDF
    RESERVED_BLOCK, // 0xE0
    RESERVED_BLOCK, // 0xE1
    RESERVED_BLOCK, // 0xE2
    RESERVED_BLOCK, // 0xE3
    RESERVED_BLOCK, // 0xE4
    RESERVED_BLOCK, // 0xE5
    RESERVED_BLOCK, // 0xE6
    RESERVED_BLOCK, // 0xE7
    RESERVED_BLOCK, // 0xE8
    RESERVED_BLOCK, // 0xE9
    RESERVED_BLOCK, // 0xEA
    RESERVED_BLOCK, // 0xEB
    RESERVED_BLOCK, // 0xEC
    RESERVED_BLOCK, // 0xED
    RESERVED_BLOCK, // 0xEE
    RESERVED_BLOCK, // 0xEF
    &blockinf_0xF0,
    RESERVED_BLOCK, // 0xF1
    RESERVED_BLOCK, // 0xF2
    RESERVED_BLOCK, // 0xF3
    RESERVED_BLOCK, // 0xF4
    RESERVED_BLOCK, // 0xF5
    RESERVED_BLOCK, // 0xF6
    RESERVED_BLOCK, // 0xF7
    RESERVED_BLOCK, // 0xF8
    RESERVED_BLOCK, // 0xF9
    RESERVED_BLOCK, // 0xFA
    RESERVED_BLOCK, // 0xFB
    RESERVED_BLOCK, // 0xFC
    RESERVED_BLOCK, // 0xFD
    RESERVED_BLOCK, // 0xFE
    RESERVED_BLOCK, // 0xFF
};
