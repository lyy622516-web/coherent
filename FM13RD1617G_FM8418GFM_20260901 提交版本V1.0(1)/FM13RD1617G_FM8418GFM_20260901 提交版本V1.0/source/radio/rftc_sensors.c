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
#include <math.h>
#include <macadc.h>	/* adcs available on the MAC MCU */
#include <rftc_sir.h>
#include <rftc_chanctl.h>

static struct macops* rftcsens_macops;

int rftcsens_getq7p24coeff(unsigned int vreg, float *coeff);

/***************************************************************************
 *  NAME: rftcsens_getsecondorderresult
 *
 *  DESC: Converts input value based on coefficients
 *
 *  Returns on success:
 *  0
 *
 ****************************************************************************/
int rftcsens_getsecondorderresult(unsigned int input, int scale, rftc_second_order_coeff_t *coeff, int *result)
{
    float convertValue = 0;

    if ( coeff->a2 != 0 )
    {
        convertValue = coeff->a2 * input * input;
    }

    convertValue += coeff->a1 * input + coeff->a0;

    convertValue = scale * convertValue;

    *result =(int)convertValue;

    return(0);
}


int rftcsens_readpafwdpower(int *fwdPwrPA,unsigned int *pAdcValPA,unsigned short fFlags) {
    int retVal;

    *fwdPwrPA = *pAdcValPA = 0;

    if (fFlags & RFTC_RDPAPWR_FLAG_HPREAD) {
        if ((retVal = macadc_readchan_hp(MAC_ADC_RF_FWDPWR,pAdcValPA)) != 0) {
            return(retVal);
        }
    } else {
        if ((retVal = macadc_readchan(MAC_ADC_RF_FWDPWR,pAdcValPA)) != 0) {
            return(retVal);
        }
    }

    /*  y = -1E-06x2 + 0.0214x - 10.645   #7*/
//    *fwdPwrPA = (int)(float)(10.0 * ((-0.000001* (*pAdcValPA * *pAdcValPA)) +
//                                     (0.0214 * (*pAdcValPA)) -
//                                     10.645 )
//                            );

    /*  y = -1E-06x2 + 0.0213x - 12.22   0x573EA  0xF3C7AE14 #14*/
//    *fwdPwrPA = (int)(float)(10.0 * ((-0.000001* (*pAdcValPA * *pAdcValPA)) +
//                                     (0.0213 * (*pAdcValPA)) -
//                                     12.22 )
//                            );

#if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
    *fwdPwrPA = rftcsens_macops->rftc.sens.llops.dbmval_fwdpwrdet_lut[*pAdcValPA];
#else
    *fwdPwrPA = (int)(float)(10.0 * ((rftcsens_macops->rftc.sens.rffwdpower.a2 * (*pAdcValPA * *pAdcValPA)) +
                                     (rftcsens_macops->rftc.sens.rffwdpower.a1 * (*pAdcValPA)) +
                                     rftcsens_macops->rftc.sens.rffwdpower.a0 )
                            );
//    *fwdPwrPA = (int)(float)(10.0 * ((rftcsens_macops->rftc.sens.rffwdpower.a1 * (*pAdcValPA)) +
//                                     rftcsens_macops->rftc.sens.rffwdpower.a0 )
//                            );
//		rftcsens_macops->dbg.pr_ser("rftcsens_macops->rftc.sens.rffwdpower.a2:%f\r\n",rftcsens_macops->rftc.sens.rffwdpower.a2);
//		rftcsens_macops->dbg.pr_ser("rftcsens_macops->rftc.sens.rffwdpower.a1:%f\r\n",rftcsens_macops->rftc.sens.rffwdpower.a1);
//		rftcsens_macops->dbg.pr_ser("rftcsens_macops->rftc.sens.rffwdpower.a0:%f\r\n",rftcsens_macops->rftc.sens.rffwdpower.a0);
#endif // if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
    return(retVal);
}

