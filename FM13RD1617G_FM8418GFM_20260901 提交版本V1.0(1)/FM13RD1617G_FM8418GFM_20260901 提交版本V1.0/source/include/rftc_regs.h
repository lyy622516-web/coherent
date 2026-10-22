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
// FM13RD registers definition
//-----------------------------------------------------------------------------
#ifndef __RFTC_REGS_H__
#define __RFTC_REGS_H__


typedef unsigned char   Uint8;
typedef unsigned short  Uint16;
typedef unsigned int    Uint32;
typedef signed char     Int8;
typedef signed short    Int16;
typedef signed int      Int32;

#define FM13RD_REG_INTFLAG1                0x0C01
#define FM13RD_REG_INTFLAG2                0x0C02
#define FM13RD_REG_INTFLAG3                0x0C03
#define FM13RD_REG_INTFLAG4                0x0C04
#define FM13RD_REG_INTMASK1                0x0C05
#define FM13RD_REG_INTMASK2                0x0C06
#define FM13RD_REG_INTMASK3                0x0C07
#define FM13RD_REG_INTMASK4                0x0C08
#define FM13RD_REG_PAD_CTL                 0x0C09
#define FM13RD_REG_CLK2X_CTL               0x0C0A
#define FM13RD_REG_RST_GEN                 0x0C0B
#define FM13RD_REG_CLK2X_CAL               0x0C0C
#define FM13RD_REG_QSPI_CFG                0x0C10
#define FM13RD_REG_RX_EN                   0x0C20
#define FM13RD_REG_TX_EN                   0x0C21
#define FM13RD_REG_PLL_EN                  0x0C22
#define FM13RD_REG_TEST_PORT               0x0C23
#define FM13RD_REG_PRBS_BIAS               0x0C31
#define FM13RD_REG_RX_SCR                  0x0C32
#define FM13RD_REG_DCOC_CTL1               0x0C33
#define FM13RD_REG_DCOC_CTL2               0x0C34
#define FM13RD_REG_DCOC_CORR_MO            0x0C35
#define FM13RD_REG_DCOC_TIME               0x0C36
#define FM13RD_REG_DCOC_CORR               0x0C37
#define FM13RD_REG_DCOC_IDAC_MO            0x0C38
#define FM13RD_REG_DCOC_IDAC               0x0C39
#define FM13RD_REG_DCOC_CTL7               0x0C3A
#define FM13RD_REG_RC_TUNE_CTL             0x0C3B
#define FM13RD_REG_RC_TUNE_RTUNE           0x0C3C
#define FM13RD_REG_RC_TUNE_CAP_VAL         0x0C3D
#define FM13RD_REG_RC_TUNE_CAP_MO          0x0C3E
#define FM13RD_REG_LO_FREQ1                0x0C40
#define FM13RD_REG_LO_FREQ2                0x0C41
#define FM13RD_REG_VCO_CTL1                0x0C42
#define FM13RD_REG_VCO_CTL2                0x0C43
#define FM13RD_REG_PA_CTL1                 0x0C50
#define FM13RD_REG_PA_CTL2                 0x0C51
#define FM13RD_REG_UMIX_CTL                0x0C54
#define FM13RD_REG_TXPGA_CTL               0x0C55
#define FM13RD_REG_TXLPF_CTL               0x0C58
#define FM13RD_REG_DF_CTL                  0x0C60
#define FM13RD_REG_DF_TXPRE                0x0C61
#define FM13RD_REG_DF_RXWAIT               0x0C62
#define FM13RD_REG_DF_RXTO                 0x0C63
#define FM13RD_REG_DF_I_RXLEN              0x0C64
#define FM13RD_REG_DF_Q_RXLEN              0x0C65
#define FM13RD_REG_DF_IAQ_RXLEN            0x0C66
#define FM13RD_REG_DF_ISQ_RXLEN            0x0C67
#define FM13RD_REG_DF_TXLEN                0x0C68
#define FM13RD_REG_DP_CFG                  0x0C70
#define FM13RD_REG_DP_CHCFG0_RXFIF0        0x0C71
#define FM13RD_REG_DP_CHCFG1_RXFIF0        0x0C72
#define FM13RD_REG_DP_CHCFG2_RXFIF0        0x0C73

#define FM13RD_REG_DP_CHCFG0_RXFIF1        0x0C76
#define FM13RD_REG_DP_CHCFG1_RXFIF1        0x0C77
#define FM13RD_REG_DP_CHCFG2_RXFIF1        0x0C78

