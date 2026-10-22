#include "types_def.h"
#include "Domestic_BoardDll.h"
#include "CommandProcess.h"
#include "pcServer.h"
#include "PktFormat.h"
#include <Windows.h>

unsigned char sendBuff[BUFFER_SIZE];
unsigned char recvBuff[BUFFER_SIZE];

/* Default serial interface*/
pCommandFunc pCommandSendFunc = &CommSendData;
pCommandFunc pCommandRecvFunc = &CommRecvData;
PUserCallback pInventoryCallback;

INT8U buffer[1024] = {0};

enum
{
    enNoTest,
    enFDMInventory,
    enFDMConfigF, // 使用？
    enFDMConfigS,
    en6CInventory,

};

static int testCMD = enNoTest;

#pragma region RFID_6C

Domestic_Board_API INT16U InitReader(PINITGBCONFIG pinitconfig)
{
    return CommandProcessCommonFunc(OP_INIT_READER, (INT8U *)pinitconfig, sizeof(INITGBCONFIG));
}

Domestic_Board_API INT16U SetANTConfiguration(INT32U nAntenna, ANTENNA_CONFIG *pAntConfig)
{
    ANTENNA_PARAMS antennaParams;
    antennaParams.nAntenna = nAntenna;
    antennaParams.antennaConfig = *pAntConfig;
    return CommandProcessCommonFunc(OP_SET_ANT_CONFIG, (INT8U *)&antennaParams, sizeof(ANTENNA_PARAMS));
}

Domestic_Board_API INT16U InventoryTag(PINVENTORY_GB_CONFIG pinvgbconfig, INVENTORY_ANT inventAnt[ANT_NUMS], PUserCallback pcallBackFun)
{
    pInventoryCallback = pcallBackFun;
    memset(buffer, 0, 1024);
    // 数据打包顺序sotrcmd,sortcmd.mask,queryconfig
    memcpy(buffer, (INT8U *)(&(pinvgbconfig->sortCmd)), sizeof(SORT_PARAM));
    INT8U maskBytes = pinvgbconfig->sortCmd.matchLength / 8;
    if (pinvgbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(SORT_PARAM), pinvgbconfig->sortCmd.pMask, maskBytes);
    memcpy(buffer + sizeof(SORT_PARAM) + maskBytes, (INT8U *)(&(pinvgbconfig->queryCmd)), sizeof(QUERY_CONFIG));
    INT8U totalLen = sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG);
    return CommandProcessCommonFunc(OP_INVENTORY_TAG, buffer, totalLen);
}

Domestic_Board_API INT16U ReadGBTag(PREADGBCONFIG preadgbconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,readCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&preadgbconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = preadgbconfig->sortCmd.matchLength / 8;
    if (preadgbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           preadgbconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&preadgbconfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           &preadgbconfig->comalg,
           sizeof(INT8U));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U),
           (INT8U *)(&preadgbconfig->accessCmd),
           sizeof(ACCESSGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA),
           (INT8U *)(&preadgbconfig->readCmd),
           sizeof(READGBDATA));
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(READGBDATA);
    return CommandProcessFunc(OP_READ, buffer, totalLen, (INT8U *)preadgbconfig->readCmd.pBuff);
}

Domestic_Board_API INT16U WriteGBTag(PWRITEGBCONFIG pwritegbconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,writeCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&pwritegbconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = pwritegbconfig->sortCmd.matchLength / 8;
    if (pwritegbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           pwritegbconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&pwritegbconfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           &pwritegbconfig->comalg,
           sizeof(INT8U));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U),
           (INT8U *)(&pwritegbconfig->accessCmd),
           sizeof(ACCESSGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA),
           (INT8U *)(&pwritegbconfig->writeCmd),
           sizeof(WRITEGBDATA));
    INT8U writeBytes = pwritegbconfig->writeCmd.wordLength * 2;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(WRITEGBDATA),
           pwritegbconfig->writeCmd.pBuff,
           writeBytes);
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(WRITEGBDATA) + writeBytes;
    return CommandProcessCommonFunc(OP_WRITE, buffer, totalLen);
}

