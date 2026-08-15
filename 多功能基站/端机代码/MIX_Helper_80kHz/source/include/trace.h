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
#ifndef H_TRACE_H
#define H_TRACE_H

#include "rfid_platform_types.h"

struct trace_ops
{
  unsigned int hst_trace;
  unsigned int currentFlags;
};

/* Trace Mechanism 
 * 
 * Enable/Disable via Host
 *   The TRACE_MASK_XXXX defines indicate which bits can be set to enable
 *   various traces.
 *   1) VREG - LOCAL
 *   2) VREG - HOST
 *   3) VREG - Pre Command Memory Dump
 *   4) VREG - Post Command Memory Dump
 *   5) TILDEN - LOCAL
 *   6) TILDEN - HOST
 *   7) TILDEN - Pre Command Memory Dump
 *   8) TILDEN - Post Command Memory Dump
 *   
 * User Marker Function
 *   A user can use the TraceAddPacketMarker function anywhere in the code to
 *   place a marker along with the Vreg and Tilden accesses.
 *   For example, in xmitInvPkt a marker can be placed to indicate a invenroty
 *   packet is being transmitted.
 *   User Markers can not be individually enabled or disable.
 *
 * Packet Formats
 *   Trace Packets are sent to the Host in the form of Debug Packets with ID
 *   DEBUG_ID_MAC_TRACE.  If the Memory dump bits are enabled then the packets
 *   are in the standard Memory dump format of Debug Packets with DEBUG_ID_MEMORY_DUMP.
 *
 */

extern int TraceInit(struct macops*);
extern int TraceDeInit(struct macops*);
//extern __ramfunc int TraceAddPacket(struct macops* themacops, int address, int data);
extern  int TraceAddPacket(struct macops* themacops, int address, int data);
extern int TraceAddPacketMarker(struct macops* themacops, int marker, int data);
extern int TraceBeginPackets(struct macops* themacops);
extern int TraceEndPackets(struct macops* themacops);
extern void TracePreMemoryDump(struct macops* themacops);
extern void TracePostMemoryDump(struct macops* themacops);
extern void TracePreProtocolMemoryDump(struct macops* themacops);
extern void TracePreLBTMemoryDump(struct macops* themacops);

#if INCLUDE_TRACE_MECHANISM
#define TRACE_SET_FLAGS(tHEMACOPS,fLAGS) tHEMACOPS->trace.currentFlags = (fLAGS)
#define TRACE_ADD_FLAGS(tHEMACOPS,fLAGS) tHEMACOPS->trace.currentFlags |= (fLAGS)
#define TRACE_ADD_FLAG_ERROR(tHEMACOPS,errorStatus) tHEMACOPS->trace.currentFlags |= (errorStatus != 0) ? TRACE_FLAG_ERROR : TRACE_FLAG_SUCCESS
#else // INCLUDE_TRACE_MECHANISM
#define TRACE_SET_FLAGS(tHEMACOPS,fLAGS)
#define TRACE_ADD_FLAGS(tHEMACOPS,fLAGS)
#define TRACE_ADD_FLAG_ERROR(tHEMACOPS,errorStatus)
#endif // INCLUDE_TRACE_MECHANISM


/* FLAG Defines */

#define TRACE_REGTYPE_SHIFT (0)
#define TRACE_REGTYPE_MASK  (0xF)
#define TRACE_ACCESS_SHIFT  (4)
#define TRACE_ACCESS_MASK   (1)
#define TRACE_SOURCE_SHIFT  (5)
#define TRACE_SOURCE_MASK   (1)
#define TRACE_ERROR_SHIFT   (6)
#define TRACE_ERROR_MASK    (1)

#define TRACE_VALUE_VREG    (0)
#define TRACE_VALUE_TILDEN  (1)
#define TRACE_VALUE_MARKER  (2)
#define TRACE_VALUE_READ    (0)
#define TRACE_VALUE_WRITE   (1)
#define TRACE_VALUE_LOCAL   (0)
#define TRACE_VALUE_HOST    (1)
#define TRACE_VALUE_SUCCESS (0)
#define TRACE_VALUE_ERROR   (1)

#define TRACE_FLAG_VREG      (TRACE_VALUE_VREG << TRACE_REGTYPE_SHIFT)
#define TRACE_FLAG_TILDEN    (TRACE_VALUE_TILDEN << TRACE_REGTYPE_SHIFT)
#define TRACE_FLAG_MARKER    (TRACE_VALUE_MARKER << TRACE_REGTYPE_SHIFT)
#define TRACE_FLAG_READ      (TRACE_VALUE_READ << TRACE_ACCESS_SHIFT)
#define TRACE_FLAG_WRITE     (TRACE_VALUE_WRITE << TRACE_ACCESS_SHIFT)
#define TRACE_FLAG_LOCAL     (TRACE_VALUE_LOCAL << TRACE_SOURCE_SHIFT)
#define TRACE_FLAG_HOST      (TRACE_VALUE_HOST << TRACE_SOURCE_SHIFT)
#define TRACE_FLAG_SUCCESS   (TRACE_VALUE_SUCCESS << TRACE_ERROR_SHIFT)
#define TRACE_FLAG_ERROR     (TRACE_VALUE_ERROR << TRACE_ERROR_SHIFT)
#define TRACE_FLAG_INIT      (TRACE_FLAG_VREG | TRACE_FLAG_READ | TRACE_FLAG_LOCAL | TRACE_FLAG_SUCCESS)


/* HST_TRACE Enable Bit Defines */

#define TRACE_MASK_ENABLE       (1<<0)

#define TRACE_MASK_VREG_LOCAL   (1<<4)
#define TRACE_MASK_VREG_HOST    (1<<5)
#define TRACE_MASK_VREG_PRE     (1<<6)
#define TRACE_MASK_VREG_POST    (1<<7)

#define TRACE_MASK_TILDEN_LOCAL    (1<<8)
#define TRACE_MASK_TILDEN_HOST     (1<<9)
#define TRACE_MASK_TILDEN_PRE      (1<<10)
#define TRACE_MASK_TILDEN_POST     (1<<11)
#define TRACE_MASK_TILDEN_PRE_PROT (1<<12)
#define TRACE_MASK_TILDEN_PRE_LBT  (1<<13)

#define HST_TRACE_DISABLE       (0)

#endif //H_TRACE_H