/***************************************************************************
 *  NAME: rftcsens_readcompensatedpapower
 *
 *  DESC: Reads the PA RF power sensor, then makes adjustments for temperature
 *        and the frequency of the carrier wave in the reporting of the RF
 *        power level (no compensation is made to the raw ADC value).
 *
 * supposed to be returned in 0.1dBm increments.
 *
 *  INPUTS:
 *      fFlags (may be ORed together):
 *              RFTC_RDPAPWR_FLAG_HPREAD:
 *                      channel was not enabled already (about 50usec in debug builds)
 *              RFTC_RDPAPWR_FLAG_TEMPCOMP:
 *                      channel was enabled already (4usec faster)
 *              RFTC_RDPAPWR_FLAG_FREQCOMP:
 *                      do not perform frequency compensation (useful when CW is not on)
 *
 *  Returns on success:
 *  0
 *
 *  Returns on failure:
 *  -1
 ****************************************************************************/
int rftcsens_readcompensatedpapower(int *pFwdPwrPA,unsigned int *pAdcValPA,unsigned short fFlags) {
    int retVal;

    *pFwdPwrPA = *pAdcValPA = 0;
    double errorT=0.0;
    double errorF=0.0;

    // Just call the uncompensated version of the function to start
    if ((retVal = rftcsens_readpafwdpower(pFwdPwrPA,pAdcValPA,fFlags)) != 0) {
        return(retVal);
    }

    // Now see how much compensation to apply
    if (fFlags & RFTC_RDPAPWR_FLAG_FREQCOMP) {
        /* The frequency compensation coefficients have the following meanings:
         * themacops->rftc.sens.ffwdpower_freqcomp_c0:
         *      y-intercept on the dB_of_error-vs-freq_in_MHz curve, in units of 1E-3 dB
         * themacops->rftc.sens.ffwdpower_freqcomp_c1
         *      slope on the dB_of_error-vs-freq_in_MHz curve, in units of 1E-6 dB/MHz
         * These coefficients are both doubles.
         *
         * So the error in dB can be computed as follows:
         *
         *      errorF = slope * frequency + y-intercept
         *
         * or, with units listed in parenthesis:
         *
         *      errorF(dB) = (slope(dB/MHz) * frequency(MHz)) + y-intercept(dB)
         *
         */
        /* Compute frequency induced error */
        errorF = rftcsens_macops->rftc.sens.ffwdpower_freqcomp_c1 * rftcsens_macops->rftc.api.pllOutputFreqKhz * 0.001;
        errorF += rftcsens_macops->rftc.sens.ffwdpower_freqcomp_c0;
    }

    // Now see how much compensation to apply
    if (fFlags & RFTC_RDPAPWR_FLAG_TEMPCOMP) {
        /* The temperature compensation coefficients have the following meanings:
         * themacops->rftc.sens.ffwdpower_tempcomp_c0:
         *      y-intercept on the dB_of_error-vs-temp_in_degreesC curve, in units of 1E-3 dB
         * themacops->rftc.sens.ffwdpower_tempcomp_c1
         *      slope on the dB_of_error-vs-temp_in_degreesC curve, in units of 1E-3 dB/degreesC
         * These coefficients are both doubles
         *
         * So the error in dB can be computed as follows:
         *
         *      errorT = slope * xcvrtemp + y-intercept
         *
         * or, with units listed in parenthesis:
         *
         *      errorF(dB) = (slope(dB/degreesC) * xcvrTemp(degreesC) + y-intercept(dB)
         *
         */
        /* Compute frequency induced error */
        errorT = rftcsens_macops->rftc.sens.ffwdpower_tempcomp_c1 * rftcsens_macops->rftc.sens.lastXcvrTemp;
        errorT += rftcsens_macops->rftc.sens.ffwdpower_tempcomp_c0;
    }
    // *pFwdPwrPA is in 0.1dBm units. The errorF and errorT components
    // are in 1dB units, so they need to be multiplied by 10 before
    // being subtracted.
    *pFwdPwrPA -= (10 * (errorF + errorT));

    return(retVal);
}

