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

#ifdef ENABLECMD_ENGTEST

enum ENGTEST_TX_COMMAND {
#ifdef SUPPORT_29K
	GB_SORT			= 100,
	GB_QUERY		= 101,
	GB_QUERY_REP	= 102,
	GB_DIVIDE		= 103,
	GB_DISPERSE		= 104,
	GB_SHRINK		= 105,
	GB_ACK			= 106,
	GB_NAK			= 107,
	GB_GET_SEC_PARA	= 108,
	GB_REQ_SAUTH	= 113,
	GB_SAUTH		= 114,
	GB_GET_SAUTH	= 115,
	GB_MUL_SAUTH	= 116,
	GB_SEC_COMM		= 117,
	GB_REFRESH_RN	= 118,
	GB_GET_RN		= 119,
	GB_ACCESS		= 120,
	GB_READ			= 121,
	GB_WRITE		= 122,
	GB_ERASE		= 123,
	GB_LOCK			= 124,
	GB_KILL			= 125,
#endif
	ENGTEST_CMD_MAX,
};

/* engineering sub-command handler table struct */
struct eng_subcmd
{
    int (*subcmd)(unsigned int arg0, unsigned int arg1);
    char* helpstr;
};


/* access to engineering sub-command handler function table */
extern const unsigned int num_engtest1_subcmds;
extern const struct eng_subcmd eng_subcmd_table[];

#endif