#define FM13RD_REG_DP_CHCFG0_RXFIF2        0x0C7B
#define FM13RD_REG_DP_CHCFG1_RXFIF2        0x0C7C
#define FM13RD_REG_DP_CHCFG2_RXFIF2        0x0C7D

#define FM13RD_REG_DP_CHCFG0_RXFIF3        0x0C80
#define FM13RD_REG_DP_CHCFG1_RXFIF3        0x0C81
#define FM13RD_REG_DP_CHCFG2_RXFIF3        0x0C82

#define FM13RD_REG_DP_CHCFG0_RXFIF4        0x0C85
#define FM13RD_REG_DP_CHCFG1_RXFIF4        0x0C86
#define FM13RD_REG_DP_CHCFG2_RXFIF4        0x0C87

#define FM13RD_REG_DP_CHCFG0_TXFIF         0x0C8A
#define FM13RD_REG_DP_CHCFG1_TXFIF         0x0C8B
#define FM13RD_REG_DP_CHCFG2_TXFIF         0x0C8C

#define FM13RD_REG_SIR_CSR                 0x0C90
#define FM13RD_REG_SIR_IFDET               0x0C91
#define FM13RD_REG_SIR_TIME                0x0C92
#define FM13RD_REG_SIR_ORIGIN              0x0C93
#define FM13RD_REG_SIR_BIAS_OFFSET         0x0C94
#define FM13RD_REG_SIR_SCALING_OUT         0x0C95
#define FM13RD_REG_SIR_CTLI_TUNE           0x0C96
#define FM13RD_REG_SIR_CTLQ_TUNE           0x0C97
#define FM13RD_REG_SIR_CAP_MO              0x0C98
#define FM13RD_REG_SIR_BIAS_MO             0x0C99
#define FM13RD_REG_IF_DECT                 0x0C9A
#define FM13RD_REG_SIR_STATUS              0x0C9B
#define FM13RD_REG_SIR_STEP                0x0C9C
#define FM13RD_REG_SIR_DCMIN               0x0C9D
#define FM13RD_REG_SCALING_DCMIN           0x0C9E
#define FM13RD_REG_SIR_SAMPLE              0x0C9F
#define FM13RD_REG_AGC_CTL                 0x0CA0
#define FM13RD_REG_AGC_TH                  0x0CA2
#define FM13RD_REG_AGC_STATE               0x0CA3
#define FM13RD_REG_WBRSSI                  0x0CA5
#define FM13RD_REG_WBRSSI_GAIN             0x0CA6
#define FM13RD_REG_AGC_COEF0               0x0CA7
#define FM13RD_REG_AGC_COEF1               0x0CA8
#define FM13RD_REG_AGC_COEF2               0x0CA9
#define FM13RD_REG_AGC_COEF3               0x0CAA
#define FM13RD_REG_AGC_COEF4               0x0CAB
#define FM13RD_REG_AGC_COEF5               0x0CAC
#define FM13RD_REG_AGC_COEF6               0x0CAD
#define FM13RD_REG_AGC_COEF7               0x0CAE
#define FM13RD_REG_AGC_COEF8               0x0CAF
#define FM13RD_REG_NBRSSI_CTL              0x0CB0
#define FM13RD_REG_NBRSSI                  0x0CB1
#define FM13RD_REG_NBRSSI_STATE            0x0CB2
#define FM13RD_REG_NBRSSI_GAIN             0x0CB3
#define FM13RD_REG_TEMP_ALARM              0x0CBF
#define FM13RD_REG_FIR_COEFF               0x0CC0

#define FM13RD_REG_DF_CFG                  0x0D00
#define FM13RD_REG_DF_CFG2                 0x0D01
#define FM13RD_REG_DEC_CFG                 0x0D20
#define FM13RD_REG_DEC_PR_CFG              0x0D21
#define FM13RD_REG_TX_CFG                  0x0D30
#define FM13RD_REG_TX_CIC_SET              0x0D31
#define FM13RD_REG_TX_ADJ_I                0x0D32
#define FM13RD_REG_TX_ADJ_Q                0x0D33
#define FM13RD_REG_TX_PRE_SYNC_LUT0        0x0D34
#define FM13RD_REG_TX_PRE_SYNC_LUT1        0x0D35
#define FM13RD_REG_TX_PRE_SYNC_LUT2        0x0D36
#define FM13RD_REG_TX_PRE_SYNC_LUT3        0x0D37
#define FM13RD_REG_TX_PRE_SYNC_LEN         0x0D3C
#define FM13RD_REG_TX_DATA0_MAP            0x0D3D
#define FM13RD_REG_TX_DATA0_MAP_LEN        0x0D3E
#define FM13RD_REG_TX_DATA1_MAP            0x0D3F
#define FM13RD_REG_TX_DATA1_MAP_LEN        0x0D40
#define FM13RD_REG_TX_SYN_CLK_NUM          0x0D41
#define FM13RD_REG_TX_PRE_CLK_NUM          0x0D42
#define FM13RD_REG_TX_FIR_OFFSET           0x0D43
#define FM13RD_REG_TX_FIR_COEFF_LEN        0x0D44
#define FM13RD_REG_TX_CDC_COEFF_LEN        0x0D45
#define FM13RD_REG_RAMP_LEN                0x0DE0
#define FM13RD_REG_RAMP_STEP               0x0DE1
#define FM13RD_REG_PRASK_HOLD              0x0DE2