Domestic_Board_API INT16U LockTag(PLOCKGBCONFIG plockgbconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,lockCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&plockgbconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = plockgbconfig->sortCmd.matchLength / 8;
    if (plockgbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           plockgbconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&plockgbconfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           &plockgbconfig->comalg,
           sizeof(INT8U));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U),
           (INT8U *)(&plockgbconfig->accessCmd),
           sizeof(ACCESSGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA),
           (INT8U *)(&plockgbconfig->lockCmd),
           sizeof(LOCKGBDATA));
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(LOCKGBDATA);
    return CommandProcessCommonFunc(OP_LOCK_TAG, buffer, totalLen);
}

Domestic_Board_API INT16U KillTag(PKILLGBCONFIG pkillgbconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,lockCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&pkillgbconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = pkillgbconfig->sortCmd.matchLength / 8;
    if (pkillgbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           pkillgbconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&pkillgbconfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           &pkillgbconfig->comalg,
           sizeof(INT8U));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U),
           (INT8U *)(&pkillgbconfig->accessCmd),
           sizeof(ACCESSGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA),
           (INT8U *)(&pkillgbconfig->killCmd),
           sizeof(KILLGBDATA));
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(KILLGBDATA);
    return CommandProcessCommonFunc(OP_KILL_TAG, buffer, totalLen);
}

Domestic_Board_API INT16U EraseGBTag(PERASEGBCONFIG perasegbconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,eraseCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&perasegbconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = perasegbconfig->sortCmd.matchLength / 8;
    if (perasegbconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           perasegbconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&perasegbconfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           &perasegbconfig->comalg,
           sizeof(INT8U));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U),
           (INT8U *)(&perasegbconfig->accessCmd),
           sizeof(ACCESSGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA),
           (INT8U *)(&perasegbconfig->earseCmd),
           sizeof(KILLGBDATA));
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(INT8U) + sizeof(ACCESSGBDATA) + sizeof(KILLGBDATA);
    return CommandProcessCommonFunc(OP_ERASE, buffer, totalLen);
}

Domestic_Board_API INT16U GetSecGBTag(PGETSECCONFIG pgetsecconfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,comalg,accessCmd,eraseCmd,*pData用于保存回传的数据
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&pgetsecconfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = pgetsecconfig->sortCmd.matchLength / 8;
    if (pgetsecconfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           pgetsecconfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&pgetsecconfig->queryCmd),
           sizeof(QUERY_CONFIG));

    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG);
    return CommandProcessCommonFunc(OP_GETSEC, buffer, totalLen);
}

Domestic_Board_API INT16U TestReader(INT8U *params)
{
    return CommandProcessCommonFunc(OP_TEST, params, *params);
}

Domestic_Board_API INT16U InitTag(INT8U *params)
{
    return CommandProcessCommonFunc(OP_INITTAG, params, *params);
}

Domestic_Board_API INT16U InitConfigReg(INT8U *params)
{
    return CommandProcessCommonFunc(OP_INIT_CONFIG_REG, params, *params);
}

Domestic_Board_API INT16U spTimeCollect()
{
    return CommandProcessCommonFunc(OP_SP_TIME_CORRECT, NULL, 0);
}

Domestic_Board_API INT16U spWriteTID(PSPWRITEGBCONFIG pSpWriteGBConfig, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    // 数据打包顺序epcLen, epc, sortcmd,sortcmd.mask,queryconfig,pSpWriteGBConfig
    memcpy(buffer,
           (INT8U *)&(pEpc->epcLen),
           sizeof(pEpc->epcLen));
    memcpy(buffer + sizeof(pEpc->epcLen),
           pEpc->epc,
           pEpc->epcLen);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen,
           (INT8U *)(&pSpWriteGBConfig->sortCmd),
           sizeof(SORT_PARAM));
    INT8U maskBytes = pSpWriteGBConfig->sortCmd.matchLength / 8;
    if (pSpWriteGBConfig->sortCmd.matchLength % 8)
        ++maskBytes;
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM),
           pSpWriteGBConfig->sortCmd.pMask,
           maskBytes);
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes,
           (INT8U *)(&pSpWriteGBConfig->queryCmd),
           sizeof(QUERY_CONFIG));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG),
           (INT8U *)(&pSpWriteGBConfig->writeTidCmd),
           sizeof(SPWRITEGBDATA));
    memcpy(buffer + sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(SPWRITEGBDATA),
           pSpWriteGBConfig->writeTidCmd.pBuff,
           2);
    INT8U totalLen = sizeof(pEpc->epcLen) + pEpc->epcLen + sizeof(SORT_PARAM) + maskBytes + sizeof(QUERY_CONFIG) + sizeof(SPWRITEGBDATA) + 2;
    return CommandProcessCommonFunc(OP_SP_WRITE_TID, buffer, totalLen);
}

