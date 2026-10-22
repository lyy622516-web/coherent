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
#ifndef H_MACADC_H
#define H_MACADC_H

#include <macfeat.h>

/* ADC operations struct
   contains function pointer setup at runtime to access the MACs
   ADC capabilities */
typedef struct adc_ops {
    /* ReadChannel */
    int (*ReadChannel)(unsigned int chan, unsigned int *data);
    int (*ReadChannelHP)(unsigned int chan, unsigned int *data);
    int (*EnableChannel)(unsigned int chan);
    int (*DisableChannel)(unsigned int chan);
} adc_ops_t;

/* ****************************************************************************
  defines / macros related to ADCs */

#define MAC_ADC_RF_FWDPWR   LL_ADC_CHxIN_ADC3
#define MAC_ADC_RF_REVPWR   LL_ADC_CHxIN_ADC4

#define ADC_REF_VOLTAGE ((float)3.3)

/* adc function prototypes - see details function docs in macadc.c*/
extern int macadc_init(struct macops* themacops);
int macadc_readchan(unsigned int chan,unsigned int *adcData);
int macadc_readchan_hp(unsigned int chan,unsigned int *adcData);

/* Helper function to convert the 16.16 reference voltage in the MAC register */
/* to a useful floating point value.                                          */
#define FIXED16P16_TO_FLOAT( fixed16_16 ) ((float)fixed16_16 / 65536)

/* Helper function to convert the Q7.24 fixed point forward power sensor to a  */
/* useful floating point value.                                               */
#define Q7P24_TO_FLOAT( q7_24 ) ( (q7_24 & 0x80000000) ? (-1.0 * (256.0 - ((double)q7_24 / 16777216))) \
                                                                   : ((float)q7_24 / 16777216 ) ) 

/* Defines the boundary around the ADC reference voltage. These will need to be */
/* altered if a new ADC is used with a different range.                         */
#define ADC_REF_VOLTAGE_HIGH  ((float)3.99)
#define ADC_REF_VOLTAGE_LOW   ((float)1.00)

#endif /* H_MACADC_H */
