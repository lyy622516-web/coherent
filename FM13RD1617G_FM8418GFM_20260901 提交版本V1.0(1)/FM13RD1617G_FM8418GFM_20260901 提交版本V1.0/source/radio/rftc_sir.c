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
#include "dsp.h"
#include "rftc_sir.h"
#include "rftc_chanctl.h"

#define FIR_TEST 1
#define SIR_INPUT_SEL 0x9000    //FIR
//#define SIR_INPUT_SEL 0x8000    //CIC

const int16_t sirCoeff[84] = {
    3,      1,     -2,     -8,    -17,    -27,    -34,    -34,    -23,
    3,     40,     81,    117,    131,    112,     52,    -47,   -166,
    -278,   -347,   -339,   -231,    -26,    249,    533,    750,    818,
    679,    310,   -250,   -902,  -1497,  -1856,  -1807,  -1227,    -70,
    1605,   3636,   5778,   7742,   9243,  10056,  10056,   9243,   7742,
    5778,   3636,   1605,    -70,  -1227,  -1807,  -1856,  -1497,   -902,
    -250,    310,    679,    818,    750,    533,    249,    -26,   -231,
    -339,   -347,   -278,   -166,    -47,     52,    112,    131,    117,
    81,     40,      3,    -23,    -34,    -34,    -27,    -17,     -8,
    -2,      1,      3
};

extern unsigned short rxFirCoeff[84];


static rftc_xcvrregs_t sir_operation_regs[] = {
    {0x0C62, 0x000F}, /* Rx wait */
    {0x0C63, 0xFFFF}, /* Rx timeout */
    {0x0C64, 0xFFF0}, /* Rx length I */
    {0x0C65, 0xFFF0}, /* Rx length Q */
    {0x0C20, 0x073B}, /* Rx enbale */
    {0x0C32, 0x3840}, /* Rx scr */
    {0x0C34, 0x011F}, /* dcoc2 */
    {0x0C60, 0x0000}, /* DF control */
    {0x0C92, 0xF02A}, /* sjc time */    //0x802A
    {0x0C93, 0x0000}, /* sjc origin */
    {0x0C94, 0x0000}, /* sjc bias offset */
    {0x0C9F, 0x0201}, /* sjc sample */
    {0x0C9C, 0x0000}, /* sjc step */
    {0x0D00, 0xEF10}, //0xED10 0xEC20
    {0x0D01, 0x0F48}  //0x0F48 0x1F48
};

#define SIR_XCVR_MODIFIED_REGISTERS_COUNT  (sizeof(sir_operation_regs) / sizeof(rftc_xcvrregs_t))

static rftc_xcvrregs_t sir_orignal_regs[SIR_XCVR_MODIFIED_REGISTERS_COUNT];


// FM13RD sir init
int rftc_sir_init(struct macops* themacops)
{
    int retval = 0;
    int i;

    for(i = 0; i < SIR_XCVR_MODIFIED_REGISTERS_COUNT; i++)
    {
        sir_orignal_regs[i].address = sir_operation_regs[i].address;
        themacops->FM13RDif.rd_reg(sir_orignal_regs[i].address, &(sir_orignal_regs[i].data));
        themacops->FM13RDif.wr_reg(sir_operation_regs[i].address, sir_operation_regs[i].data);
    }
    //themacops->FM13RDif.wr_regs(FM13RD_REG_FIR_COEFF, (uint16_t *)sirCoeff, 32);
    for(i = 0; i < 42; i++) {
        themacops->FM13RDif.rd_reg(FM13RD_REG_FIR_COEFF + i, &rxFirCoeff[i]);
        themacops->FM13RDif.wr_reg(FM13RD_REG_FIR_COEFF + i, sirCoeff[i]);
    }
    return retval;
}

int rftc_sir_deinit(struct macops* themacops)
{
    int i;

    for(i = 0; i < SIR_XCVR_MODIFIED_REGISTERS_COUNT; i++)
    {
//        if(sir_orignal_regs[i].address == 0x0C99) continue;
//        if(sir_orignal_regs[i].address == 0x0C3B) continue;
        themacops->FM13RDif.wr_reg(sir_orignal_regs[i].address, sir_orignal_regs[i].data);
    }

    return 0;
}

int rftc_sir_runcoarsefullscan(struct macops* themacops, unsigned char step_size, unsigned char scan_size)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short intFlag1;

    SIR_STEP_CFG_REG_t regStepCfg = {0};

    step_size &= 0x1f;
    scan_size &= 0x3f;
    regStepCfg.fld.ctune_step_size = step_size;
    regStepCfg.fld.ctune_scan_size = scan_size;

    themacops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG1, 0xFFFF);

    /* Setup full scan, sir origin set to (0,0) after call rftc_sir_init() */
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_STEP, regStepCfg.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0x0737); // external lo
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x377); // tx_en rx_en //ÐÂÔö
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, SIR_INPUT_SEL | 0x200); // start scan 0x9200

    themacops->cpu.get_lltimer(&startTickCnt);

    intFlag1 = 0;
    while(((intFlag1 & 0x200) == 0) && (themacops->cpu.diff_ms(startTickCnt) < 300))
    {
        themacops->cpu.delay_us(200);
        themacops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG1, &intFlag1);
    }
    if((intFlag1 & 0x200) == 0)
    {
        retval = -1;
    }

    return retval;
}

