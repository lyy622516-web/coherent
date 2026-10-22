#pragma once
// #include "stdafx.h"
#include "types_def.h"

#pragma pack(1)

#define PKT_COMMAND 0xAA
#define PKT_EVENT 0xBB

typedef struct CommonPktHeader
{
    uint8 PktType;      //1
    uint8 ErrorCode;    //1
    uint16 OpCode;      //2
    uint32 ParamsLength;//4
} t_CommonPktHeader;

typedef struct CommonPkt
{
    t_CommonPktHeader PktHeader;
    INT8U PktPayload[0]; // 0长度数组，用于结构体末尾，本身不占空间，用于可变长度缓存
} t_CommonPkt;

#pragma pack()

int PackData(uint16 OpCode, uint8 *pBuff, uint32 len, uint32 *sendLen);