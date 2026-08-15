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

extern unsigned char    re_uart_sjc_flag;

//===========LG===============
	  int cnt_scan ;
		int cnt_matrixscan;
//===========LG===============		

const int16_t sirCoeff[64] = {
    -3,     14,     31,     -2,    -50,     -3,     87,     16,
        -139,    -40,    210,     78,   -304,   -137,    427,    222,
        -584,   -345,    786,    519,  -1049,   -768,   1402,   1136,
        -1906,  -1722,   2716,   2795,  -4347,  -5493,  10063,  29180,
        29180,  10063,  -5493,  -4347,   2795,   2716,  -1722,  -1906,
        1136,   1402,   -768,  -1049,    519,    786,   -345,   -584,
        222,    427,   -137,   -304,     78,    210,    -40,   -139,
        16,     87,     -3,    -50,     -2,     31,     14,     -3
    };

extern signed short rxFirCoeff[64];


static rftc_xcvrregs_t sir_operation_regs[] = {
    {0x0C62, 0x000F}, /* Rx wait */
    {0x0C63, 0xFFFF}, /* Rx timeout */
    {0x0C64, 0xFFF0}, /* Rx length I*/
    {0x0C65, 0xFFF0}, /* Rx length Q */
    {0x0C66, 0xFFF0}, /* Rx length M */
    {0x0C20, 0x073B}, /* Rx enbale */
    {0x0C32, 0x3840}, /* Rx scr */
    {0x0C33, 0x0023}, /* dcoc1 */
    {0x0C34, 0x011F}, /* dcoc2 */
    {0x0C3B, 0x0002}, /* rc tune */
//   {0x0C3E, 0x5C70}, /* rc_tune_cap_mo */
//    {0x0C3E, 0x7070}, /* rc_tune_cap_mo *///此处会影响band edge
    {0x0C60, 0x0000}, /* DF control */
    {0x0C92, 0x322A}, /* sir time */ //302A
    {0x0C93, 0x0000}, /* sir origin */
    {0x0C94, 0x0000}, /* sir bias offset */
    {0x0C99, 0x0000}, /* sir bias mo */
    {0x0C9F, 0x0201}, /* sir sample */
    {0x0C9C, 0x01FF}, /* sir step */
    {0x0D00, 0xEB20},
    {0x0D01, 0x1F08},
    //{0x0D31, 0x080A}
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
    themacops->FM13RDif.wr_regs(FM13RD_REG_FIR_COEFF, (uint16_t *)sirCoeff, 32);

    return retval;
}

int rftc_sir_deinit(struct macops* themacops)
{
    int i;

    for(i = 0; i < SIR_XCVR_MODIFIED_REGISTERS_COUNT; i++)
    {
        if(sir_orignal_regs[i].address == 0x0C99) continue;
        if(sir_orignal_regs[i].address == 0x0C3B) continue;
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

    step_size &= 0x7;
    scan_size &= 0xf;
    regStepCfg.fld.ctune_step_size = step_size;
    regStepCfg.fld.ctune_scan_size = scan_size;

    themacops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG1, 0xFFFF);

    /* Setup full scan, sir origin set to (0,0) after call rftc_sir_init() */
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_STEP, regStepCfg.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0x0737); // external lo
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, 0x8200); // start scan

    themacops->cpu.get_lltimer(&startTickCnt);

    intFlag1 = 0;
    while(((intFlag1 & 0x200) == 0) && (themacops->cpu.diff_ms(startTickCnt) < 300))
    {
        themacops->cpu.delay_us(200);
        themacops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG1, &intFlag1);
    }
    if((intFlag1 & 0x200) == 0)
    {
        //retval = -1;
			//cnt_scan=cnt_scan+1;  //=========LG=======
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

    regStepCfg.fld.ftune_scan_size = 1;

    themacops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG1, 0xFFFF);

    /* get coarse scan scaling out */
    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &regScalingOut.raw);

    /* set sir origin */
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, regScalingOut.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_STEP, regStepCfg.raw);

    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, 0x8100);  // start scan

    themacops->cpu.get_lltimer(&startTickCnt);
    intFlag1 = 0;
    while(((intFlag1 & 0x200) == 0) && (themacops->cpu.diff_ms(startTickCnt) < 300))
    {
        themacops->cpu.delay_us(200);
        themacops->FM13RDif.rd_reg(FM13RD_REG_INTFLAG1, &intFlag1);
    }
    if((intFlag1 & 0x200) == 0)
    {
        //retval = -1;
				//cnt_matrixscan=cnt_matrixscan+1;  //=========LG=======
    }

    return retval;
}

int rftc_sir_pre_algo(struct macops* themacops)
{
    int retval = 0;

    /* clear fifo */
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8044);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_RXFIF0, 0x8000);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0044);

    rftc_sir_init(themacops);

    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CSR, 0x8400); // init , get base

    themacops->cpu.delay_us(200);

    return retval;
}

int rftc_sir_runfullalgo(struct macops* themacops)
{
    int retval = 0;
    unsigned int startTickCnt;
    unsigned int elapsedTime;
    unsigned short scaling;
    unsigned char capI, capQ, biasI, biasQ;
    unsigned short capMO, biasMO;

    themacops->cpu.get_lltimer(&startTickCnt);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x80);

    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_ORIGIN, 0x0000);
    retval = rftc_sir_runcoarsefullscan(themacops, 3, 5);
    if(retval != 0) 
			return retval;
    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &scaling);
    themacops->dbg.pr_ser("scaling1 = 0x%x\r\n",scaling);

    rftc_sir_run3by3matrixscan(themacops);
    rftc_sir_run3by3matrixscan(themacops);
    retval = rftc_sir_run3by3matrixscan(themacops);
    if(retval != 0) 
			return retval;

    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0);

    elapsedTime = themacops->cpu.diff_us(startTickCnt);
    (void)elapsedTime;
    themacops->FM13RDif.rd_reg(FM13RD_REG_SCALING_DCMIN, &scaling);
    themacops->dbg.pr_ser("scaling2 = 0x%x\r\n",scaling);
		
		//========LG==============
		if(HW_Host_Parameter.is_sjc_fix == 0)
			scaling = 0;
		//==========LG+=========		
		
    /* write 0x98 0x99 */
    biasI = scaling & 0xF;
    biasQ = (scaling>>8) & 0xF;
    if(scaling & 0x10)   {
        capI = biasI << 4;
    }
    else                 {
        capI = biasI;
    }
    if(scaling & 0x1000) {
        capQ = biasQ << 4;
    }
    else                 {
        capQ = biasQ;
    }

    capMO = capQ<<8|capI;
    biasMO = biasI<<4|biasQ;
    biasMO |= 0x300;
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CAP_MO, capMO);
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_BIAS_MO, biasMO);

    return retval;
}

int rftc_sir_post_algo(struct macops* themacops)
{
    int retval = 0;
#ifdef FIR_TEST
    themacops->FM13RDif.wr_regs(FM13RD_REG_FIR_COEFF, (uint16_t *)rxFirCoeff, 32);
#endif
    retval = rftc_sir_deinit(themacops);

    return retval;
}