/*************************************************以下是6C的命令***********************************************/

Domestic_Board_API INT16U InventoryTag_6C(inventory_6c *pinv_6c, INVENTORY_ANT inventAnt[ANT_NUMS], PUserCallback pcallBackFun)
{
    INT8U recvBuff[1024];
    memset(recvBuff, 0, 1024);

    pInventoryCallback = pcallBackFun;
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd
    int len = 0;
    memcpy(buffer + len, &(pinv_6c->select_6c), sizeof(pinv_6c->select_6c));
    len += sizeof(pinv_6c->select_6c);
    int mask_byte = pinv_6c->select_6c._6c_length / 8;
    if (pinv_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pinv_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pinv_6c->query_6c), sizeof(pinv_6c->query_6c));
    len += sizeof(pinv_6c->query_6c);
    return CommandProcessFunc(OP_INVENTORY_6C, buffer, len, recvBuff);
}

Domestic_Board_API INT16U LockTag_6C(lock_tag_6c *plock_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_lock_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(plock_6c->select_6c), sizeof(plock_6c->select_6c));
    len += sizeof(plock_6c->select_6c);
    int mask_byte = plock_6c->select_6c._6c_length / 8;
    if (plock_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, plock_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(plock_6c->query_6c), sizeof(plock_6c->query_6c));
    len += sizeof(plock_6c->query_6c);
    memcpy(buffer + len, &(plock_6c->access_6c), sizeof(plock_6c->access_6c));
    len += sizeof(plock_6c->access_6c);
    memcpy(buffer + len, &(plock_6c->lock_6c), sizeof(plock_6c->lock_6c));
    len += sizeof(plock_6c->lock_6c);
    return CommandProcessCommonFunc(OP_LOCK_TAG_6C, buffer, len);
}

Domestic_Board_API INT16U KillTag_6C(kill_tag_6c *pkill_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_kill_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pkill_6c->select_6c), sizeof(pkill_6c->select_6c));
    len += sizeof(pkill_6c->select_6c);
    int mask_byte = pkill_6c->select_6c._6c_length / 8;
    if (pkill_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pkill_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pkill_6c->query_6c), sizeof(pkill_6c->query_6c));
    len += sizeof(pkill_6c->query_6c);
    memcpy(buffer + len, &(pkill_6c->access_6c), sizeof(pkill_6c->access_6c));
    len += sizeof(pkill_6c->access_6c);
    memcpy(buffer + len, &(pkill_6c->kill_6c), sizeof(pkill_6c->kill_6c));
    len += sizeof(pkill_6c->kill_6c);
    return CommandProcessCommonFunc(OP_KILL_TAG_6C, buffer, len);
}

Domestic_Board_API INT16U ReadTag_6C(read_tag_6c *pread_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_read_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pread_6c->select_6c), sizeof(pread_6c->select_6c));
    len += sizeof(pread_6c->select_6c);
    int mask_byte = pread_6c->select_6c._6c_length / 8;
    if (pread_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pread_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pread_6c->query_6c), sizeof(pread_6c->query_6c));
    len += sizeof(pread_6c->query_6c);
    memcpy(buffer + len, &(pread_6c->access_6c), sizeof(pread_6c->access_6c));
    len += sizeof(pread_6c->access_6c);
    memcpy(buffer + len, &(pread_6c->read_6c), sizeof(pread_6c->read_6c));
    len += sizeof(pread_6c->read_6c);
    return CommandProcessFunc(OP_READ_TAG_6C, buffer, len, pread_6c->read_6c._6c_read_dataptr);
}