int rftcsens_readrfrevpower(int *rfRevPwr,unsigned int *pAdcValPA) {
    int retVal;

    *rfRevPwr = *pAdcValPA = 0;

    if ((retVal = macadc_readchan_hp(MAC_ADC_RF_REVPWR,pAdcValPA)) != 0) {
        return(retVal);
    }

    retVal = rftcsens_macops->rftc.sens.GetSecondOrderResult(*pAdcValPA,SECOND_ORDER_SCALER_RFREVPOWER,
             &rftcsens_macops->rftc.sens.rfrevpower,rfRevPwr);

    return(retVal);
}

int rftc_ant_chk(void)
{
    int retval = 0;
    unsigned int ant_port;
    unsigned short temp_scaling[4];
    rftcsens_macops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);
    rftcsens_macops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x1F1F);
    retval = rftc_sir_runcoarsefullscan(rftcsens_macops, 3, 5);
    if(retval != 0) return retval;
    rftcsens_macops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &temp_scaling[0]);
    rftcsens_macops->dbg.pr_ser("temp_scaling[0] = 0x%x\r\n",temp_scaling[0]);
    if(temp_scaling[0] != 0x1F1F)
    {
        rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_ANT_STA_CHK, &ant_port);
        ant_port = ant_port | (1<<protsched_state.curr_ant_idx);
        rftcsens_macops->hostif.loc_wr_reg(HST_RFTC_ANT_STA_CHK, ant_port);
        return retval;
    }
    rftcsens_macops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x0F0F);
    retval = rftc_sir_runcoarsefullscan(rftcsens_macops, 3, 5);
    if(retval != 0) return retval;
    rftcsens_macops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &temp_scaling[1]);
    rftcsens_macops->dbg.pr_ser("temp_scaling[1] = 0x%x\r\n",temp_scaling[1]);
    if(temp_scaling[1] != 0x0F0F)
    {
        rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_ANT_STA_CHK, &ant_port);
        ant_port = ant_port | (1<<protsched_state.curr_ant_idx);
        rftcsens_macops->hostif.loc_wr_reg(HST_RFTC_ANT_STA_CHK, ant_port);
        return retval;
    }
    rftcsens_macops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x1F0F);
    retval = rftc_sir_runcoarsefullscan(rftcsens_macops, 3, 5);
    if(retval != 0) return retval;
    rftcsens_macops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &temp_scaling[2]);
    rftcsens_macops->dbg.pr_ser("temp_scaling[2] = 0x%x\r\n",temp_scaling[2]);
    if(temp_scaling[2] != 0x1F0F)
    {
        rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_ANT_STA_CHK, &ant_port);
        ant_port = ant_port | (1<<protsched_state.curr_ant_idx);
        rftcsens_macops->hostif.loc_wr_reg(HST_RFTC_ANT_STA_CHK, ant_port);
        return retval;
    }
    rftcsens_macops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x0F1F);
    retval = rftc_sir_runcoarsefullscan(rftcsens_macops, 3, 5);
    if(retval != 0) return retval;
    rftcsens_macops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &temp_scaling[3]);
    rftcsens_macops->dbg.pr_ser("temp_scaling[3] = 0x%x\r\n",temp_scaling[3]);
    if(temp_scaling[3] != 0x0F1F)
    {
        rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_ANT_STA_CHK, &ant_port);
        ant_port = ant_port | (1<<protsched_state.curr_ant_idx);
        rftcsens_macops->hostif.loc_wr_reg(HST_RFTC_ANT_STA_CHK, ant_port);
        return retval;
    }
    else
    {
        rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_ANT_STA_CHK, &ant_port);
        ant_port = ant_port & (~(1<<protsched_state.curr_ant_idx));
        rftcsens_macops->hostif.loc_wr_reg(HST_RFTC_ANT_STA_CHK, ant_port);
        rftcsens_macops->dbg.pr_ser("ant_port = 0x%x\r\n",ant_port);
        return(-1);
    }
}
/******************************************************************************
 * NAME:    rftcsens_checkrevrfpoweragainstthreshold
 * DESC:    This function checks the RF reverse power detector against the
 *          threshold, and updates the corresponding host registers.
 *
 * USES:    Uses the following MAC virtual registers:
 *              MAC_RFTC_REVPWRLEV
 *              MAC_RFTC_PWRLEV
 *              HST_RFTC_REVPWRLEVTHRSH
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftcsens_checkrevrfpoweragainstthreshold() {
    int rfRevPowerLevel;
    int vregRfFwdPowerLevel;
    int vregRfRevPowerLevelThrsh;
    unsigned int adcVal;
    int retval=0;

    if ((retval = rftcsens_macops->rftc.sens.ReadRevRfPower(&rfRevPowerLevel,&adcVal)) != 0) {
        /* return without corrupting macerrno */
        return(retval);
    }
    rftcsens_macops->dbg.pr_ser("rfRevPowerLevel = %d\r\n",rfRevPowerLevel);

    /* Now write this value to the host virtual register */
    if ((retval = rftcsens_macops->hostif.loc_wr_reg(MAC_RFTC_REVPWRLEV, rfRevPowerLevel)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    /* Now compare the values to the thresholds (in the host interface) to see
     * if we've exceeded any
     */
    if ((retval = rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_REVPWRTHRSH, (unsigned int *)&vregRfRevPowerLevelThrsh)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }
    if ((retval = rftcsens_macops->hostif.loc_rd_reg(MAC_RFTC_PAPWRLEV, (unsigned int *)&vregRfFwdPowerLevel)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    rftcsens_macops->dbg.pr_ser("vregRfFwdPowerLevel = %d\r\n",vregRfFwdPowerLevel);
    rftcsens_macops->dbg.pr_ser("vregRfRevPowerLevelThrsh = %d\r\n",vregRfRevPowerLevelThrsh);
    if ((vregRfFwdPowerLevel - rfRevPowerLevel) < vregRfRevPowerLevelThrsh) {
        rftcsens_macops->csm.SetMacErrorDiags(vregRfFwdPowerLevel,rfRevPowerLevel,vregRfRevPowerLevelThrsh);
        macerrno = RFTC_ERR_REVPWRLEVTOOHIGH;
        return(-1);
    }
    return(0);
}

/******************************************************************************
 * NAME:    rftcsens_checkfwdrfpoweragainstthreshold
 * DESC:    This function checks the RF forward detector against the
 *          threshold, and updates the corresponding host registers.
 *
 * USES:    Uses the following MAC virtual registers:
 *              HST_TEST_RFPOWER
 *              HST_ANT_DESC_RFPOWER
 *              MAC_RFTC_PAPWRLEV
 *              HST_RFTC_FWDPWRTHRSH
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftcsens_checkfwdrfpoweragainstthreshold(int flags) {
    int retval = 0;
    unsigned int vreg;
    int requestedPowerLevel;
    int actualPowerLevel;
    int thresholdValue;
    int deltaPowerLevel;

    if ( flags & RFTC_CWON_FLAG_USE_TEST_RFPOWER )
    {
        retval |= rftcsens_macops->hostif.loc_rd_reg(HST_TEST_RFPOWER,&vreg);
    }
    else
    {
        retval |= rftcsens_macops->hostif.loc_rd_reg(HST_ANT_DESC_RFPOWER,&vreg);
    }
    requestedPowerLevel = (int)vreg;

    retval |= rftcsens_macops->hostif.loc_rd_reg(MAC_RFTC_PAPWRLEV,&vreg);
    actualPowerLevel = (int)vreg;
    retval |= rftcsens_macops->hostif.loc_rd_reg(HST_RFTC_FWDPWRTHRSH,&vreg);
    thresholdValue = (int)vreg;

    if ( retval != 0 )
    {
        return(retval);
    }

    deltaPowerLevel = (requestedPowerLevel > actualPowerLevel) ?
                      (requestedPowerLevel - actualPowerLevel) :
                      (actualPowerLevel - requestedPowerLevel);

    if (deltaPowerLevel > thresholdValue)
    {
        rftcsens_macops->csm.SetMacErrorDiags(requestedPowerLevel,actualPowerLevel,thresholdValue);
        macerrno = RFTC_ERR_FWDPWRLEVERROR;
        return(-1);
    }

    return(0);
}

#if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
/******************************************************************************
 * NAME:    rftcsens_popFwdPwrDetLUT
 * DESC:    This function simply populates a lookup table that maps the ADC
 *          values read from the forward power detector (10-bit ADC) to the
 *          corresponding dBm values.
 *          This function uses the coefficients stored in the macops->rftc.sens
 *          structure, and the same math present in the rftcsens_readpafwdpower()
 *          function to build the table. This allows the rftcsens_readpafwdpower()
 *          to be reduced to a table-loolup, at the expense of a large lookup
 *          table.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftcsens_popFwdPwrDetLUT() {
    int retval = 0;
    unsigned short adcValPA;
    int dBmValFwdPwrPA;

    for (adcValPA=0; adcValPA < 1024; adcValPA++) {
        retval = rftcsens_macops->rftc.sens.GetSecondOrderResult(adcValPA,SECOND_ORDER_SCALER_RFFWDPOWER,
                 &rftcsens_macops->rftc.sens.rffwdpower,&dBmValFwdPwrPA);
        rftcsens_macops->rftc.sens.llops.dbmval_fwdpwrdet_lut[adcValPA] = dBmValFwdPwrPA;
    }

    return(retval);
}
#endif // if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)

/******************************************************************************
 * NAME:    rftcsens_updatesensorcoeff
 * DESC:    This function can be used to populate any of the sensor lookup
 *          tables. For those sensors that use MAC Vregs for conversion
 *          coefficients, the table values cannot be known a priori, so they
 *          need to be populated at runtime (or at least boot time).
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftcsens_updatesensorcoeff() {

    int retVal = 0;

    /* Copy coefficients from the MAC virtual regs to local memory copy */
    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFFWDPWR_A2,&rftcsens_macops->rftc.sens.rffwdpower.a2);
    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFFWDPWR_A1,&rftcsens_macops->rftc.sens.rffwdpower.a1);
    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFFWDPWR_A0,&rftcsens_macops->rftc.sens.rffwdpower.a0);

    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFREVPWR_A2,&rftcsens_macops->rftc.sens.rfrevpower.a2);
    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFREVPWR_A1,&rftcsens_macops->rftc.sens.rfrevpower.a1);
    retVal |= rftcsens_getq7p24coeff(HST_RFTC_CAL_RFREVPWR_A0,&rftcsens_macops->rftc.sens.rfrevpower.a0);

    if (retVal != 0)
    {
        return(retVal);
    }

