/*
 *****************************************************************************
 *                                                                           *
 *                 IMPINJ CONFIDENTIAL AND PROPRIETARY                       *
 *                                                                           *
 * This source code is the sole property of Impinj, Inc.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of Impinj, Inc.                                 *
 *                                                                           *
 * (c) Copyright Impinj, Inc. 2009. All rights reserved.                     *
 *                                                                           *
 *****************************************************************************
 */

/*
 *****************************************************************************
 *
 * $Id: rftc_sensors.h 65217 2010-07-26 22:33:47Z dciampi $
 * 
 * Description:
 *
 *     This header file defines various macros/values related to the Elkhorn sensors.
 *
 *****************************************************************************
 */
#ifndef H_RFTC_SENSORS_H
#define H_RFTC_SENSORS_H

#include <mac.h>
#include <macadc.h>



/*******************************************************************************
 * Second Order Converstion Scale Factors
 ******************************************************************************/
#define SECOND_ORDER_SCALER_RFFWDPOWER 10
#define SECOND_ORDER_SCALER_RFREVPOWER 10
#define SECOND_ORDER_SCALER_AMBIENTTEMP 1
#define SECOND_ORDER_SCALER_XCVRTEMP 1
#define SECOND_ORDER_SCALER_ANTSENSE 1000
#define SECOND_ORDER_SCALER_PATEMP 1
#define SECOND_ORDER_SCALER_PACURRENT 1000

/*******************************************************************************
 * ReadPAPower Flags
 *
 * RFTC_RDPAPWR_FLAG_HPREAD     : Assume that ADC channel has already been
 *                                enabled, allowing a "high-performance" read
 * RFTC_RDPAPWR_FLAG_TEMPCOMP : Perform temperature compensation, assuming the
 *                              OEMCFG's HWOPTION register was set to perform
 *                              compensation.
 * RFTC_RDPAPWR_FLAG_FREQCOMP : Perform frequency compensation, assuming the
 *                              OEMCFG's HWOPTION register was set to perform
 *                              compensation.
 *
 ******************************************************************************/
#define RFTC_RDPAPWR_FLAG_HPREAD    0x0001
#define RFTC_RDPAPWR_FLAG_FREQCOMP  0x0002
#define RFTC_RDPAPWR_FLAG_TEMPCOMP  0x0004


/*******************************************************************************
 * PA Bias Current Flags
 *
 * RFTC_PA_BIAS_CURRENT_OFF     : Sets PA Bias Current to 0
 ******************************************************************************/
#define RFTC_PA_BIAS_CURRENT_OFF    0x0001


/*  Low-level sensor/operations - not meant to be accessed outside of the
    rftc_sensor module. */
typedef struct rftc_sens_llops_s {
#if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
    int dbmval_fwdpwrdet_lut[1024]; // fwd-power det has 10-bit adc. One dBm val for every adc val.
#else
    int rfu; // just something to keep the compiler happy until there is something
             // else to put in this struct. The compiler complains if the struct is empty.
#endif // if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
} rftc_sens_llops_t;

typedef struct rftc_second_order_coeff_s
{
  float a0;
  float a1;
  float a2;
} rftc_second_order_coeff_t;


/* Sensor operations struct
   contains function pointer setup at runtime to access the MAC's
   sensor capabilities */
typedef struct rftc_sens_ops {
    int (*ReadPAPower)(int *forwardPAPower, unsigned int *pAdcVal,unsigned short fFlags);
    int (*ReadRevRfPower)(int *reverseRfPower, unsigned int *pAdcVal);  
    int (*ReadTempPA)(int *tempPA, unsigned int *pAdcVal);
    int (*GetSecondOrderResult)(unsigned int input, int scale, rftc_second_order_coeff_t *coeff, int *result);

    int (*CheckAntSenseAgainstThreshold)(void);
    int (*CheckTempAmbientAgainstThreshold)(void);
    int (*CheckTempPaAgainstThresholds)(void);
    int (*CheckTempXcvrAgainstThreshold)(void);
    int (*CheckTemperatures)(void);
    int (*CheckRevRfPowerAgainstThreshold)(void);
    int (*CheckFwdRfPowerAgainstThreshold)(int flags);
    int (*AntCheck)(void);
	
    int (*PaBiasCurrentDACControl)(int flags);
    
    int (*UpdateSensorCoeff)(void);

    rftc_second_order_coeff_t rffwdpower;
    rftc_second_order_coeff_t rfrevpower;
 
    double ffwdpower_tempcomp_c0;
    double ffwdpower_tempcomp_c1;
    double ffwdpower_freqcomp_c0;
    double ffwdpower_freqcomp_c1;
    int lastXcvrTemp;

    rftc_sens_llops_t llops;
} rftc_sens_ops_t;


/* rftc sensor function prototypes - see details function docs in macadc.c*/
extern int rftcsens_init(struct macops* themacops);


#endif /* H_RFTC_SENSORS_H */
