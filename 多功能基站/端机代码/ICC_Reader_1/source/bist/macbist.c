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
#include <dsp.h>

static struct macops* bist_macops;

#if 0
int bist_mean_test(void)
{
    int16_t a[24] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24};
    int16_t sum[24];
    int16_t value[18];

    /* 计算完成只有value有值，a和sum值丢失,18个和耗时59 clock
     * 输入数据:a1 a2 a3 ... a24
     * 计算结果:a2+a3+...+a7
     *           a3+a4+...+a8, ...... a19+a20+...+a24
     * 说    明:如果要还要得到a1+a2+...+a6,需要数组前补一个0.
     */
    spec_acc_q15(a, 24, sum, value);

    return 0;
}

int bist_squared_test(void)
{
    int16_t *pIn1;
    uint16_t *pDst;

    int16_t a[12] = {1000,1000,2000,2000,3000,3000,4000,4000,5000,5000,6000,6000};
    uint16_t b[6];

    pIn1 = a;
    pDst = b;

    DSP_INSTCONFIG = 0x00000119;
    DSP_ADDRSRCA   = (unsigned int) pIn1;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = 3; // 复数个数
    DSP_CONTROL    = 0x000001e1;

    DSP_INSTCONFIG = 0x00000119;
    DSP_ADDRSRCA   = (unsigned int) (pIn1+3);
    DSP_ADDRDST    = (unsigned int) (pDst+3);
    DSP_BLOCKSIZE  = 3;
    DSP_CONTROL    = 0x000001e1;

    return 0;
}

int bist_fm_squared_q31_test(void)
{
    int a[16] = {-5,-5,4000,-4000,5,6,5,5,5,5,5,5,5,5,15,-15};
    uint32_t b[8];

    //fm_offset_q31(a, -5, a, 6);
    fm_shift_q31(a, 16, a, 16);
    fm_cmplx_mag_squared_q31(a, b, 8); // 结果会右移1位
    return 0;
}

int bist_fm_mean_q15(void)
{
    int16_t a[10] = {1,2,3,4,5,6,7,8,9,10};
    int32_t value;

    fm_mean_q15(a, 10, &value);
    return 0;
}

int bist_minmax_test(void)
{
    int16_t a[10] = {1,2,3,4,5,6,7,8,9,10};
    int16_t minValue;
    int16_t maxValue;
    uint32_t index;

    fm_min_q15(a, 10, &minValue, &index);
    fm_max_q15(a, 10, &maxValue, &index);
    return 0;
}
#endif

//-----------------------------------------------------------------------------
static int16_t coeff[64] = {
    -52,    -70,     12,    122,     77,   -101,   -124,    117,
        253,    -27,   -340,    -95,    430,    322,   -423,   -590,
        318,    908,    -37,  -1193,   -433,   1393,   1146,  -1389,
        -2129,   1043,   3508,    -35,  -5732,  -2784,  12008,  26779,
        26779,  12008,  -2784,  -5732,    -35,   3508,   1043,  -2129,
        -1389,   1146,   1393,   -433,  -1193,    -37,    908,    318,
        -590,   -423,    322,    430,    -95,   -340,    -27,    253,
        117,   -124,   -101,     77,    122,     12,    -70,    -52
    };

static int bist_rf_io_test(void)
{
    uint16_t x, value;
    //uint16_t regvalues[64];
    int retval = 0;

    bist_macops->FM13RDif.rd_reg(0x0C32, &value);
    if(value != 0x3F40)
    {
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = BIST_ERR_RF_IO_REG_CHK;
        }
        return -1;
    }

    bist_macops->FM13RDif.rd_reg(FM13RD_REG_QSPI_CFG, &value);
    if(value != 0x0733)
    {
        if(macerrno == MACERR_SUCCESS)
        {
            macerrno = BIST_ERR_RF_IO_REG_CHK;
        }
        return -1;
    }

    bist_macops->FM13RDif.wr_regs(FM13RD_REG_FIR_COEFF, (uint16_t *)coeff, 32);

//    bist_macops->FM13RDif.rd_regs(FM13RD_REG_FIR_COEFF, regvalues, 32); // sck>12M会出错
//    for(x = 0; x < 32; x++)
//    {
//        if((int16_t)regvalues[x] != coeff[x])
//        {
//            if(macerrno == MACERR_SUCCESS)
//            {
//                macerrno = BIST_ERR_RF_REG_BITS;
//            }
//            return -1;
//        }
//    }

    for(x = 0; x < 32; x++)
    {
        bist_macops->FM13RDif.rd_reg(FM13RD_REG_FIR_COEFF + x, &value);
        if((int16_t)value != coeff[x])
        {
            if(macerrno == MACERR_SUCCESS)
            {
                macerrno = BIST_ERR_RF_REG_BITS;
            }
            retval = -1;
            break;
        }
    }

    return retval;
}

int do_dcoc(void)
{
    unsigned short regDcoc7;
    unsigned short coarsevalues[100];
    unsigned short finevalues[100];
    int csteps, fsteps;
 
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0x0);  //EXT LO
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0x0730);  //all off //130

    if(bist_macops->rftc.api.EnableDrmFilter == 0)
		{
       bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26);	
		}
    if(bist_macops->rftc.api.EnableDrmFilter == 1)
		{
			bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x26|0x18);
		}		
    
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL2, 0x170);
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_RX_SCR, 0x3F47);
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CTL, 0x2);
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_RC_TUNE_CAP_MO, 0x7040);   //707f
    
    /*DCOC_TEST*/
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_TIME, 0xffff);
    bist_macops->FM13RDif.wr_reg(FM13RD_REG_TEMP_ALARM, 0x3);
    if(bist_macops->rftc.api.EnableDrmFilter == 0)
		{
       bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x8E24);//B226:MO;    	
		}
    if(bist_macops->rftc.api.EnableDrmFilter == 1)
		{
			bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, 0x8E24|0x18);//B226:MO;    
		}		

    bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL7, 0x8000);
    
    csteps = 0;
    fsteps = 0;
    while(1)
    {
        bist_macops->FM13RDif.rd_reg(FM13RD_REG_DCOC_CTL7, &regDcoc7);
        if(regDcoc7 & 0x8)
        {
            bist_macops->FM13RDif.rd_reg(FM13RD_REG_DCOC_CORR, &coarsevalues[csteps++]);
        }
        
        if(regDcoc7 & 0x4)
        {
           bist_macops->FM13RDif.rd_reg(FM13RD_REG_DCOC_IDAC, &finevalues[fsteps++]);
        }
        
       if(regDcoc7 & 0x1)
        {
            bist_macops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL7, 0x3);
            //themacops->FM13RDif.rd_reg(FM13RD_REG_DCOC_IDAC, &finevalues[fsteps++]);         
           break;
       }
   }
    return 0;
}

static int bist_full_test(void)
{
    int retval = 0;

    /* run rf tranceive tests */
    retval = bist_rf_io_test();
    //retval = do_dcoc();//bug
    return retval;
}

int bist_init(struct macops* themacops)
{
    int retval = 0;

    bist_macops = themacops;

    /* setup bist operations function pointers in themacops */
    bist_macops->bist.full_test = bist_full_test;
    bist_macops->bist.rf_io_test = bist_rf_io_test;

    return retval;
}
