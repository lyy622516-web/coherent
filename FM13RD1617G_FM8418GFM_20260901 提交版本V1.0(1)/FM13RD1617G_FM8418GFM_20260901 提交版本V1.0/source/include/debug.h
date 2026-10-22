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
#ifndef H_DEBUG_H
#define H_DEBUG_H

#include "rfid_platform_types.h"

#define PACKET_COMMON_HEADER_BYTES         (2*4)
#define MAX_PACKET_BYTES                   (128)
#define MAX_DEBUG_PACKET_BYTES             (MAX_PACKET_BYTES - PACKET_COMMON_HEADER_BYTES)
#define DEBUG_DATA_PACKET_SUB_HEADER_BYTES (2*4) // ms_ctr and id
#define MAX_DEBUG_DATA_BYTES               (MAX_DEBUG_PACKET_BYTES-DEBUG_DATA_PACKET_SUB_HEADER_BYTES)

struct debugdata_ops
{
  int autoSendBytes;
  int underflow;
  int dataType;
  int bytes;
  int counter;
  INT8U buffer[MAX_DEBUG_DATA_BYTES];
};

typedef enum 
{
  DEBUG_ID_MEMORY_DUMP = 0,
  DEBUG_ID_MAC_TRACE,
  DEBUG_ID_GENERIC_1,
  DEBUG_ID_GENERIC_2,
  DEBUG_ID_GENERIC_3,
  DEBUG_ID_SIZE // Last Enumeration indicates size
} DEBUG_ID;

typedef enum
{
  DEBUG_DATA_TYPE_UNDEFINED = -1,
  DEBUG_DATA_TYPE_8 = 0,
  DEBUG_DATA_TYPE_16 = 1,
  DEBUG_DATA_TYPE_32 = 2,
  DEBUG_DATA_TYPE_MIXED = 3,
} DEBUG_DATA_TYPES;

typedef enum 
{
  DEBUG_MEMORY_VREG = 0,
  DEBUG_MEMORY_TILDEN,
  DEBUG_MEMORY_OEM,
  DEBUG_MEMORY_ROM,
  DEBUG_MEMORY_RAM,
} DEBUG_MEMORY_DUMP_TYPES;


extern int DebugInit(struct macops*);

extern int SetDebugPacketAutoSendBytes(struct macops* themacops, int id, int autoSendBytes);
extern int ResetDebugPacket(struct macops* themacops, int id);
//extern __ramfunc int ClearDebugPacketBuffer(struct macops* themacops, int id);
//extern __ramfunc int SendDebugPacket(struct macops* themacops, int id);

extern int ClearDebugPacketBuffer(struct macops* themacops, int id);
extern int SendDebugPacket(struct macops* themacops, int id);
extern int SendAllDebugPackets(struct macops* themacops);

//extern __ramfunc int AddDebugPacket8(struct macops* themacops, int id, INT8U data);
//extern __ramfunc int AddDebugPacket16(struct macops* themacops, int id, INT16U data);
//extern __ramfunc int AddDebugPacket32(struct macops* themacops, int id, INT32U data);

extern int AddDebugPacket8(struct macops* themacops, int id, INT8U data);
extern int AddDebugPacket16(struct macops* themacops, int id, INT16U data);
extern int AddDebugPacket32(struct macops* themacops, int id, INT32U data);

extern void MemoryDump(struct macops* themacops, DEBUG_MEMORY_DUMP_TYPES memoryDumpType, 
                       unsigned int startAddress, unsigned int endAddress);


#endif //H_DEBUG_H