Domestic_Board_API INT16U WriteTag_6C(write_tag_6c *pwrite_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_write_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pwrite_6c->select_6c), sizeof(pwrite_6c->select_6c));
    len += sizeof(pwrite_6c->select_6c);
    int mask_byte = pwrite_6c->select_6c._6c_length / 8;
    if (pwrite_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pwrite_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pwrite_6c->query_6c), sizeof(pwrite_6c->query_6c));
    len += sizeof(pwrite_6c->query_6c);
    memcpy(buffer + len, &(pwrite_6c->access_6c), sizeof(pwrite_6c->access_6c));
    len += sizeof(pwrite_6c->access_6c);
    memcpy(buffer + len, &(pwrite_6c->write_6c), sizeof(pwrite_6c->write_6c));
    len += sizeof(pwrite_6c->write_6c);
    return CommandProcessCommonFunc(OP_WRITE_TAG_6C, buffer, len);
}

Domestic_Board_API INT16U BlockWriteTag_6C(block_write_tag_6c *pblockwrite_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_blockwrite_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pblockwrite_6c->select_6c), sizeof(pblockwrite_6c->select_6c));
    len += sizeof(pblockwrite_6c->select_6c);
    int mask_byte = pblockwrite_6c->select_6c._6c_length / 8;
    if (pblockwrite_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pblockwrite_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pblockwrite_6c->query_6c), sizeof(pblockwrite_6c->query_6c));
    len += sizeof(pblockwrite_6c->query_6c);
    memcpy(buffer + len, &(pblockwrite_6c->access_6c), sizeof(pblockwrite_6c->access_6c));
    len += sizeof(pblockwrite_6c->access_6c);
    memcpy(buffer + len, &(pblockwrite_6c->blockwrite_6c), sizeof(pblockwrite_6c->blockwrite_6c));
    len += sizeof(pblockwrite_6c->blockwrite_6c);
    memcpy(buffer + len, pblockwrite_6c->blockwrite_6c._6c_data, pblockwrite_6c->blockwrite_6c._6c_wordcount * 2);
    len += pblockwrite_6c->blockwrite_6c._6c_wordcount * 2;
    return CommandProcessCommonFunc(OP_BLOCK_WRITE_TAG_6C, buffer, len);
}

Domestic_Board_API INT16U BlockEraseTag_6C(block_erase_tag_6c *pblockerase_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_blockerase_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pblockerase_6c->select_6c), sizeof(pblockerase_6c->select_6c));
    len += sizeof(pblockerase_6c->select_6c);
    int mask_byte = pblockerase_6c->select_6c._6c_length / 8;
    if (pblockerase_6c->select_6c._6c_length % 8)
    {
        mask_byte += 1;
    }
    memcpy(buffer + len, pblockerase_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pblockerase_6c->query_6c), sizeof(pblockerase_6c->query_6c));
    len += sizeof(pblockerase_6c->query_6c);
    memcpy(buffer + len, &(pblockerase_6c->access_6c), sizeof(pblockerase_6c->access_6c));
    len += sizeof(pblockerase_6c->access_6c);
    memcpy(buffer + len, &(pblockerase_6c->blockerase_6c), sizeof(pblockerase_6c->blockerase_6c));
    len += sizeof(pblockerase_6c->blockerase_6c);
    return CommandProcessCommonFunc(OP_BLOCK_ERASE_TAG_6C, buffer, len);
}

