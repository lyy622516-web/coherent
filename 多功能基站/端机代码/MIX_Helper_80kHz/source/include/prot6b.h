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
#ifndef __PROT6B_H__
#define __PROT6B_H__

#include "rfid_packets.h"

struct prot6b_ops
{
    /* inventory command handler */
    int (*inventory)(struct macops* ,int,unsigned int,unsigned int*);
    int (*write)(struct macops* ,int,unsigned int,unsigned int*);
    int (*read)(struct macops* ,int,unsigned int,unsigned int*);
    int (*querylock)(struct macops* ,int,unsigned int,unsigned int*);
    int (*lock)(struct macops* ,int,unsigned int,unsigned int*);
    int (*sched2proto_notify)(struct macops* , unsigned int);
    /* minumum times in ms that each function needs to run */
    short invTtr;
    short readTtr;
    short writeTtr;
    short querylockTtr;
    short lockTtr;
    char target;
    char state;
		unsigned char NoResponseCnt;
		unsigned char ContinuousNoResponseCnt;
    unsigned char ReSendCnt;
};

/* protocol command templates */
extern int prot6b_init(struct macops*);
extern int INVENTORY_6b(struct macops* ,int,unsigned int,unsigned int*);
extern int WRITE_6b(struct macops* ,int,unsigned int,unsigned int*);
extern int READ_6b(struct macops* ,int,unsigned int,unsigned int*);
extern int QUERYLOCK_6b(struct macops* ,int,unsigned int,unsigned int*);
extern int LOCK_6b(struct macops* ,int,unsigned int,unsigned int*);

int readCallback6b(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);
extern int tagWrite6b(struct macops*,unsigned short);
extern int tagQueryLock6b(struct macops*,unsigned short);
extern int tagRead6b(struct macops*,unsigned short);
extern int tagLock6b(struct macops*,unsigned short);
extern int tagReadCallbackImpl6b(struct macops* macops, unsigned char* pcEpcCrc, unsigned int bank,
                          unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                          unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg );

/* protocol support functions */
extern int invDynamicAlgo6b(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char, short),unsigned int,char);
extern int accessAlgo6b(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short));
extern int xmit6bSelsetEQCmd(struct macops* themacops, unsigned int *timeUsed);
extern void xmit6bInitCmd(struct macops* themacops);
extern void xmit6bResendCmd(struct macops* themacops);	
extern void xmit6bFailCmd(struct macops* themacops);
extern void xmit6bSuccessCmd(struct macops* themacops);																		
extern void xmit6bDelay(struct macops* macops);
extern void xmit6bDataReadCmd(struct macops* themacops,unsigned char WORD_DATA[],unsigned char Address);
extern int xmit6bQueryLockCmd(struct macops*,unsigned int,unsigned char,unsigned char*);													
extern int get6bPcEpcCrc(struct macops* themacops,
                          unsigned char *smode,
                          unsigned char* pcEpcCrc,
                          unsigned short *epcLength,
                          int flags, unsigned char session, unsigned short *tidLength, unsigned short rn16);
#endif