#define FM13RD_REG_DEC_MILLER_STAT1        0x0E81
#define FM13RD_REG_DEC_MILLER_STAT2        0x0E82
#define FM13RD_REG_DEC_FM0V1_HW_RPT1       0x0E87
#define FM13RD_REG_DEC_FM0V1_HW_RPT2       0x0E88
#define FM13RD_REG_DEC_FM0V1_HW_RPT3       0x0E89
#define FM13RD_REG_DEC_FM0V1_HW_RPT4       0x0E8A
#define FM13RD_REG_DEC_MILLER_HW_RPT1      0x0E8F
#define FM13RD_REG_DEC_MILLER_HW_RPT2      0x0E90
#define FM13RD_REG_DEC_MILLER_HW_RPT3      0x0E91
#define FM13RD_REG_DEC_MILLER_HW_RPT4      0x0E92
#define FM13RD_REG_PHASE_RPT               0x0E9E
#define FM13RD_REG_DEC_RPT                 0x0E9F
#define FM13RD_REG_SIR_I_DCMIN_INIT        0x0EA0
#define FM13RD_REG_SIR_Q_DCMIN_INIT        0x0EA1
#define FM13RD_REG_SIR_I_DCMIN             0x0EA2
#define FM13RD_REG_SIR_Q_DCMIN             0x0EA3
#define FM13RD_REG_TEST_MODE               0x0EFD
#define FM13RD_REG_TEST_CLK_SEL            0x0EFE
#define FM13RD_REG_MCU_INTERFACE           0x0EFF

//-----------------------------------------------------------------------------
// register definition
//-----------------------------------------------------------------------------
/* Address 0x0C9C */
typedef union {
    unsigned short raw;
    struct {
        unsigned short ftune_scan_size : 5,
                       ctune_scan_size : 6,
                       ctune_step_size : 5;
    } fld;
} SIR_STEP_CFG_REG_t;

/* Address 0x0C9E */
typedef union {
    unsigned short raw;
    struct {
        unsigned short dcmin_i_scaling : 7,
                       rfu0            : 1,
                       dcmin_q_scaling : 7,
                       rfu1            : 1;
    } fld;
} SIR_SCALING_OUT_REG_t;

/* Address 0xC40 */
typedef union FM13RD_ANA_PLL_CTRL1_s {
    Uint16  raw;
    struct {
        Uint16 pll_r               : 10, //
               rfu                 : 5, //				
			         pll_n_bit16         : 1;               
    } fld;
} FM13RD_ANA_PLL_CTRL1_t;

/* Address 0xC41 */
typedef union FM13RD_ANA_PLL_CTRL2_s {
    Uint16  raw;
    struct {
        Uint16  pll_n_bits15_0      : 16;
    } fld;
} FM13RD_ANA_PLL_CTRL2_t;


/* Address 0xC42 */
typedef union FM13RD_VCO_CTL1_s {
    Uint16  raw;
    struct {
        Uint16  vco_bias        : 9,
			          rfu             : 4,
			          vco_band        : 3;
    } fld;
} FM13RD_VCO_CTL1_t;

/* Address 0xC43 */
typedef union FM13RD_VCO_CTL2_s {
    Uint16  raw;
    struct {
    Uint16	pll_rst			         : 2,
				    cp_mode			         : 2,
				    test_d			         : 1,
				    test_u			         : 1,	
			      ampdet_thd			     : 1,	
				    rfu2			           : 1,
				    ampdet_ol			       : 1,
				    ampdet_oh			       : 1,
			      lock_det_window_sel  : 3,
			      rfu1                 : 2,
			      lock_detect          : 1;
    } fld;
} FM13RD_VCO_CTL2_t;

#endif
