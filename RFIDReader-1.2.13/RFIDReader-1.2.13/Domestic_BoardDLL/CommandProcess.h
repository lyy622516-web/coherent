#pragma once
#include "Domestic_BoardDll.h"
#include "types_def.h"

#define BUFFER_SIZE 4096
/* the number of receiving inventory packet one time */
#define RECV_INV_PACKET_NUM 200
/* receive inventory EPC length */
#define RECV_INV_EPC_LENGTH 16
/* inventory timeout value */
#define RECEIVE_TIMEOUT_S 8
#define INVENTORY_TIMEOUT_S 20
#define INVENTORY_TIMEOUT (INVENTORY_TIMEOUT_S * 1000)

/* command operation code */
enum
{
    OP_UNKNOW_CMD,             // 0x00
    OP_INIT_READER,            // 0x01
    OP_GET_ANT_CONFIG,         // 0x02
    OP_SET_ANT_CONFIG,         // 0x03
    OP_INVENTORY_TAG,          // 0x04
    OP_LOCK_TAG,               // 0x05
    OP_KILL_TAG,               // 0x06
    OP_RESET_READER,           // 0x07
    OP_CLOSE_READER,           // 0x08
    OP_READ,                   // 0x09
    OP_WRITE,                  // 0x0A
    OP_ERASE,                  // 0x0B
    OP_GETSEC,                 // 0x0C
    OP_TEST,                   // 0x0D
    OP_INITTAG,                // 0x0E
    OP_SP_WRITE_TID,           // 0x0F
    OP_SP_TIME_CORRECT,        // 0x10
    OP_INIT_CONFIG_REG,        // 0x11
    OP_BLOCK_PERMALOCK_TAG_6C, // 0x12
    OP_INVENTORY_6C,           // 0x13
    OP_LOCK_TAG_6C,            // 0x14
    OP_KILL_TAG_6C,            // 0x15
    OP_READ_TAG_6C,            // 0x16
    OP_WRITE_TAG_6C,           // 0x17
    OP_BLOCK_WRITE_TAG_6C,     // 0x18
    OP_BLOCK_ERASE_TAG_6C,     // 0x19
    OP_RESUME,                 // 0x1a
    OP_FDM_INVENTORY,          // 0x1b
    OP_FDM_CHANNEL_CONFIG,     // 0x1c
    OP_FDM_SLEEP_CONFIG,       // 0x1d
    OP_FDM_BUILDGRP,           // 0x1e

    OP_CODE_MAX_NUM
};

#pragma pack(1)

typedef struct AntennaParams
{
    INT32U nAntenna;
    ANTENNA_CONFIG antennaConfig;
} ANTENNA_PARAMS;

typedef struct RecvParams
{
    uint32 recvLen;
    uint32 timeout;
} RecvParams_t;

#pragma pack()

typedef int (*pCommandFunc)(void *privateData);

extern unsigned char sendBuff[];
extern unsigned char recvBuff[];

#define REGISTER_FUNC(dst, src) \
    do                          \
    {                           \
        dst = src;              \
    } while (0)

extern pCommandFunc pCommandSendFunc;
extern pCommandFunc pCommandRecvFunc;
/*
 * Function: pack data
 * Opcode: command operation code
 * pBuff:  source data
 * len:    source data length
 * sendLen:return length of packet
 */
int PackData(uint16 OpCode, uint8 *pBuff, uint32 len, uint32 *sendLen);

/*
 * Command Process function: send to controller
 * opCode: command operation code
 * params: command params and some opcode return value
 * len:    length of command params
 * pReadBuff: return read data, such as USER,TID
 * pInventoryCallback: Inventory call back function pointer
 */
int CommandProcessFunc(uint16 opCode, uint8 *params, uint32 len, uint8 *pReadBuff);

int CommandProcessCommonFunc(uint16 opCode, uint8 *params, uint32 len);

// DWORD CALLBACK InvTimeoutThread(PVOID pvoid);