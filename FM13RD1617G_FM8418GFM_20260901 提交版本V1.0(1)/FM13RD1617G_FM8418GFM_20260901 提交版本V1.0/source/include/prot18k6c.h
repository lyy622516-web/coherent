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
#ifndef __PROT18K6C_H__
#define __PROT18K6C_H__

#include "rfid_packets.h"

struct prot18k6c_ops
{
    /* inventory command handler */
    int (*inventory)(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
    int (*write)(struct macops* ,int,unsigned int,unsigned int*);
	  int (*testwrite)(struct macops* ,int,unsigned int,unsigned int*);
    int (*read)(struct macops* ,int,unsigned int,unsigned int*);
	  int (*testread)(struct macops* ,int,unsigned int,unsigned int*);
    int (*kill)(struct macops* ,int,unsigned int,unsigned int*);
    int (*lock)(struct macops* ,int,unsigned int,unsigned int*);
    int (*blockErase)(struct macops* ,int,unsigned int,unsigned int*);
    int (*blockWrite)(struct macops* ,int,unsigned int,unsigned int*);
    int (*meas)(struct macops* , int,unsigned int,unsigned int*);
    int (*startMeas)(struct macops*, int,unsigned int,unsigned int*);
    int (*stopMeas)(struct macops*, int,unsigned int,unsigned int*);
    int (*readMemory)(struct macops*, int,unsigned int,unsigned int*);
    int (*writeMemory)(struct macops*, int,unsigned int,unsigned int*);
    int (*readReg)(struct macops*, int,unsigned int,unsigned int*);
    int (*loadRegs)(struct macops*, int,unsigned int,unsigned int*);
    int (*ledCtrl)(struct macops*, int,unsigned int,unsigned int*);
    int (*wakeUp)(struct macops*, int,unsigned int,unsigned int*);
    int (*deepSleep)(struct macops*, int,unsigned int,unsigned int*);
    int (*stateCheck)(struct macops*, int,unsigned int,unsigned int*);
    int (*sched2proto_notify)(struct macops* , unsigned int);

    /* minumum times in ms that each function needs to run */
    short invTtr;
    short readTtr;
		short testreadTtr;
    short writeTtr;
		short testwriteTtr;
    short killTtr;
    short lockTtr;
    short blockEraseTtr;
    short blockWriteTtr;
    short measTtr;
    short startMeasTtr;
    short stopMeasTtr;
    short readMemTtr;
    short writeMemTtr;
    short readRegTtr;
    short loadRegsTtr;
    short ledCtrlTtr;
    short stateCheckTtr;
    char  startQ;
    char  target;
    char  state;
};

enum { QUERYS, RN16RCV, RN16TO, EPCTO, TAGREADS, EPCCRC, NUM_INV_STAT };

#define PROTCRCERR 0x1000

/* Protocol module return status bits */

#define TAGS_READ 			1
#define INVENTORY_CYCLE_END 2
#define INVENTORY_CMD_END 	4

/* Inventory routine return codes */
#define TIME_EXPIRED 		1
#define TAG_READ_COUNT_MET 	2
#define CYCLE_END 			3

/* Inventory control flags */
#define PROTO_ALG_RESET 	       0x00000001
#define AUTOSELECT 			         0x00004000
#define DISABLEINVENTORY 	       0x00008000
#define GET_TID_IN_INV   	       0x00010000
#define READ_BANK_IN_INV         0x00020000
#define WRITE_BANK_IN_INV        0x00040000
#define TEST_WRITE_BANK_IN_INV   0x00080000
#define TEST_READ_BANK_IN_INV    0x00100000
#define TID_READ_BANK_IN_INV     0x00200000

/* Tag specific knowledge */
#define M4_TID_WORDS   6                      /* 6 word TID for Monza 4 */

typedef struct {
    unsigned int bank;
    unsigned int ptr;
    unsigned int cnt;
    unsigned int data[8];
} tag_write_cfg;

typedef struct {
    unsigned int bank;
    unsigned int ptr;
    unsigned char cnt;
} tag_read_cfg;

/* Parameters used to build a host interface access packet */
typedef struct xmit_tag_access_s {
    unsigned int finalAccResult;
    unsigned char accessCmd;
    unsigned char flags;
    unsigned char tagErrCode;
    unsigned short macErrCode;
    unsigned short writeCnt;
} xmit_tag_access_t;

/* Parameters used to build a host interface access packet with backscattered tag data */
typedef struct xmit_tag_read_access_s {
    unsigned char accessCmd;
    unsigned char *tagData;
    unsigned short length;
} xmit_tag_read_access_t;


/* Defines the stream writer data structure. */
typedef struct _stream_writer
{
    unsigned int  bits_written;
    unsigned char *pBuffer;
} STREAM_WRITER, *PSTREAM_WRITER;

/* 18k6c command templates */
extern int prot18k6c_init(struct macops*);
extern int INVENTORY_18k6c(struct macops* ,int,unsigned int,unsigned int*, int init_flag);
extern int WRITE_18k6c(struct macops* ,int,unsigned int,unsigned int*);
int TEST_WRITE_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus);
extern int READ_18k6c(struct macops* ,int,unsigned int,unsigned int*);
int TEST_READ_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus);
extern int KILL_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int LOCK_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int BLOCK_ERASE_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int BLOCK_WRITE_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int MEAS_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int START_TLOGGER_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int STOP_TLOGGER_18k6c(struct macops* ,int,unsigned int,unsigned int*);
extern int READ_MEM_18k6c(struct macops*, int, unsigned int, unsigned int*);
extern int WRITE_MEM_18k6c(struct macops*, int, unsigned int, unsigned int*);
extern int READ_REG_18k6c(struct macops*, int, unsigned int, unsigned int*);
extern int LOAD_REGS_18k6c(struct macops*, int, unsigned int, unsigned int*);
extern int LED_CTRL_18k6c(struct macops*, int, unsigned int, unsigned int*);
extern int WAKEUP_18k6c(struct macops* macops, int, unsigned int, unsigned int *);
extern int DEEPSLEEP_18k6c(struct macops* macops, int, unsigned int, unsigned int *);
extern int STATE_CHECK_18k6c(struct macops*, int, unsigned int, unsigned int*);

