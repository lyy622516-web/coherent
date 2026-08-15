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
#ifndef __HOSTIFREGS_INIT_H__
#define __HOSTIFREGS_INIT_H__

#include <mac.h>

int hostif_oem_mac_reg_init(void);
int hostifregs_init(struct macops* themacops);

#endif
