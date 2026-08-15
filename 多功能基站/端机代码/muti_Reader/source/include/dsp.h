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
#ifndef __DSP_H__
#define __DSP_H__

#include "fm15f3xx.h"

#define DSP_CONTROL     (*((volatile unsigned int *)        (DSP_BASE+0x00)))
#define DSP_STATE       (*((volatile unsigned int *)        (DSP_BASE+0x04)))
#define DSP_INSTCONFIG  (*((volatile unsigned int *)        (DSP_BASE+0x08)))
#define DSP_INSTPARAM0  (*((volatile unsigned int *)        (DSP_BASE+0x0c)))
#define DSP_INSTPARAM1  (*((volatile unsigned int *)        (DSP_BASE+0x10)))
#define DSP_ADDRSRCA    (*((volatile unsigned int *)        (DSP_BASE+0x14)))
#define DSP_ADDRSRCB    (*((volatile unsigned int *)        (DSP_BASE+0x18)))
#define DSP_ADDRDST     (*((volatile unsigned int *)        (DSP_BASE+0x1C)))
#define DSP_SRCADDRSTEP (*((volatile unsigned int *)        (DSP_BASE+0x20)))	
#define DSP_DSTADDRSTEP (*((volatile unsigned int *)        (DSP_BASE+0x24)))	
#define DSP_BLOCKSIZE   (*((volatile unsigned int *)        (DSP_BASE+0x28)))
#define DSP_RESDATA_L   (*((volatile unsigned int *)        (DSP_BASE+0x2C)))
#define DSP_RESDATA_H   (*((volatile unsigned int *)        (DSP_BASE+0x30)))
#define DSP_RESDATA     (*((volatile unsigned int *)        (DSP_BASE+0x2C)))
#define DSP_RESINDEX    (*((volatile unsigned int *)        (DSP_BASE+0x30)))

/**
 * @brief DSP STATE
 */
#define DSP_IDLE 0x00000000
#define DSP_RUN  0x00000001
#define DSP_STOP 0x00000002
#define DSP_ERR  0x00000003
#define DSP_END  0x00000004
#define DSP_TEMP_MEM_ADDR 0x000A8000

void spec_acc_q15(int16_t *srcA, uint32_t len, int16_t *dstSum, int16_t *dst);
void fm_add_q15(int16_t *pSrcA, int16_t *pSrcB, int16_t *pDst, uint32_t blockSize);
void fm_mean_q15(int16_t *pSrc, uint32_t blockSize, int32_t *pResult);
void fm_scale_q15(int16_t *pSrc, int16_t scaleFract, uint16_t shift,  int16_t *pDst, uint32_t blockSize);
void fm_abs_q15(int16_t *pSrc, int16_t *pDst, uint32_t blockSize);
void fm_abs_q31(int32_t *pSrc, int32_t *pDst, uint32_t blockSize);
void fm_offset_q15(int16_t *pSrc, int16_t offset, int16_t *pDst, uint32_t blockSize);
void fm_offset_q31(int32_t *pSrc, int32_t offset, int32_t *pDst, uint32_t blockSize);
void fm_cmplx_mag_squared_q15(int16_t *pSrc, uint16_t *pDst, uint32_t numSamples);
void fm_cmplx_mag_squared_q31(int32_t *pSrc, uint32_t *pDst, uint32_t numSamples);
void fm_shift_q31(int32_t *pSrc, int8_t shiftBits, int32_t *pDst, uint32_t blockSize);
void fm_fill_q15(int16_t value, int16_t *pDst, uint32_t blockSize);
void fm_copy_q15(int16_t *pSrc, int16_t *pDst, uint32_t blockSize);
void fm_max_q15(int16_t *pSrc, uint32_t blockSize, int16_t *pResult, uint32_t *pIndex);
void fm_min_q15(int16_t *pSrc, uint32_t blockSize, int16_t *pResult, uint32_t *pIndex);
#endif