#if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)
    if ((retVal = rftcsens_popFwdPwrDetLUT()) != 0) {
        return(retVal);
    }
#endif // if defined(RFTC_SENS_USELUT_FWDPWRDETCALC)

    return(retVal);
}

/******************************************************************************
 * NAME:    rftcsens_getq7p24coeff
 * DESC:    This function will get a coeff from a vreg in Q7.24 format.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftcsens_getq7p24coeff(unsigned int vreg, float *coeff)
{
    int retVal = 0;
    unsigned int read= 0;

    retVal = rftcsens_macops->hostif.loc_rd_reg(vreg, &read);

    *coeff = Q7P24_TO_FLOAT(read);

    return(retVal);
}

/***************************************************************************
 *  NAME: rftcsens_noop*
 *
 *  DESC: Dummy functions that just return success
 *
 *  RETURNS: 0
 ***************************************************************************/
int rftcsens_noop0(void) {
    return(0);
}
int rftcsens_noop1(int *dummy0,unsigned int *dummy1) {
    *dummy0 = 0;
    *dummy1 = 0;
    return(0);
}
int rftcsens_noop2(unsigned int *dummy0,unsigned int *dummy1) {
    *dummy0 = 0;
    *dummy1 = 0;
    return(0);
}
int rftcsens_noop3(int *dummy0,unsigned int *dummy1,unsigned short dummy2) {
    *dummy0 = 0;
    *dummy1 = 0;
    return(0);
}
int rftcsens_noop4(int dummy0) {
    return(0);
}
int rftcsens_noop5(struct macops * dummy0) {
    return(0);
}

