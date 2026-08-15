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
//-----------------------------------------------------------------------------
// Routines to support rftc communcation.
//-----------------------------------------------------------------------------
#ifndef __RFTC_COMM_H__
#define __RFTC_COMM_H__

#include <mac.h>



#define TIME_12_5us		367

#define PW						367 //2FSK
#define Tari_time			1101	//delay(1) is delay 0.023us
#define RTcal					3375
#define TRcal					5980
#define data_0				1101
#define data_1				2202


#define RTcal_80k					2599
#define TRcal_80k					4434

#define RTcal_320k				2699
#define TRcal_320k				3030

#define Delimiter_zw_12_5us				1468
#define PW_zw						734 //2FSK
#define Tari_time_zw		2202	//delay(1) is delay 0.023us
#define RTcal_zw				6750
#define TRcal_zw				11960
#define data_0_zw				2202
#define data_1_zw				4404

#define MAX_TIME_TO_WAIT 20

#define FLAG_RXRN16_SENDACK             0x0001
#define FLAG_RXRN16_INVERT_RN16         0x0002
#define FLAG_RXRN16_SENDQREP            0x0004

#define FLAG_RXPCEPCCRC16_SENDQUERYREP  0x0001
#define FLAG_RXPCEPCCRC16_SENDREQUESTRN 0x0002
#define FLAG_SKIP_SENDREQUESTRN         0x0004

#define FLAG_TXBUF_ENABLERX             0x0001

#if RFTC_PER_TAG_RSSI
typedef struct rftc_rfcomm_rssi_stats_s {   
    unsigned short lastANA_RX_GAIN_NORM; /* Copy of the last settings in ANA_RX_GAIN_NORM - contains receive gain info needed for RSSI */
    unsigned short lastRSSI_VALUES; /* Copy of the last value read from RSSI_VALUES reg */
#if RFTC_PER_TAG_RSSI
    unsigned short lastWBRSSI_VALUES;
    unsigned short lastPHASE_VALUES;
#endif
    int lastXcvrTemp;      /* Copy of the last value reported in the MAC_RFTC_XCVRTEMP register */
} rftc_rfcomm_rssi_stats_t;
#endif /* if RFTC_PER_TAG_RSSI */

/* RF Communication operations struct
 * Contains function pointers set up at initialization time to access
 * the various data access routines.
 * All of these functions return 0 on success, or -1 on failure
 */
typedef struct rftc_rfcomm_18k6c_ops_s {
    int (*InitQueryParms)(void);
    int (*TxBuffer)(unsigned short bitlen,unsigned char *pBuf, unsigned short flags);
    int (*TxRandom)(void);
    int (*TxPreamble)(void);
    int (*TxFrameSync)(void);
    int (*TxInsertT2Delay)(unsigned short delay_us);
    int (*RxBuffer)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf);
    int (*RxRN16)(unsigned short usec_timeout,unsigned short *pRN16,unsigned short flags,unsigned char session);
    int (*RxPCEPCCRC16)(unsigned short usec_timeout,unsigned char *pBuf,unsigned short* bitlen, int flags,unsigned char session, unsigned short rn16);
    int (*RxTagResponse)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf,unsigned short handle);
    unsigned int profile_config;
    unsigned short gen_rate;
    unsigned short VarT2_delay;
    unsigned short MinTotalT2_delay;
    unsigned short RX_delay;
    unsigned short Miller_Num;
    unsigned short DR;
    unsigned int RTCal;
    unsigned int VarT4_delay;
    unsigned int RXBitTimeDelay; 
    unsigned int usPreambleTimeout;
    unsigned int usPNTimeout;  	
#if RFTC_PER_TAG_RSSI
    unsigned short RssiAveCfg;
#endif /* if RFTC_PER_TAG_RSSI */

#if RFTC_PER_TAG_RSSI
    rftc_rfcomm_rssi_stats_t rssi_stats;
#endif
    unsigned char inv_other_type;
    unsigned char inv_phase_enable;
    unsigned char inv_phase_info;
    unsigned char inv_channel_index;
    unsigned char inv_logical_antenna;
    unsigned char inv_physical_antenna;
} rftc_rfcomm_18k6c_ops_t;