int read_tid_bank(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle, unsigned short *tid_length);
int readCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);
extern int writeCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);
extern int inv_writeCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);
extern int testwriteCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);
extern int inv_testwriteCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);

extern int tagWrite(struct macops*,unsigned short);
extern int tagTestWrite(struct macops*,unsigned short);
extern int tagKill(struct macops*,unsigned short);
extern int tagRead(struct macops*,unsigned short);
extern int tagLock(struct macops*,unsigned short);
extern int tagBlockErase(struct macops*,unsigned short);
extern int tagBlockWrite(struct macops*,unsigned short);
extern int tagMeas(struct macops*,unsigned short);
extern int tagStartTlogger(struct macops*,unsigned short);
extern int tagStopTlogger(struct macops*,unsigned short);
extern int tagReadMemory(struct macops*, unsigned short);
extern int tagWriteMemory(struct macops*, unsigned short);
extern int tagReadReg(struct macops*, unsigned short);
extern int tagLoadRegs(struct macops*, unsigned short);
extern int tagLedCtrl(struct macops*, unsigned short);
extern int tagWakeUp(struct macops* macops,unsigned short ttr);
extern int tagDeepSleep(struct macops* macops,unsigned short ttr);
extern int tagStateCheck(struct macops*, unsigned short);
extern int tagReadCallbackImpl(struct macops* macops, unsigned short handle, unsigned int bank,
                        unsigned int ptr,unsigned short wordCount, unsigned char *pTagData, 
                        unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt);
extern int tagTestReadCallbackImpl(struct macops* macops, unsigned short handle, unsigned int bank,
                        unsigned int ptr,unsigned short wordCount, unsigned char *pTagData, 
                        unsigned short maxRetrys, unsigned short verbose, unsigned int printProtoDbg, int xmit_pkt);
extern int inv_testreadCallback(struct macops* macops,unsigned char* pcEpcCrc,short length,unsigned short handle);												
int tagTestRead(struct macops* macops,unsigned short ttr);												
/* 18k6c protocol support functions */
extern int (*inventoryAlgs[])(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char, short),unsigned int,char);
extern int accessFixedQ(struct macops*,unsigned short, int callback(struct macops*,unsigned char*,short,unsigned short));
int waitTxDone(struct macops* macops);
extern int sched2proto_notify(struct macops*, unsigned int);