int rftcsens_hw_install_opthndlrs() {
    int retVal=0;
    oemcfg_hwopt0_t oem_hwoptions0;
    oemcfg_hwopt2_t oem_hwoptions2;
    unsigned int oem_hwoptions_format;

    /* Read the relevant configurable hardware options
     * from the OEMCfg area (flash).
     */
    if( (retVal = rftcsens_macops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS_FORMAT, &oem_hwoptions_format )) != 0 ) {
        return(retVal);
    }

    if (oem_hwoptions_format == 0) {
        if( (retVal = rftcsens_macops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS0, &oem_hwoptions0.raw )) != 0 ) {
            return(retVal);
        }

        if( (retVal = rftcsens_macops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS2, &oem_hwoptions2.raw )) != 0 ) {
            return(retVal);
        }

        switch (oem_hwoptions0.format0.antenna_res_sense_option) {
        case 0:
            /* Use default handler */
            break;
        case 1:
            // Disabling antenna-sense resistor based on OEMCfg setting
            //rftcsens_macops->rftc.sens.ReadAntSense = rftcsens_noop2;
            //rftcsens_macops->rftc.sens.CheckAntSenseAgainstThreshold = rftcsens_noop0;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADANTSENSOPT;
            return(-1);
        }

        switch(oem_hwoptions0.format0.pa_temp_sense_option) {
        case 0:
            /* Use default handler */
            break;
        case 1:
            // Disabling PA temperature-sense based on OEMCfg setting
            //rftcsens_macops->rftc.sens.ReadTempPA = rftcsens_noop1;
            //rftcsens_macops->rftc.sens.CheckTempPaAgainstThresholds = rftcsens_noop0;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADPATEMPOPT;
            return(-1);
        }

        switch(oem_hwoptions0.format0.ambient_temp_sense_option) {
        case 0:
            /* Use default handler */
            break;
        case 1:
            // Disabling ambient temperature-sense based on OEMCfg setting
            //rftcsens_macops->rftc.sens.ReadTempAmbient = rftcsens_noop1;
            //rftcsens_macops->rftc.sens.CheckTempAmbientAgainstThreshold = rftcsens_noop0;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADAMBTEMPOPT;
            return(-1);
        }

        switch(oem_hwoptions0.format0.xcvr_temp_sense_option) {
        case 0:
            /* Use default handler */
            break;
        case 1:
            // Disabling xcvr temperature-sense based on OEMCfg setting
            //rftcsens_macops->rftc.sens.ReadTempXcvr = rftcsens_noop1;
            //rftcsens_macops->rftc.sens.CheckTempXcvrAgainstThreshold = rftcsens_noop0;
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADXCVRTEMPOPT;
            return(-1);
        }

        switch(oem_hwoptions0.format0.fwd_rfpwr_det_option) {
        case 0:
            switch(oem_hwoptions2.format0.fwdpwrdet_compens) {
            case OEMCFG_FWDPWRDET_COMPOPTION_NONE:
                // Use default handler
                break;
            case OEMCFG_FWDPWRDET_COMPOPTION_TEMP + OEMCFG_FWDPWRDET_COMPOPTION_FREQ:
                // Use temp/frequency compensation
                //rftcsens_macops->rftc.sens.ReadPAPower = rftcsens_readcompensatedpapower;
                break;
            default:
                macerrno = RFTC_ERR_HWOPT_BADFWDPWRCOMPOPT;
                return(-1);
            }
            break;
        case 1:
        case 2:
            // Disabling forward RF power detector based on OEMCfg setting
//            rftcsens_macops->rftc.sens.ReadPAPower = rftcsens_noop3;
//            rftcsens_macops->rftc.sens.CheckRevRfPowerAgainstThreshold = rftcsens_noop0;
//            rftcsens_macops->rftc.sens.CheckFwdRfPowerAgainstThreshold = rftcsens_noop4;

            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADFWDPWROPT;
            return(-1);
        }

        switch(oem_hwoptions0.format0.rev_rfpwr_det_option) {
        case 0:
            /* Use default handler */

            break;
        case 1:
            // Disabling reverse RF power detector based on OEMCfg setting
            rftcsens_macops->rftc.sens.ReadRevRfPower = rftcsens_noop1;
            rftcsens_macops->rftc.sens.CheckRevRfPowerAgainstThreshold = rftcsens_noop0;
            rftcsens_macops->rftc.sens.AntCheck = rftcsens_noop0;
            break;
        case 2:
            rftcsens_macops->rftc.sens.ReadRevRfPower = rftcsens_noop1;
            rftcsens_macops->rftc.sens.CheckRevRfPowerAgainstThreshold = rftcsens_noop0;
            rftcsens_macops->rftc.sens.AntCheck = rftc_ant_chk;
            break;

        default:
            macerrno = RFTC_ERR_HWOPT_BADREVPWROPT;
            return(-1);
        }

        switch(oem_hwoptions2.format0.pa_current_dac_control) {
        case 0:
            break;
        case 1:
            break;
        default:
            macerrno = RFTC_ERR_HWOPT_BADPABIASDACCTL;
            return(-1);
        }

    } else {
        macerrno = RFTC_ERR_UNREC_HWOPTFORMAT;
        return(-1);
    }
    return(0);
}

