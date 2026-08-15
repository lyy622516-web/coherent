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
#include <string.h>
#include <rftc_profiles.h>

extern struct reg_block* reg_blocks[];
extern FM13RD_ADDR_RANGE_t xcvr_address_ranges[];

int DebugInit(struct macops* themacops)
{
    int id;
    for ( id = 0; id < DEBUG_ID_SIZE; id++)
    {
        ResetDebugPacket(themacops,id);
    }

    return 0;
}

int SetDebugPacketAutoSendBytes(struct macops* themacops, int id, int autoSendBytes)
{
    // Auto Send value of 0 turns Auto Send Off

    // Validate Debug Id
    if ( DEBUG_ID_SIZE <= id )
    {
        macerrno = HOSTIF_ERR_DEBUGID;
        return -1;
    }

    // Validate Auto Send less than max
    if ( MAX_DEBUG_DATA_BYTES < autoSendBytes )
    {
        macerrno = HOSTIF_ERR_DEBUGOVERFLOW;
        return -1;
    }

    // Send out any data that is larger than the new AutoSendBytes size
    if ( (autoSendBytes <= themacops->debugdata[id].bytes) &&
            (themacops->debugdata[id].bytes != 0)  )
    {
        SendDebugPacket(themacops,id);
    }

    themacops->debugdata[id].autoSendBytes = autoSendBytes;

    return 0;
}


int AddDebugPacket(struct macops* themacops, int id, int data, DEBUG_DATA_TYPES dataType)
{
    void *bufferPointer;

    // Validate Debug Id
    if ( DEBUG_ID_SIZE <= id )
    {
        macerrno = HOSTIF_ERR_DEBUGID;
        return -1;
    }

    // Do nothing if Auto Send is -1 (Host Tx sending out Debug Packet)
    if ( themacops->debugdata[id].autoSendBytes == -1 )
    {
        themacops->debugdata[id].underflow = 1;
        return -1;
    }

    // Validate byte count less than max when Auto Send == 0 (Auto Send Off) before adding value
    // Do nothing is Auto Send is off and there is an overflow
    if ( (MAX_DEBUG_DATA_BYTES < themacops->debugdata[id].bytes) &&
            ( 0 == themacops->debugdata[id].autoSendBytes ) )
    {
        return -1;
    }

    // Add value based on type
    bufferPointer = &themacops->debugdata[id].buffer[themacops->debugdata[id].bytes];

    switch (dataType)
    {
    case DEBUG_DATA_TYPE_8:
        *(INT8U*)bufferPointer = (INT8U)(data & 0xFF);
        themacops->debugdata[id].bytes += 1;
        break;
    case DEBUG_DATA_TYPE_16:
        *(INT16U*)bufferPointer = (INT16U)(data & 0xFFFF);
        themacops->debugdata[id].bytes += 2;
        break;
    case DEBUG_DATA_TYPE_32:
    default:
        *(INT32U*)bufferPointer = (INT32U)(data & 0xFFFFFFFF);
        themacops->debugdata[id].bytes += 4;
        break;
    }

    // Set Data Type Value
    if ( themacops->debugdata[id].dataType != dataType )
    {
        if ( DEBUG_DATA_TYPE_UNDEFINED == themacops->debugdata[id].dataType )
        {
            themacops->debugdata[id].dataType = dataType;
        }
        else
        {
            themacops->debugdata[id].dataType = DEBUG_DATA_TYPE_MIXED;
        }
    }

    // Check Auto Send watermark to send packet after adding value
    if ( (themacops->debugdata[id].autoSendBytes <= themacops->debugdata[id].bytes) &&
            ( 0 != themacops->debugdata[id].autoSendBytes ) )
    {
        if ( 0 != SendDebugPacket(themacops,id) )
        {
            return -1;
        }
    }

    return 0;
}

int AddDebugPacket32(struct macops* themacops, int id, INT32U data)
{
    return AddDebugPacket(themacops, id, (int)data, DEBUG_DATA_TYPE_32);
}

