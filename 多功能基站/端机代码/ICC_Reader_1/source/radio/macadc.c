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
#include <macadc.h>
#include "adc.h"
/* ****************************************************************************/

int macadc_enablechan(unsigned int chan) {
    int retVal = 0;
    LL_ADC_Enable(ADC0);
    return(retVal);
}


int macadc_disablechan(unsigned int chan) {
    int retVal = 0;
    LL_ADC_Disable(ADC0);
    return(retVal);
}


/***************************************************************************
 *  NAME: macadc_readchan
 *
 *  DESC: Reads data from an ADC channel.
 *
 *  The ADCs will report a value between 0 and 1024. 0=0V. 1024=3.3V.
 *  The accuracy is not terribly high as the voltage increases -
 *  at 3.25V, the adcData varies between 967 and 1020. At lower
 *  voltages, the variation is lower.
 *
 *  Returns on success:
 *  0
 *
 *  Returns on failure:
 *  -1
 ****************************************************************************/
int macadc_readchan(unsigned int chan,unsigned int *adcData) {
    int retVal = 0;

    if ((retVal = macadc_enablechan(chan)) != 0) {
        return(retVal);
    }

    *adcData = Get_Adc_Average(TEST_ADC_CH,chan,1);

    if ((retVal = macadc_disablechan(chan)) != 0) {
        return(retVal);
    }

    return(retVal);
}

/***************************************************************************
 *  NAME: macadc_readchan_hp
 *
 *  DESC: Reads data from an ADC channel.
 *
 *  The ADCs will report a value between 0 and 1024. 0=0V. 1024=3.3V.
 *  The accuracy is not terribly high as the voltage increases -
 *  at 3.25V, the adcData varies between 967 and 1020. At lower
 *  voltages, the variation is lower.
 *
 * What makes this function different that the macadc_readchan() function
 * is the fact that it doesn't enable/disable the channel to be read. It
 * assumes - neigh, requires - that the channel be enabled before use and
 * disabled afterwards. It can be called as many times as desired after the
 * channel has been enabled. Beware, though, that you should only use this
 * on one channel at a time, or, if using it on multiple channels, that
 * you read all channels at the same rate - failure to do so may yield
 * unpredictable results.
 *
 * This function is ever-so-slightly faster than macadc_readchan(): maybe
 * 5 usec, tops. And it can only be used on channels 4, 5, 6 & 7. So do
 * yourself a favor and avoid it when you can.
 *
 *  Returns on success:
 *  0
 *
 *  Returns on failure:
 *  -1
 ****************************************************************************/

int macadc_readchan_hp(unsigned int chan,unsigned int *adcData) {
    int retVal = 0;

    *adcData = Get_Adc_Average(TEST_ADC_CH,chan,10);

    return(retVal);
}

/*
  macadc_init

  Description:
  Performs initialization of the ADCs that are present on
  the MAC microcontroller.

  On successful return the ADCs are ready to
  be used by the MAC firmware. Note, this function has
  no affect on mac firmware execution state, that is
  handled in other code!

  Returns on success:
  0

  Returns on failure:
  -1
*/
int macadc_init(struct macops* themacops) {
    int retVal = 0;
    ADC_Init();
    ADCChxIn_Init(TEST_ADC_CH,LL_ADC_CHxIN_ADC3);
    ADCChxIn_Init(TEST_ADC_CH,LL_ADC_CHxIN_ADC4);
    /* setup the operations struct in themacops */
    themacops->rftc.adc.ReadChannel = macadc_readchan;
    themacops->rftc.adc.ReadChannelHP = macadc_readchan_hp;
    themacops->rftc.adc.EnableChannel = macadc_enablechan;
    themacops->rftc.adc.DisableChannel = macadc_disablechan;

    return retVal;
}

/* EOF - macadc.c */