int rftcsens_init(struct macops* themacops) {
    int retVal;
    unsigned int fwdpower_tempcomp_c0 = 0;
    unsigned int fwdpower_tempcomp_c1 = 0;
    unsigned int fwdpower_freqcomp_c0 = 0;
    unsigned int fwdpower_freqcomp_c1 = 0;

    retVal = 0;

    rftcsens_macops = themacops;

    /* setup the debug operations struct in themacops
       Note that these are always set even if debug serial is disabled - because
       code could still have calls to these functions */
    themacops->rftc.sens.ReadPAPower = rftcsens_readpafwdpower;
    themacops->rftc.sens.ReadRevRfPower = rftcsens_readrfrevpower;

    themacops->rftc.sens.GetSecondOrderResult = rftcsens_getsecondorderresult;
//    themacops->rftc.sens.lastXcvrTemp = 0;

    themacops->rftc.sens.UpdateSensorCoeff = rftcsens_updatesensorcoeff;
    themacops->rftc.sens.CheckRevRfPowerAgainstThreshold = rftcsens_checkrevrfpoweragainstthreshold;
    themacops->rftc.sens.CheckFwdRfPowerAgainstThreshold = rftcsens_checkfwdrfpoweragainstthreshold;
    themacops->rftc.sens.AntCheck = rftc_ant_chk;

    /* Now install non-default handlers if needed. */
    if ((retVal = rftcsens_hw_install_opthndlrs()) != 0) {
        return(retVal);
    }

    /* Update Sensor Coeff and populate associated LUTs */
    if ((retVal = themacops->rftc.sens.UpdateSensorCoeff()) != 0) {
        return(retVal);
    }

    /* read the RF forward power temperature compensation coefficients non-volatile memory. */
    if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_RFCAL_FWDPWRTEMPCOMP_C0, &fwdpower_tempcomp_c0 )) != 0 ) {
        return(retVal);
    }
    if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_RFCAL_FWDPWRTEMPCOMP_C1, &fwdpower_tempcomp_c1 )) != 0 ) {
        return(retVal);
    }

    /* read the RF forward power frequency compensation coefficients non-volatile memory. */
    if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_RFCAL_FWDPWRFREQCOMP_C0, &fwdpower_freqcomp_c0 )) != 0 ) {
        return(retVal);
    }
    if( (retVal = themacops->oemcfg.local_read( OEMCFGADDR_RFCAL_FWDPWRFREQCOMP_C1, &fwdpower_freqcomp_c1 )) != 0 ) {
        return(retVal);
    }

    // Get the temperature compensation coefficients
    if (fwdpower_tempcomp_c0 & 0x80000000) {
        fwdpower_tempcomp_c0 &= ~0x80000000;
        themacops->rftc.sens.ffwdpower_tempcomp_c0 = -0.001 * fwdpower_tempcomp_c0;
    } else {
        themacops->rftc.sens.ffwdpower_tempcomp_c0 = 0.001 * fwdpower_tempcomp_c0;
    }

    if (fwdpower_tempcomp_c1 & 0x80000000) {
        fwdpower_tempcomp_c1 &= ~0x80000000;
        themacops->rftc.sens.ffwdpower_tempcomp_c1 = -0.001 * fwdpower_tempcomp_c1;
    } else {
        themacops->rftc.sens.ffwdpower_tempcomp_c1 = 0.001 * fwdpower_tempcomp_c1;
    }

    // Get the frequency compensation coefficients
    if (fwdpower_freqcomp_c0 & 0x80000000) {
        fwdpower_freqcomp_c0 &= ~0x80000000;
        themacops->rftc.sens.ffwdpower_freqcomp_c0 = -0.001 * fwdpower_freqcomp_c0;
    } else {
        themacops->rftc.sens.ffwdpower_freqcomp_c0 = 0.001 * fwdpower_freqcomp_c0;
    }

    if (fwdpower_freqcomp_c1 & 0x80000000) {
        fwdpower_freqcomp_c1 &= ~0x80000000;
        themacops->rftc.sens.ffwdpower_freqcomp_c1 = -0.000001 * fwdpower_freqcomp_c1;
    } else {
        themacops->rftc.sens.ffwdpower_freqcomp_c1 = 0.000001 * fwdpower_freqcomp_c1;
    }

    return retVal;
}