int rftc_sir_run3by3matrixscan(struct macops* themacops)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned short intFlag1;

    SIR_STEP_CFG_REG_t regStepCfg = {0};
    SIR_SCALING_OUT_REG_t regScalingOut = {0};

    regStepCfg.fld.ftune_scan_size = 6;  //1  6

    themacops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG1, 0xFFFF);

    /* get coarse scan scaling out */
    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &regScalingOut.raw);

    /* set sir origin */
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, regScalingOut.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_STEP, regStepCfg.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, SIR_INPUT_SEL | 0x100);  // start scan 0x9100

    themacops->cpu.get_lltimer(&startTickCnt);
    intFlag1 = 0;
    while(((intFlag1 & 0x200) == 0) && (themacops->cpu.diff_ms(startTickCnt) < 300))
    {
        themacops->cpu.delay_us(200);
        themacops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG1, &intFlag1);
    }
    if((intFlag1 & 0x200) == 0)
    {
        retval = -1;
    }

    return retval;
}

int rftc_sir_pre_algo(struct macops* themacops)
{
    int retval = 0;

    /* clear fifo */
//    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8044);
//    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_RXFIF0, 0x8000);
//    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0044);

    rftc_sir_init(themacops);

    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x177);
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, SIR_INPUT_SEL | 0x400); // init , get base  0x9400

    themacops->cpu.delay_us(200);

    return retval;
}

int rftc_sjc_manual_override(struct macops* themacops, unsigned short value, unsigned int *config)
{
    int retval = 0;
    
    char scaleI, scaleQ;
    unsigned short reg98, reg99;

    scaleI = value & 0x3F;
    scaleQ = (value >> 8) & 0x3F;
    if (value & 0x40) { 
        reg98 = ((scaleI >> 2) << 12) | (scaleI << 6);
    }
    else {
        reg98 = ((scaleI >> 2) << 12) | (scaleI << 0);
    }

    if (value & 0x4000) {
        reg99 = ((scaleQ >> 2) << 12) | (scaleQ << 6);
    }
    else {
        reg99 = ((scaleQ >> 2) << 12) | (scaleQ << 0);
    }

    *config = (reg99 << 16) | reg98;
    
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, 0x6)) != 0) {
        return retval;
    }
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CAP_MO, reg98)) != 0) {
        return retval;
    }
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_BIAS_MO, reg99)) != 0) {
        return retval;
    }
    
    return retval;
}

int rftc_sir_runfullalgo(struct macops* themacops)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned int elapsedTime;
    unsigned int config;
    unsigned short scaling;
    unsigned char capI, capQ, biasI, biasQ;
    unsigned short capMO, biasMO;
    themacops->cpu.get_lltimer(&startTickCnt);
    //themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);
    //themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x0000);
    retval = rftc_sir_runcoarsefullscan(themacops, 7, 9);  //3 ,21;  7, 9
    if(retval != 0) return retval;
    rftc_sir_run3by3matrixscan(themacops);
//    themacops->FM13RDif.rd_reg(FM13RD_REG_SJC_CTLI_TUNE, &scaling);
//    themacops->FM13RDif.rd_reg(FM13RD_REG_SJC_CTLQ_TUNE, &scaling);
	
	  //rftc_sjc_manual_override(themacops, 0x4114,&config);
	
    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &scaling);
    themacops->dbg.pr_ser("scalingI = 0x%x\r\n",scaling&0x3F);
	  themacops->dbg.pr_ser("scalingQ = 0x%x\r\n",(scaling>>8) &0x3F);
//    themacops->hostif.loc_wr_reg(HST_RFTC_SJC_EXTERNALLOTHRSH, scaling);
    //themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);

    elapsedTime = themacops->cpu.diff_us(startTickCnt);
	  themacops->dbg.pr_ser("elapsedTime = %d us\r\n",elapsedTime);
//    (void)elapsedTime;
//    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &scaling);
//    themacops->dbg.pr_ser("scaling2 = 0x%x\r\n",scaling);
//    /* write 0x98 0x99 */
//    biasI = scaling & 0xF;
//    biasQ = (scaling>>8) & 0xF;
//    if(scaling & 0x10)   {
//        capI = biasI << 4;
//    }
//    else                 {
//        capI = biasI;
//    }
//    if(scaling & 0x1000) {
//        capQ = biasQ << 4;
//    }
//    else                 {
//        capQ = biasQ;
//    }

//    capMO = capQ<<8|capI;
//    biasMO = biasI<<4|biasQ;
//    biasMO |= 0x300;
//    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CAP_MO, capMO);
//    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_BIAS_MO, biasMO);

    return retval;
}

int rftc_sir_post_algo(struct macops* themacops)
{
    int retval = 0;
#ifdef FIR_TEST
    //themacops->FM13RDif.wr_regs(FM13RD_REG_FIR_COEFF, (uint16_t *)rxFirCoeff, 32);
    for(uint8_t i = 0; i < 42; i++)
    {
        themacops->FM13RDif.wr_reg(FM13RD_REG_FIR_COEFF + i, rxFirCoeff[i]);
    }

#endif
    retval = rftc_sir_deinit(themacops);

    return retval;
}

