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
#ifndef __MAC_BIST_H__
#define __MAC_BIST_H__

struct bist_ops
{
    int (*full_test)(void);
    int (*rf_io_test)(void);
    /* POSSIBLE TODO: add more bist test functions here */
};

/* bist_init - bist initialization routine */
extern int bist_init(struct macops* themacops);

#endif