#ifdef SUPPORT_29K
/* RF Communication operations struct
 * Contains function pointers set up at initialization time to access
 * the various data access routines.
 * All of these functions return 0 on success, or -1 on failure
 */
typedef struct rftc_rfcomm_29k_ops_s {
    int (*InitQueryParms)(void);
    int (*TxBuffer)(unsigned short bitlen,unsigned char *pBuf, unsigned short flags);
    int (*TxRandom)(void);
    int (*TxPreamble)(void);
    int (*TxInsertT2Delay)(unsigned short delay_us);
    int (*RxBuffer)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf);
    int (*RxRN16)(unsigned short usec_timeout,unsigned short *pRN16,unsigned short flags,unsigned char session);
    int (*RxPCEPCCRC16)(unsigned short usec_timeout,unsigned char *smode,unsigned char *pBuf,unsigned short* bitlen, int flags,unsigned char session, unsigned short rn16);
    int (*RxTagResponse)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf,unsigned short handle);
    unsigned int profile_config;
    //unsigned short gen_rate;
    unsigned short VarT2_delay;
    unsigned short MinTotalT2_delay;
    unsigned short RX_delay;
    unsigned short Miller_Num;
    unsigned short DR;  /* 4 bits, 0=64k, 1=173.14k, 2=174.55k, 3=320k, 4=128k, 5=274.29k, 6=349.09, 7=640k */
    unsigned int RTCal; /* 8Tc*/
    unsigned int VarT4_delay;
    
#if RFTC_PER_TAG_RSSI
    unsigned short RssiAveCfg;
#endif /* if RFTC_PER_TAG_RSSI */

#if RFTC_PER_TAG_RSSI
    rftc_rfcomm_rssi_stats_t rssi_stats;
#endif
    unsigned char inv_other_type;
    unsigned char inv_phase_enable;
    unsigned char inv_phase_info;
    unsigned char inv_channel_index;
    unsigned char inv_logical_antenna;
    unsigned char inv_physical_antenna;
} rftc_rfcomm_29k_ops_t;
#endif

#ifdef SUPPORT_6B
/* RF Communication operations struct
 * Contains function pointers set up at initialization time to access
 * the various data access routines.
 * All of these functions return 0 on success, or -1 on failure
 */
typedef struct rftc_rfcomm_6b_ops_s {
    int (*InitQueryParms)(void);
    int (*TxBuffer)(unsigned short bitlen,unsigned char *pBuf, unsigned short flags);
    int (*TxRandom)(void);
    int (*TxPreamble)(void);
    int (*TxInsertT2Delay)(unsigned short delay_us);
    int (*RxBuffer)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf);
    int (*RxRN16)(unsigned short usec_timeout,unsigned short *pRN16,unsigned short flags,unsigned char session);
    int (*RxPCEPCCRC16)(unsigned short usec_timeout,unsigned char *smode,unsigned char *pBuf,unsigned short* bitlen, int flags,unsigned char session, unsigned short rn16);
    int (*RxTagResponse)(unsigned int usec_timeout,unsigned short bitlen,unsigned char *pBuf,unsigned short handle);
    unsigned int profile_config;
    //unsigned short gen_rate;
    unsigned short VarT2_delay;
    unsigned short MinTotalT2_delay;
    unsigned short RX_delay;
    unsigned short Miller_Num;
    unsigned short DR;    /* 2 bits, 0=0.25Tc, 1=0.5Tc, 2=1Tc, 3=RFU */
    unsigned int RTCal;   /* 6Tc */
    unsigned int VarT4_delay;
    
#if RFTC_PER_TAG_RSSI
    unsigned short RssiAveCfg;
#endif /* if RFTC_PER_TAG_RSSI */

#if RFTC_PER_TAG_RSSI
    rftc_rfcomm_rssi_stats_t rssi_stats;
#endif
    unsigned char inv_other_type;
    unsigned char inv_phase_enable;
    unsigned char inv_phase_info;
    unsigned char inv_channel_index;
    unsigned char inv_logical_antenna;
    unsigned char inv_physical_antenna;
} rftc_rfcomm_6b_ops_t;
#endif

/* rftc_comm function prototypes */
int rftc_comm_init(struct macops* themacops);
int rftc_rx_rn11_hcrc5(unsigned short usTimeout, unsigned short *pRN16, unsigned short flags, unsigned char session);

#endif

