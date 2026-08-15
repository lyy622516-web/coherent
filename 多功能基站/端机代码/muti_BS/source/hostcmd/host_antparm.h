/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_antparm.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-05-19
* Description:
*******************************************************************************/


#ifndef __HOST_ANTPARM_H_
#define __HOST_ANTPARM_H_


//#define OEMCFGSTART					ADDR_FLASH_SECTOR(270)	//0x87000
//#define OEMCFGEND					  ADDR_FLASH_SECTOR(288)	//0x90000
//#define OEMCFGLEN					  (OEMCFGEND-OEMCFGSTART)

#define OEMIMGSTART					ADDR_FLASH_SECTOR(250)	//0x7D000
#define OEMIMGEND					ADDR_FLASH_SECTOR(268)	//0x86000
#define OEMIMGLEN					(OEMIMGEND-OEMIMGSTART)

#define FLASH_ANT_PARM_ADDR			ADDR_FLASH_SECTOR(269)	//0x86800


#define CHECKCODE_TAG			0x00
#define SAVEMODE_TAG			0x01
#define HEARTBEAT_TAG			0x02

#define PROFILENUM_TAG			0x21
#define TARGET_TAG				0x22
#define SESSION_TAG				0x23
#define TAGFOCUS_TAG			0x24

#define ANT_CHAN_TAG			0x31
#define ANT_POWER_TAG			0x32
#define QUERY_TIME_TAG			0x33
#define QUERY_CNT_TAG			0x34
#define QUERY_CIR_TAG			0x35
#define ANT_INT_TAG				0x36
#define ANT_CIR_INT_TAG			0x37
#define ANT_CIR_CNT_TAG			0x38

typedef struct
{
    uint32_t CheckCode;

    uint8_t SaveMode;
    uint8_t Heartbeat;

    uint8_t ProfileNum;
    uint8_t TARGET;
    uint8_t SESSION;

    uint32_t TagFocus;

    uint16_t AntChannel;
    uint32_t AntPower[16];
    uint32_t QueryTime[16];
    uint32_t QueryCount[16];
    uint32_t QueryCircle[16];
    uint32_t AntInterval;
    uint32_t AntCirInterval;
    uint32_t AntCirCount;
} HostCmd_AntParm_Def;

extern HostCmd_AntParm_Def	*hostcmd_antparm_flash;
extern HostCmd_AntParm_Def	hostcmd_antparm_ram;

void antparm_config(uint8_t profile_modify);
void antparm_init(void);

void antparm_set_default(void);
void antparm_load(HostCmd_AntParm_Def *antparm);
void antparm_save(HostCmd_AntParm_Def antparm);


#endif