extern void xmitQueryCmd(struct macops*,unsigned char,unsigned char,unsigned int);
extern void buildSelectCmdBuffer(unsigned int, unsigned int, unsigned int, 
                                unsigned int, unsigned int, unsigned int,
                                unsigned int[], PSTREAM_WRITER);
extern void sendSelectCmdBuffer(struct macops*, PSTREAM_WRITER);
extern int xmitSelectCmd(struct macops*, unsigned int*);
extern int xmitSelectCmd_S2_inventoriedA(struct macops*, unsigned int*);							
extern int xmitFmshExtendedSelectCmd(struct macops*, unsigned int, unsigned int, unsigned int*);
extern void xmitQueryRep(struct macops* ,unsigned char);
extern void xmitQueryRep_NoRcv(struct macops* ,unsigned char);
extern void xmitQueryRep_FS(struct macops* ,unsigned char);
extern int getRN16(struct macops*,unsigned short*,unsigned short,unsigned char);
extern int xmitNak(struct macops*);
extern int getPcEpcCrcSerializedTid(struct macops*,unsigned char* ,unsigned short*,int, unsigned char, unsigned short*, unsigned short);
extern int epcMatch(struct macops*, unsigned char*,int length);
extern void xmitQueryAdj(struct macops* ,unsigned char,signed char);
extern void xmitDummyDelay(struct macops*);
extern void xmitT4Delay(struct macops*);
extern int getCoverCodeRn16(struct macops* macops,unsigned short maxRetrys, unsigned short handle,unsigned short *rn16,struct xmit_tag_access_s* tagAccParams, int xmit_pkt);
extern int xmitAccessSequence(struct macops* macops,unsigned short handle,struct xmit_tag_access_s* tagAccParams, int xmit_pkt);
extern int xmitReqRN(struct macops*,unsigned short,unsigned short*,int);

/* statistics gathering functions */
extern void clrInvStats(int flag);
extern unsigned int getInvAllStat(int);
extern unsigned int getInvCycleStat(int);
extern unsigned int getSlotCnt(int);
extern int roundEndDiag(struct macops*,int);
extern int cycleEndDiag(struct macops*,int);
extern void incInvStat(int);
extern unsigned int getInvRoundStat(int);

/* host packet routines */
extern int xmitInvPkt(struct macops* macops,INT8U *pcEpcCrcSerializedTid,short epcLength,unsigned char access, short tidLength);
extern int xmitTagAccPkt(struct macops* macops, struct xmit_tag_access_s* tagAccParams);
extern int xmitTagRdAccPkt(struct macops* macops, struct xmit_tag_read_access_s* tagRdAccParams);
extern int roundBegin(struct macops*);
extern int roundEnd(struct macops*);
extern int roundBeginDiag(struct macops*,char,int);
extern int cycleBegin(struct macops*);
extern int cycleEnd(struct macops*);

/* These called by Fudan custom commands */
int getCoverCodeRn32(struct macops* macops,unsigned short maxRetrys, unsigned short handle,unsigned int *rn32,struct xmit_tag_access_s* tagAccParams);
extern int xmitAuthSequence(struct macops* macops,unsigned short handle,struct xmit_tag_access_s* tagAccParams);
extern int xmitReadRegCmd(struct macops* macops, unsigned short reg, unsigned short handle);
extern int xmitModeCheckCmd(struct macops* macops,unsigned int option, unsigned short handle);
extern int xmitWriteMemCmd(struct macops* macops, unsigned short ptr, signed char len, unsigned int data, unsigned short handle);
extern int xmitWkupCmd(struct macops* macops, unsigned char cmdcfg,unsigned short handle);
/* Utility Functions */
#define DIR_MSB_TO_LSB      (unsigned char)0
#define DIR_LSB_TO_MSB      (unsigned char)1
#define DIR_OFFSET_FROM_LSB (unsigned char)2

extern void WriteBitStream( PSTREAM_WRITER pStream, unsigned long value, unsigned long num_bits, unsigned long size, unsigned char direction_flag );

#endif