int AddDebugPacket16(struct macops* themacops, int id, INT16U data)
{
    return AddDebugPacket(themacops, id, (int)data, DEBUG_DATA_TYPE_16);
}

int AddDebugPacket8(struct macops* themacops, int id, INT8U data)
{
    return AddDebugPacket(themacops, id, (int)data, DEBUG_DATA_TYPE_8);
}

int SendDebugPacket(struct macops* themacops, int id)
{
    struct hostpkt_debug *packet;
    struct hostif_txflags txflags;
    unsigned int txlen;
    int txret;
    int pad;
    int overflow = 0;
    int underflow = 0;

    int cachedAutoSend = themacops->debugdata[id].autoSendBytes;

    // Max Packet plus 32 bit 0 fill at end of buffer
    INT8U packetBuffer[MAX_PACKET_BYTES+sizeof(INT32U)];

    // Validate Packet id
    if ( DEBUG_ID_SIZE <= id )
    {
        macerrno = HOSTIF_ERR_DEBUGID;
        return -1;
    }

    // Validate Overflow detection
    if ( MAX_DEBUG_DATA_BYTES < themacops->debugdata[id].bytes )
    {
        themacops->debugdata[id].bytes = MAX_DEBUG_DATA_BYTES;
        overflow = 1;
    }

    // Set Underflow detection
    underflow = themacops->debugdata[id].underflow;

    // Determine Pad size
    pad = ( 4 - (themacops->debugdata[id].bytes % 4) ) % 4;;

    // Setup Packet with version, type, flags, length and debug id
    packet = (struct hostpkt_debug*)packetBuffer;
    packet->cmn.pkt_ver  = RFID_PACKET_VER_DEBUG;
    packet->cmn.pkt_type = RFID_PACKET_TYPE_DEBUG;
    packet->cmn.pkt_len  = (themacops->debugdata[id].bytes + DEBUG_DATA_PACKET_SUB_HEADER_BYTES) >> 2;
    if ( pad > 0 )
    {
        packet->cmn.pkt_len++;
    }
    packet->cmn.flags = ( overflow << 0 ) |
                        ( underflow << 1) |
                        ( (themacops->debugdata[id].dataType & 0x3) << 2 ) |
                        ( pad << 6 );
    packet->cmn.res0 = 0;
    packet->id = id;
    packet->counter = ++themacops->debugdata[id].counter;

    // Copy Debug Buffer to packet (32 bit boundary)
    memcpy(&packet->debug_data, &themacops->debugdata[id].buffer, themacops->debugdata[id].bytes);

    // Fill the End of the Buffer with 0s, padding when not on a 32-bit boundary.
    // Worst case when single byte needs 3 to be padded.
    packet->debug_data[themacops->debugdata[id].bytes] = 0;
    packet->debug_data[themacops->debugdata[id].bytes+1] = 0;
    packet->debug_data[themacops->debugdata[id].bytes+2] = 0;

    // Clear out Debug Packet
    ClearDebugPacketBuffer(themacops, id);

    // Finalize packet with timestamp
    themacops->cpu.get_msctr(&packet->ms_ctr);

    // Setup Host TX
    txflags.flags = HOSTTX_BLOCK;
    txflags.timeout = 0;
    txlen = RFID_PACKET_FULL_BYTE_LEN(packet->cmn.pkt_len);

    themacops->debugdata[id].autoSendBytes = -1;
    txret = themacops->hostif.tx((unsigned char*)packet, &txlen, &txflags);
    themacops->debugdata[id].autoSendBytes = cachedAutoSend;

    if((txret != HOSTIF_IO_OK) && (txret != HOSTIF_IO_CANCEL) )
    {
        return -1;
    }

    return 0;
}

int ResetDebugPacket(struct macops* themacops, int id)
{
    themacops->debugdata[id].autoSendBytes = MAX_DEBUG_DATA_BYTES;
    themacops->debugdata[id].underflow = 0;
    themacops->debugdata[id].dataType = DEBUG_DATA_TYPE_UNDEFINED;
    themacops->debugdata[id].bytes = 0;
    themacops->debugdata[id].counter = 0;
    return 0;
}

