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
#ifndef __PROT7K_H__
#define __PROT7K_H__

#include "rfid_packets.h"

struct prot7k_ops
{
    /* inventory command handler */
    int (*inventory)(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
    int (*write)(struct macops* ,int,unsigned int,unsigned int*);
    int (*read)(struct macops* ,int,unsigned int,unsigned int*);
    int (*kill)(struct macops* ,int,unsigned int,unsigned int*);
    int (*lock)(struct macops* ,int,unsigned int,unsigned int*);
    int (*erase)(struct macops* ,int,unsigned int,unsigned int*);
    int (*writefifo)(struct macops* ,int,unsigned int,unsigned int*);
    int (*readfifo)(struct macops* ,int,unsigned int,unsigned int*);
	int (*ledCtrl)(struct macops* ,int,unsigned int,unsigned int*);
	int (*fastWrite)(struct macops* ,int,unsigned int,unsigned int*);
	int (*fastRead)(struct macops* ,int,unsigned int,unsigned int*);
    int (*sched2proto_notify)(struct macops* , unsigned int);

    /* minumum times in ms that each function needs to run */
    short invTtr;
    short readTtr;
    short writeTtr;
    short killTtr;
    short lockTtr;
    short eraseTtr;
    short writefifoTtr;
    short readfifoTtr;
    unsigned char ccn;
    unsigned char cin;
    unsigned char preisdiv;
    int invnum;
    char target;
    char state;
};

/* protocol command templates */
extern int prot7k_init(struct macops*);
extern int INVENTORY_7k(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
extern int WRITE_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int READ_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int KILL_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int LOCK_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int ERASE_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int WRITE_FIFO_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int READ_FIFO_7k(struct macops* ,int,unsigned int,unsigned int*);
extern int LED_CTRL_7k(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus);
extern int FAST_WRITE_7k(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus);
extern int FAST_READ_7k(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus);
extern int xmit7kBlockWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned int wordCount,unsigned short *writeBuf,unsigned short handle);
extern int xmit7kBlockFastWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned int wordCount,unsigned short *writeBuf,unsigned short handle);

extern int tagLedCtrl7k(struct macops* macops,unsigned short ttr);
extern int tagWrite7k(struct macops*,unsigned short);
extern int tagKill7k(struct macops*,unsigned short);
extern int tagRead7k(struct macops*,unsigned short);
extern int tagLock7k(struct macops*,unsigned short);
extern int tagErase7k(struct macops*,unsigned short);
extern int tagWriteFifo7k(struct macops*,unsigned short);
extern int tagReadFifo7k(struct macops*,unsigned short);
extern int tagReadCallbackImpl7k(struct macops* macops, unsigned short handle, unsigned int bank,
                                 unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                                 unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt);
int tagFastWrite7k(struct macops* macops,unsigned short ttr);
int tagFastRead7k(struct macops* macops,unsigned short ttr);
int tagFastReadCallbackImpl7k(struct macops* macops, unsigned short handle, unsigned int bank,
                          unsigned int ptr,unsigned short wordCount, unsigned char *pTagData,
                          unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt );

/* protocol support functions */
extern int invDynamicAlgo7k(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char, short),unsigned int,char);
extern int accessAlgo7k(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short));
extern int FastAccessAlgo7k(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short));

extern int xmit7kWriteFifoCmd(struct macops* macops,unsigned short addr, unsigned short length, unsigned int *tagData,unsigned short handle);                          
extern int xmit7kSortCmd(struct macops*, unsigned int*);
extern void xmit7kQueryCmd(struct macops* themacops,unsigned char target,unsigned int hstQueryCfg);
extern int get7kRN16(struct macops* themacops,unsigned short *rn16,unsigned short flags);
extern int xmit7kNak(struct macops* macops);
extern void xmit7kQueryRep(struct macops* macops);
extern void xmit7kDivide(struct macops* macops, unsigned char pos);
extern void xmit7kDisperse(struct macops* macops);
extern void xmit7kShrink(struct macops* macops);
extern void xmit7kT4Delay(struct macops* macops);
extern int get7kPcEpcCrc(struct macops* themacops, unsigned char *smode, unsigned char* pcEpcCrc,
                         unsigned short *epcLength, int flags, unsigned short *tidLength,
                         unsigned short rn16);
extern int xmit7kGetRN(struct macops* themacops,unsigned short handle, unsigned short *rn16, int flags);
extern int xmit7kAccessSequence(struct macops* macops, unsigned char pwdtype, unsigned short handle, struct xmit_tag_access_s* tagAccParams, int xmit_pkt);

#endif