Domestic_Board_API INT16U BlockPermalockTag_6C(block_permalock_tag_6c *pblockpermalock_6c, EPC *pEpc)
{
    // 初始化数据包存放数组
    memset(buffer, 0, 1024);
    // 将数据内容拷贝进数组buffer中
    int len = 0;
    // 数据拷贝顺序epcLen, epc, _6c_select_cmd, _6c_query_cmd, _6c_access_cmd, _6c_blockpermalock_cmd
    memcpy(buffer + len, &(pEpc->epcLen), sizeof(pEpc->epcLen));
    len += sizeof(pEpc->epcLen);
    memcpy(buffer + len, pEpc->epc, pEpc->epcLen);
    len += pEpc->epcLen;
    memcpy(buffer + len, &(pblockpermalock_6c->select_6c), sizeof(pblockpermalock_6c->select_6c));
    len += sizeof(pblockpermalock_6c->select_6c);
    int mask_byte = pblockpermalock_6c->select_6c._6c_length / 8;
    if (pblockpermalock_6c->select_6c._6c_length % 8)
        mask_byte += 1;
    memcpy(buffer + len, pblockpermalock_6c->select_6c._6c_maskval, mask_byte);
    len += mask_byte;
    memcpy(buffer + len, &(pblockpermalock_6c->query_6c), sizeof(pblockpermalock_6c->query_6c));
    len += sizeof(pblockpermalock_6c->query_6c);
    memcpy(buffer + len, &(pblockpermalock_6c->access_6c), sizeof(pblockpermalock_6c->access_6c));
    len += sizeof(pblockpermalock_6c->access_6c);
    memcpy(buffer + len, &(pblockpermalock_6c->blockpermalock_6c), sizeof(pblockpermalock_6c->blockpermalock_6c));
    len += sizeof(pblockpermalock_6c->blockpermalock_6c);
    memcpy(buffer + len, pblockpermalock_6c->blockpermalock_6c._6c_mask, pblockpermalock_6c->blockpermalock_6c._6c_blockrange * 2);
    len += pblockpermalock_6c->blockpermalock_6c._6c_blockrange * 2;
    return CommandProcessCommonFunc(OP_BLOCK_PERMALOCK_TAG_6C, buffer, len);
}

#pragma endregion

#pragma region FDM

Domestic_Board_API INT16U InventoryTag_FDM(inventory_FDM *pinvgbconfig, INVENTORY_ANT inventAnt[ANT_NUMS], PUserCallback pcallBackFun)
{
    INT8U recvBuff[1024];
    memset(recvBuff, 0, 1024);

    pInventoryCallback = pcallBackFun;
    memset(buffer, 0, 1024);
    // 数据打包顺序sotrcmd,sortcmd.mask,queryconfig
    memcpy(buffer, (INT8U *)(&(pinvgbconfig->rc)), sizeof(_FDM_RC_cmd));
    memcpy(buffer + sizeof(_FDM_RC_cmd), (INT8U *)(&(pinvgbconfig->ss)), sizeof(_FDM_SS_cmd));
    memcpy(buffer + sizeof(_FDM_RC_cmd) + sizeof(_FDM_SS_cmd), (INT8U *)(&(pinvgbconfig->sa)), sizeof(_FDM_SA_cmd));
    INT8U totalLen = sizeof(_FDM_RC_cmd) + sizeof(_FDM_SS_cmd) + sizeof(_FDM_SA_cmd);
    return CommandProcessFunc(OP_FDM_INVENTORY, buffer, totalLen, recvBuff);
}

Domestic_Board_API INT16U configure_F_FDM(INT8U *pSCcmd, int len, INT8U *buffer)
{
    INT8U recvBuff[1024];
    memset(buffer, 0, 1024);
    memset(recvBuff, 0, 1024);
    memcpy(buffer, pSCcmd, len);

    int ret = CommandProcessFunc(OP_FDM_CHANNEL_CONFIG, buffer, len, recvBuff);
    memcpy(buffer, recvBuff, 1024);
    /*
     * the buff returned is EPC + CRC, I need to check it with the values in the list
     */
    return RFID_NO_ERROR;
}

Domestic_Board_API INT16U configure_S_FDM(INT8U *pSCcmd, int len, EPC *pEpc)
{
    memset(buffer, 0, 1024);
    memset(recvBuff, 0, 1024);
    memcpy(buffer, pSCcmd, len);

    int ret = CommandProcessCommonFunc(OP_FDM_SLEEP_CONFIG, buffer, len);

    return RFID_NO_ERROR;
}