int ClearDebugPacketBuffer(struct macops* themacops, int id)
{
    themacops->debugdata[id].dataType = DEBUG_DATA_TYPE_UNDEFINED;
    themacops->debugdata[id].bytes = 0;
    return 0;
}

int SendAllDebugPackets(struct macops* themacops)
{
    for (int index=0; index < DEBUG_ID_SIZE; index++)
    {
        if ( SendDebugPacket(themacops, index) != 0 )
        {
            return -1;
        }
    }

    return 0;
}

void MemoryDump(struct macops* themacops, DEBUG_MEMORY_DUMP_TYPES memoryDumpType, unsigned int startAddress, unsigned int endAddress)
{
    /* Address for Type DEBUG_MEMORY_ROM and DEBUG_MEMORY_RAM is in
       4 Int32 (16 Bytes) Blocks
               Address 0 is 0x000000
               Address 1 is 0x000010
               Address 2 is 0x000020 */
    unsigned int size = 0;
    unsigned int *address = 0;
    unsigned int tildenIndex = 0;
    INT16U data16;
    INT32U data32;
    unsigned int flag = (memoryDumpType << 24);
    unsigned int savedMacError = macerrno;
    unsigned int savedHstTrace = themacops->trace.hst_trace;

    themacops->trace.hst_trace = 0;

    ResetDebugPacket(themacops,DEBUG_ID_MEMORY_DUMP);

    switch ( memoryDumpType )
    {
    case DEBUG_MEMORY_VREG:
        for ( int index=startAddress; index <= endAddress; index++ )
        {
            if ( (reg_blocks[REG_GETBLOCKADDR(index)] != 0) &&
                    (REG_GETREGADDR(index) < (reg_blocks[REG_GETBLOCKADDR(index)]->block_addr_len & 0xFF)) )
            {
                if ( themacops->hostif.loc_rd_reg(index, &data32) == 0 )
                {
                    AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,index|flag);
                    AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,data32);
                }
            }
            else
            {
                index = ((REG_GETBLOCKADDR(index)+1) << 8) - 1;
            }
        }
        break;

    case DEBUG_MEMORY_TILDEN:
        for ( int index=startAddress; (index <= endAddress) && (xcvr_address_ranges[tildenIndex].addrRangeStart != 0xFFFF); index++ )
        {

            if ( index > xcvr_address_ranges[tildenIndex].addrRangeEnd )
            {
                tildenIndex++;
                index = xcvr_address_ranges[tildenIndex].addrRangeStart;
            }

            if ( (index != 0xFFFF) && (themacops->FM13RDif.rd_reg(index, &data16) == 0) )
            {
                AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,index|flag);
                AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,(INT32U)data16);
            }
        }
        break;

    case DEBUG_MEMORY_OEM:
        for ( int index=startAddress; (index <= endAddress) && (index <= OEMCFGADDR_LAST); index++ )
        {
            if ( themacops->oemcfg.local_read(index, &data32) == 0 )
            {
                AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,index|flag);
                AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,data32);
            }
        }
        break;

    case DEBUG_MEMORY_ROM:
        size = (endAddress - startAddress + 1) << 2;
        address = (unsigned int*)(startAddress << 4);

        for ( int index=0 ; (index < size) && (address < (unsigned int*)0x40000); index++ )
        {
            AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,(INT32U)address|flag);
            AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,*address);
            address++;
        }
        break;

    case DEBUG_MEMORY_RAM:
        size = (endAddress - startAddress + 1) << 2;
        address = (unsigned int*)(startAddress << 4);

        for ( int index=0 ; (index < size) && (address < (unsigned int*)0x10000); index++ )
        {
            AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,((INT32U)address + 0x200000)|flag);
            AddDebugPacket32(themacops,DEBUG_ID_MEMORY_DUMP,*((unsigned int*)((INT32U)address + 0x200000)));
            address++;
        }
        break;


    default:
        break;
    }

    macerrno = savedMacError;
    themacops->trace.hst_trace = savedHstTrace;

    SendDebugPacket(themacops,DEBUG_ID_MEMORY_DUMP);
}