#if FM8418_BOARD == 1
int rftcsens_sp4t(struct macops* themacops)
{
    int retVal = 0;
    unsigned int AdcVal[5] = {0};
    int minVal = 0x0ffffff, Index = 0;

#define TV1  GPIO_PIN_13 
#define TV2  GPIO_PIN_0
#define TV3  GPIO_PIN_1

    //themacops->rftc.adc.EnableChannel(MAC_ADC_RF_REVPWR);
    //themacops->cpu.delay_us(100);
    for(int i = 0; i < 5; i++)
    {
      themacops->cpu.wr_gpio(GPIOB, TV1, (i & 0x1));
      themacops->cpu.wr_gpio(GPIOC, TV2, (i & 0x2));
      themacops->cpu.wr_gpio(GPIOC, TV3, (i & 0x4));
      themacops->cpu.delay_us(1);
      
      if ((retVal = macadc_readchan_hp(MAC_ADC_RF_REVPWR, &AdcVal[i])) != 0) {
          return(retVal);
      }
      
      //printf("sp4tVal%d = %d\n", i, AdcVal[i]);
      if( AdcVal[i] < minVal)
      {
        minVal = AdcVal[i];
        Index = i;
      }
    }
    //themacops->rftc.adc.DisableChannel(MAC_ADC_RF_REVPWR);
    
    themacops->cpu.wr_gpio(GPIOB, TV1, (Index & 0x1));
    themacops->cpu.wr_gpio(GPIOC, TV2, (Index & 0x2));
    themacops->cpu.wr_gpio(GPIOC, TV3, (Index & 0x4));
    themacops->cpu.delay_us(10);
    
    return(retVal);
}
#endif
