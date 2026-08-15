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
#include <debug.h>
#include <trace.h>
#include <string.h>

#if INCLUDE_TRACE_MECHANISM

int TraceInit(struct macops* themacops)
{
  int returnValue;
  
  returnValue = SetDebugPacketAutoSendBytes(themacops, DEBUG_ID_MAC_TRACE, 0);
  themacops->trace.hst_trace = HST_TRACE_DISABLE;
  themacops->trace.currentFlags = TRACE_FLAG_INIT;
  
  return returnValue;
}

int TraceDeInit(struct macops* themacops)
{
  int returnValue;
  
  themacops->trace.hst_trace = HST_TRACE_DISABLE;
  returnValue = themacops->hostif.loc_wr_reg(HST_TRACE, 0);
  themacops->trace.currentFlags = TRACE_FLAG_INIT;

  ResetDebugPacket(themacops,DEBUG_ID_MAC_TRACE);
  
  return returnValue;
}

int TraceAddPacket(struct macops* themacops, int address, int data)
{
  int returnValue = 0;

  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    int enable = 0;
    int regtype = (themacops->trace.currentFlags >> TRACE_REGTYPE_SHIFT) & TRACE_REGTYPE_MASK;
    int source  = (themacops->trace.currentFlags >> TRACE_SOURCE_SHIFT) & TRACE_SOURCE_MASK;
      
    if ( (themacops->trace.hst_trace & TRACE_MASK_TILDEN_LOCAL) &&
         (regtype == TRACE_VALUE_TILDEN) &&
         (source == TRACE_VALUE_LOCAL) )
    {
      enable = 1; 
    }
    else if ( (themacops->trace.hst_trace & TRACE_MASK_VREG_LOCAL) && 
              (regtype == TRACE_VALUE_VREG) && 
              (source == TRACE_VALUE_LOCAL) )
    {
      enable = 1; 
    }
    else if ( (themacops->trace.hst_trace & TRACE_MASK_TILDEN_HOST) &&
              (regtype == TRACE_VALUE_TILDEN) &&
              (source == TRACE_VALUE_HOST) )
    {
      enable = 1; 
    }
    else if ( (themacops->trace.hst_trace & TRACE_MASK_VREG_HOST) &&
              (regtype == TRACE_VALUE_VREG) &&
              (source == TRACE_VALUE_HOST) )
    {
      enable = 1; 
    }
    else if ( regtype == TRACE_VALUE_MARKER )
    {
      enable = 1;
    }
    
    if ( enable )
    {
      returnValue |= AddDebugPacket32(themacops, DEBUG_ID_MAC_TRACE, (themacops->trace.currentFlags << 16) | address);
      returnValue |= AddDebugPacket32(themacops, DEBUG_ID_MAC_TRACE, data);
      themacops->trace.currentFlags = TRACE_FLAG_INIT;
    }
  }
  
  return returnValue;
}

int TraceAddPacketMarker(struct macops* themacops, int marker, int data)
{
  TRACE_SET_FLAGS(themacops,TRACE_FLAG_MARKER | TRACE_FLAG_LOCAL | TRACE_FLAG_WRITE );
  return TraceAddPacket(themacops, marker, data);
}

int TraceBeginPackets(struct macops* themacops)
{
  int returnValue = 0;
  
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    returnValue = SetDebugPacketAutoSendBytes(themacops, DEBUG_ID_MAC_TRACE, MAX_DEBUG_DATA_BYTES);
  }
  
  return returnValue;
}

int TraceEndPackets(struct macops* themacops)
{
  int returnValue = 0;
  
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    returnValue = SetDebugPacketAutoSendBytes(themacops, DEBUG_ID_MAC_TRACE, 0);
  }
  
  return returnValue;

}

void TracePreMemoryDump(struct macops* themacops)
{
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    if ( themacops->trace.hst_trace & TRACE_MASK_VREG_PRE )
    {
      MemoryDump(themacops, DEBUG_MEMORY_VREG, 0, 0xFFFF);
    }
    
    if ( themacops->trace.hst_trace & TRACE_MASK_TILDEN_PRE )
    {
      MemoryDump(themacops, DEBUG_MEMORY_TILDEN, 0, 0xFFFF);
    }
  }

}

void TracePostMemoryDump(struct macops* themacops)
{
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    if ( themacops->trace.hst_trace & TRACE_MASK_VREG_POST )
    {
      MemoryDump(themacops, DEBUG_MEMORY_VREG, 0, 0xFFFF);
    }
    
    if ( themacops->trace.hst_trace & TRACE_MASK_TILDEN_POST )
    {
      MemoryDump(themacops, DEBUG_MEMORY_TILDEN, 0, 0xFFFF);
    }
  }
}

void TracePreProtocolMemoryDump(struct macops* themacops)
{
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    if ( themacops->trace.hst_trace & TRACE_MASK_TILDEN_PRE_PROT )
    {
      MemoryDump(themacops, DEBUG_MEMORY_TILDEN, 0, 0xFFFF);
    }
  }
}

void TracePreLBTMemoryDump(struct macops* themacops)
{
  if ( themacops->trace.hst_trace & TRACE_MASK_ENABLE )
  {
    if ( themacops->trace.hst_trace & TRACE_MASK_TILDEN_PRE_LBT )
    {
      MemoryDump(themacops, DEBUG_MEMORY_TILDEN, 0, 0xFFFF);
    }
  }
}

#else // INCLUDE_TRACE_MECHANISM

int TraceInit(struct macops* themacops)
{
    return 0;
}

int TraceDeInit(struct macops* themacops)
{
    return 0;
}

int TraceAddPacket(struct macops* themacops, int address, int data)
{
    return 0;
}

int TraceAddPacketMarker(struct macops* themacops, int marker, int data)
{
    return 0;
}

int TraceBeginPackets(struct macops* themacops)
{
    return 0;
}

int TraceEndPackets(struct macops* themacops)
{
    return 0;
}

void TracePreMemoryDump(struct macops* themacops)
{
    return;
}

void TracePostMemoryDump(struct macops* themacops)
{
    return;
}

void TracePreProtocolMemoryDump(struct macops* themacops)
{
    return;
}

void TracePreLBTMemoryDump(struct macops* themacops)
{
    return;
}

#endif // INCLUDE_TRACE_MECHANISM
