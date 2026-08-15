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
#ifndef __PROT29K_H__
#define __PROT29K_H__

#include "rfid_packets.h"

struct prot29k_ops
{
    /* inventory command handler */
    int (*inventory)(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
    int (*write)(struct macops* ,int,unsigned int,unsigned int*);
    int (*read)(struct macops* ,int,unsigned int,unsigned int*);
    int (*kill)(struct macops* ,int,unsigned int,unsigned int*);
    int (*lock)(struct macops* ,int,unsigned int,unsigned int*);
    int (*erase)(struct macops* ,int,unsigned int,unsigned int*);
	  int (*ledCtrl)(struct macops* ,int,unsigned int,unsigned int*);
    int (*sched2proto_notify)(struct macops* , unsigned int);

    /* minumum times in ms that each function needs to run */
    short invTtr;
    short readTtr;
    short writeTtr;
    short killTtr;
    short lockTtr;
    short eraseTtr;
	  short ledCtrlTtr;
    unsigned char ccn;
    unsigned char cin;
    unsigned char preisdiv;
    int invnum;
    char target;
    char state;
};

/* protocol command templates */
extern int prot29k_init(struct macops*);
extern int INVENTORY_29k(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
extern int WRITE_29k(struct macops* ,int,unsigned int,unsigned int*);
extern int READ_29k(struct macops* ,int,unsigned int,unsigned int*);
extern int KILL_29k(struct macops* ,int,unsigned int,unsigned int*);
extern int LOCK_29k(struct macops* ,int,unsigned int,unsigned int*);
extern int ERASE_29k(struct macops* ,int,unsigned int,unsigned int*);
extern int LED_CTRL_29k(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus);

extern int tagWrite29k(struct macops*,unsigned short);
extern int tagKill29k(struct macops*,unsigned short);
extern int tagRead29k(struct macops*,unsigned short);
extern int tagLock29k(struct macops*,unsigned short);
extern int tagErase29k(struct macops*,unsigned short);
extern int tagLedCtrl29k(struct macops*, unsigned short);
extern int tagReadCallbackImpl29k(struct macops* macops, unsigned short handle, unsigned int bank,
                                  unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                                  unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt);

/* protocol support functions */
extern int invDynamicAlgo(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char, short),unsigned int,char);
extern int accessAlgo29k(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short));

extern int xmit29kSortCmd(struct macops*, unsigned int*);
extern void xmit29kQueryCmd(struct macops* themacops,unsigned char target,unsigned int hstQueryCfg);
extern int get29kRN16(struct macops* themacops,unsigned short *rn16,unsigned short flags,unsigned char session);
extern int xmit29kNak(struct macops* macops);
extern void xmit29kQueryRep(struct macops* macops, unsigned char session);
extern void xmit29kDivide(struct macops* macops, unsigned char pos, unsigned char session);
extern void xmit29kDisperse(struct macops* macops, unsigned char session);
extern void xmit29kShrink(struct macops* macops, unsigned char session);
extern void xmit29kT4Delay(struct macops* macops);
extern int get29kPcEpcCrc(struct macops* themacops,
                          unsigned char *smode,
                          unsigned char* pcEpcCrc,
                          unsigned short *epcLength,
                          int flags, unsigned char session, unsigned short *tidLength, unsigned short rn16);
extern int xmit29kGetRN(struct macops* themacops,unsigned short handle, unsigned short *rn16, int flags);
extern int get29kCoverCodeRn16(struct macops* macops,unsigned short maxRetrys, unsigned short handle,unsigned short *rn16,struct xmit_tag_access_s* tagAccParams, int xmit_pkt);
extern int xmit29kAccessSequence(struct macops* macops, unsigned int bank, unsigned char pwdtype, unsigned short handle, struct xmit_tag_access_s* tagAccParams, int xmit_pkt);

#endif