Domestic_Board_API INT16U BuildGrp_FDM(INT8U *pcmd)
{
    INT8U recvBuff[1024];
    memset(buffer, 0, 1024);
    memset(recvBuff, 0, 1024);
    memcpy(buffer, pcmd, 4);

    int ret = CommandProcessFunc(OP_FDM_BUILDGRP, buffer, 4, recvBuff);
    
    if (ret == 0)
    {
        if (recvBuff[0] == pcmd[2])
        {
            return RFID_NO_ERROR;
        }
        else
        {
            return RFID_BUILD_ID_FAIL;
        }
    }
    return ret;
}

#pragma endregion

int PackData(uint16 OpCode, uint8 *pBuff, uint32 len, uint32 *sendLen)
{
    t_CommonPkt *pCommonPkt = (t_CommonPkt *)sendBuff;
    t_CommonPktHeader *pCommonPktHeader = &pCommonPkt->PktHeader;
    pCommonPktHeader->ErrorCode = 0;
    pCommonPktHeader->OpCode = OpCode;
    pCommonPktHeader->ParamsLength = len;
    pCommonPktHeader->PktType = PKT_COMMAND;
    if (len)
    {
        memcpy(&pCommonPkt->PktPayload[0], pBuff, len);
    }
    *sendLen = sizeof(t_CommonPktHeader) + len;
    return 0;
}

/*
 * Command Process function: send to controller
 * opCode: command operation code
 * params: command params and some opcode return value
 * len:    length of command params
 * pReadBuff: return read data, such as USER,TID
 * pInventoryCallback: Inventory call back function pointer
 */
