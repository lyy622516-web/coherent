/*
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
#include <stdint.h>
#include "dsp.h"
#include "core_cm3.h"

/* 这个固定地址必须是分散加载文件里没有定义的空间，如果是已经分配的空间就会报错。
 * SRAM_L  -> 1FFF8000~1FFFFFFF 32kB
 * SRAM_H  -> 20000000~2000FFFF 64kB
 * SRAM_H2 -> 20010000~20017FFF 32kB
 */

void fm_cmplx_mag_squared_q15(int16_t *pSrc, uint16_t *pDst, uint32_t numSamples)
{
    DSP_INSTCONFIG = 0x00000119;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = numSamples;
    DSP_CONTROL    = 0x000001e1;

    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_cmplx_mag_squared_q31(int32_t *pSrc, uint32_t *pDst, uint32_t numSamples)
{
    /*dsp configure : cmplx_mag_squared_q31*/
    /* 整数计算结果右移了33位 */
    DSP_INSTCONFIG = 0x0000021a;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = numSamples;
    DSP_CONTROL    = 0x000001e1;

    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

//-----------------------------------------------------------------------------
// The functions support in-place computation allowing the source and
// destination pointers to reference the same memory buffer.
//-----------------------------------------------------------------------------
void fm_shift_q31(int32_t *pSrc, int8_t shiftBits, int32_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x0000020e;                      /*instruction=0x18,data_type->32bit*/
    DSP_INSTPARAM1 = (unsigned int) shiftBits;        /*shift*/
    DSP_ADDRSRCA   = (unsigned int) pSrc;             /*addr_srca*/
    DSP_ADDRDST    = (unsigned int) pDst;             /*addr_pdst*/
    DSP_BLOCKSIZE  = blockSize;                       /*blocksize*/
    DSP_CONTROL    = 0x000001e1;                      /*mode = 1'b0, CPU start;DSP_en = 1'b1, DSP enable*/

    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_add_q15(int16_t *pSrcA, int16_t *pSrcB, int16_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x00000133;
    DSP_ADDRSRCA   = (unsigned int) pSrcA;
    DSP_ADDRSRCB   = (unsigned int) pSrcB;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void spec_acc_q15(int16_t *srcA, uint32_t len, int16_t *dstSum, int16_t *dst)
{
    int16_t *pIn1 = srcA;
    int16_t *pDst = dst;

    DSP_INSTCONFIG = 0x00000127;                /*instruction=acc_spe_q15*/
    DSP_ADDRSRCA   = (unsigned int) pIn1;       /*addr_scra*/
    DSP_BLOCKSIZE  = 24;                        /*block size*/
    DSP_ADDRDST    = (unsigned int) dstSum;     /*addr_pdst*/
    DSP_CONTROL    = 0x000001e1;

    DSP_INSTCONFIG = 0x00000139;                /*instruction=sub_q15*/
    DSP_ADDRSRCA   = (unsigned int) (dstSum+6); /*addr_scra*/
    DSP_ADDRSRCB   = (unsigned int) dstSum;     /*addr_scrb*/
    DSP_BLOCKSIZE  = 18;                        /*block size*/
    DSP_ADDRDST    = (unsigned int) pDst;       /*addr_pdst*/
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

//-----------------------------------------------------------------------------
// 结果为32位,SIR中调用
//-----------------------------------------------------------------------------
void fm_mean_q15(int16_t *pSrc, uint32_t blockSize, int32_t *pResult)
{
    /*dsp configure : acc_q15*/
    DSP_INSTCONFIG = 0x00000141;                     /*instruction=0x34,data_type->16bit*/
    DSP_ADDRSRCA   = (unsigned int) pSrc;            /*addr_srcb*/
    DSP_BLOCKSIZE  = blockSize;                      /*blocksize*/
    DSP_CONTROL    = 0x000001e1;                     /*mode = 1'b0, CPU start;DSP_en = 1'b1, DSP enable*/

    while(!(DSP_STATE&0x4));

    *pResult  = (int32_t)((int32_t)DSP_RESDATA_L/(int32_t)blockSize);
    DSP_STATE = DSP_IDLE;
}

void fm_abs_q15(int16_t *pSrc, int16_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x00000101;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_abs_q31(int32_t *pSrc, int32_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x00000202;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_offset_q15(int16_t *pSrc, int16_t offset, int16_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x00000107;
    DSP_INSTPARAM0 = (unsigned int) offset;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

//-----------------------------------------------------------------------------
// 间隔计算和存储,SIR使用,其它情况不用调用此函数.
//-----------------------------------------------------------------------------
void fm_offset_q31(int32_t *pSrc, int32_t offset, int32_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG  = 0x00000208;
    DSP_INSTPARAM0  = (unsigned int) offset;
    DSP_ADDRSRCA    = (unsigned int) pSrc;
    DSP_SRCADDRSTEP = 0x20002;
    DSP_ADDRDST     = (unsigned int) pDst;
    DSP_DSTADDRSTEP = 2;
    DSP_BLOCKSIZE   = blockSize;
    DSP_CONTROL     = 0x00000101;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_scale_q15(int16_t *pSrc, int16_t scaleFract, uint16_t shift,  int16_t *pDst, uint32_t blockSize)
{
    shift = 15-shift;

    DSP_INSTCONFIG = 0x0000010a;
    DSP_INSTPARAM0 = (unsigned int) scaleFract;
    DSP_INSTPARAM1 = (unsigned int) shift;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_fill_q15(int16_t value, int16_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x00000126;
    DSP_INSTPARAM0 = value;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_copy_q15(int16_t *pSrc, int16_t *pDst, uint32_t blockSize)
{
    DSP_INSTCONFIG = 0x0000010f;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_ADDRDST    = (unsigned int) pDst;
    DSP_BLOCKSIZE  = blockSize;
    DSP_CONTROL    = 0x000001e1;

    /* wait dsp end */
    while(!(DSP_STATE&0x4));
    DSP_STATE = DSP_IDLE;
}

void fm_max_q15(int16_t *pSrc, uint32_t blockSize, int16_t *pResult, uint32_t *pIndex)
{
    DSP_INSTCONFIG = 0x00000144;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_BLOCKSIZE  = blockSize;
    DSP_RESDATA_L  = 0xFFFF8000;
    DSP_CONTROL    = 0x00000001;
    /* wait dsp end */
    while(!(DSP_STATE&0x4));

    *pResult  = DSP_RESDATA_L;
    *pIndex   = blockSize-DSP_RESINDEX;
    DSP_STATE = DSP_IDLE;
}

void fm_min_q15(int16_t *pSrc, uint32_t blockSize, int16_t *pResult, uint32_t *pIndex)
{
    DSP_INSTCONFIG = 0x00000147;
    DSP_ADDRSRCA   = (unsigned int) pSrc;
    DSP_BLOCKSIZE  = blockSize;
    DSP_RESDATA_L  = 0x00007FFF;
    DSP_CONTROL    = 0x00000001;
    /* wait dsp end */
    while(!(DSP_STATE&0x4));

    *pResult  = DSP_RESDATA_L;
    *pIndex   = blockSize-DSP_RESINDEX;
    DSP_STATE = DSP_IDLE;
}