int CommandProcessFunc(uint16 opCode, uint8 *params, uint32 len, uint8 *pReadBuff)
{
    int32 ret = 0;
    uint32 sendLen = 0, recvLen = 0;
    uint32 TagNums = 0;
    int32 doInvFlag = 0;
    t_CommonPkt *pCommonPkt;
    t_CommonPktHeader *pCommonPktHeader;
    t_CommonPktHeader commonPktHeader;
    uint8 *pRecvBuff = (uint8 *)pReadBuff;
    RecvParams_t recvParams;

    InventoryInfo *pInvInfo;
    uint32 invPacketLen = 0;
    uint8 *epcRecv;
    int32 totalTimeout = 0;

    PackData(opCode, params, len, &sendLen);
    ret = (*pCommandSendFunc)((void *)&sendLen);
    if (ret && !testCMD)
    {
        return RFID_REMOTE_SEND_COMMAND_ERROR;
    }
    recvParams.timeout = RECEIVE_TIMEOUT_S;
    if (opCode == OP_INVENTORY_TAG ||
        opCode == OP_INVENTORY_6C ||
        opCode == OP_FDM_INVENTORY)
    {
        doInvFlag = 1;
        recvParams.timeout = INVENTORY_TIMEOUT;
    }
    do
    {
        recvParams.recvLen = sizeof(t_CommonPktHeader);
        ret = (*pCommandRecvFunc)(&recvParams);
        // check if receiving timeout or error occurs
        if (ret == -1 && testCMD == 0)
        {
            return RFID_REMOTE_INTERFACE_ERROR;
        }
        if (ret == 0)
        {
            return RFID_REMOTE_RECEIVE_DATA_ERROR;
        }

        pCommonPkt = (t_CommonPkt *)pRecvBuff;
        pCommonPktHeader = &pCommonPkt->PktHeader;
        if (pCommonPktHeader->PktType != PKT_EVENT && testCMD == 0)
        {
            return RFID_REMOTE_RECEIVE_DATA_ERROR;
        }
        commonPktHeader = *pCommonPktHeader;

        if (testCMD == enFDMInventory)
        {
            commonPktHeader.OpCode = OP_FDM_INVENTORY;
        }
        else if (testCMD == enFDMConfigF)
        {
            commonPktHeader.OpCode = OP_FDM_CHANNEL_CONFIG;
        }
        else if (testCMD == enFDMConfigS)
        {
            commonPktHeader.OpCode = OP_FDM_SLEEP_CONFIG;
        }

        if (testCMD > 0)
        {
            commonPktHeader.ErrorCode = 0;
        }

        if (commonPktHeader.OpCode > OP_CODE_MAX_NUM ||
            commonPktHeader.OpCode == OP_UNKNOW_CMD)
        {
            // printf("parser event opcode error : 0x%.2x\n", commonPktHeader.OpCode);
            return RFID_REMOTE_RECEIVE_DATA_ERROR;
        }

        // printf("opcode 0x%.2x   event receive successfully\n", commonPktHeader.OpCode);
        if (commonPktHeader.OpCode == OP_INVENTORY_TAG ||
            commonPktHeader.OpCode == OP_INVENTORY_6C ||
            commonPktHeader.OpCode == OP_FDM_INVENTORY)
        {
            doInvFlag = 0;
        }
        if (commonPktHeader.ParamsLength || testCMD > 0)
        {
            recvParams.recvLen = pCommonPktHeader->ParamsLength;
            ret = (*pCommandRecvFunc)(&recvParams);
            // check if receiving timeout or error occurs
            if (ret == -1 && testCMD == 0)
            {
                // printf("Transform interface error\n");
                return RFID_REMOTE_INTERFACE_ERROR;
            }
            if (ret == 0)
            {
                // printf("receive packet payload error\n");
                return RFID_REMOTE_RECEIVE_DATA_ERROR;
            }

            switch (commonPktHeader.OpCode)
            {
            case OP_INIT_READER:
                // 返回射频模块句柄，不需要
                // case OP_GET_ANT_CONFIG:
                // case OP_RESET_READER:
                // memcpy(params, pRecvBuff, commonPktHeader.ParamsLength);
                break;
            // Get version using read buffer
            case OP_READ:
            case OP_GETSEC:
            case OP_READ_TAG_6C:
            case OP_FDM_CHANNEL_CONFIG:
            case OP_FDM_BUILDGRP:
            {
                if (testCMD == enFDMInventory)
                {
                    INT8U buffer[7] = {0x30, 0xdf, 0xec, 0x05, 0x1d, 0x27, 0xe2};
                    memcpy(pReadBuff, buffer, 7);
                }
                else if (testCMD == en6CInventory)
                {
                    INT8U buffer[7] = {};
                    memcpy(pReadBuff, buffer, 7);
                }
                else
                {
                    memcpy(pReadBuff, pRecvBuff, commonPktHeader.ParamsLength);
                }

                break;
            }
            case OP_INVENTORY_TAG:
            {
                doInvFlag = 0;
                break;
            }
            case OP_FDM_INVENTORY:
            case OP_INVENTORY_6C:
            {
                if (testCMD == enFDMInventory)
                {
                    INT8U buffer[7] = {0x30, 0xdf, 0xec, 0x05, 0x1d, 0x27, 0xe2};
                    memcpy(pRecvBuff, buffer, 7);
                }
                else
                {
                    memcpy(pReadBuff, pRecvBuff, commonPktHeader.ParamsLength);
                }
                pInventoryCallback(pRecvBuff, NULL);
                doInvFlag = 0;
                break;
            }
            // 以下命令用于写或者设置，只需知道操作是否成功
            case OP_SET_ANT_CONFIG:
            case OP_CLOSE_READER:
            case OP_WRITE:
            case OP_ERASE:
            case OP_INITTAG:
            case OP_SP_TIME_CORRECT:
            case OP_SP_WRITE_TID:
            case OP_INIT_CONFIG_REG:
            case OP_LOCK_TAG_6C:
            case OP_KILL_TAG_6C:
            case OP_WRITE_TAG_6C:
            case OP_BLOCK_WRITE_TAG_6C:
            case OP_BLOCK_ERASE_TAG_6C:
            case OP_BLOCK_PERMALOCK_TAG_6C:
            case OP_FDM_SLEEP_CONFIG:
                break;
            default:
                break;
            }
            if (!doInvFlag)
            {
                // continuous process packet just in the inventory procedure
                break;
            }
        } // if (commonPktHeader.ParamsLength)
        pRecvBuff = recvBuff;
    } while (doInvFlag);
    // LogSystemFlush();
    return commonPktHeader.ErrorCode;
}

int CommandProcessCommonFunc(uint16 opCode, uint8 *params, uint32 len)
{
    return CommandProcessFunc(opCode, params, len, NULL);
}