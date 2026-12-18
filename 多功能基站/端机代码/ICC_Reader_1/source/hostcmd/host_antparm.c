/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_antparm.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-05-19
* Description:
*******************************************************************************/

#include <mac.h>
#include "flash.h"


#define CHECK_CODE	0x20230628

extern struct macops* hostcmd_macops;


const HostCmd_AntParm_Def AntParm_Default =
{
    CHECK_CODE,		//    uint32_t CheckCode;

//  uint8_t SaveMode;
    0x01,

//	uint8_t Heartbeat;
    0x00,

//    uint8_t ProfileNum;
    23,		//e-2;g-13;J-23

//    uint8_t TARGET;
    0x00,
//    uint8_t SESSION;
    0x02,
//    uint32_t TagFocus;
    0x00000000,

//    uint16_t AntChannel;
    0x0001,

//    uint32_t AntPower[16];
    300,300,300,300,
    300,300,300,300,
    300,300,300,300,
    300,300,300,300,

//    uint32_t QueryTime[16];
    2000,2000,2000,2000,
    2000,2000,2000,2000,
    2000,2000,2000,2000,
    2000,2000,2000,2000,

//    uint32_t QueryCount[16];
    0,0,0,0,
    0,0,0,0,
    0,0,0,0,
    0,0,0,0,

//    uint32_t QueryCircle[16];
    0,0,0,0,
    0,0,0,0,
    0,0,0,0,
    0,0,0,0,

//    uint32_t AntInterval;
    0,

//    uint32_t AntCirInterval;
    0,

//    uint32_t AntCirCount;
    1,
};

HostCmd_AntParm_Def	*hostcmd_antparm_flash = (HostCmd_AntParm_Def*)FLASH_ANT_PARM_ADDR;
HostCmd_AntParm_Def	hostcmd_antparm_ram;


/*********************************************************************************************************
** 函数名称: antparm_config
** 函数功能: 天线参数配置host寄存�
** 输入参数: �
** 输出参数: �
** 返回�:   �
*********************************************************************************************************/
void antparm_config(uint8_t profile_modify)
{
    uint32_t profile_link_num;	//记录原�

    hostcmd_macops->hostif.loc_wr_reg(HST_ANT_CYCLES, hostcmd_antparm_ram.AntCirCount);
    hostcmd_macops->hostif.loc_wr_reg(HST_FMSH_EXTENSIONS,	hostcmd_antparm_ram.TagFocus);

    for(uint8_t i = 0; i < 16; i++)		//配置16通道天线的独立参�
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_SEL,i);	//天线参数端口选择
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_CFG,		(hostcmd_antparm_ram.AntChannel>>i)&01);		// 通道是否使能
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_PORTDEF,i);		//通道编号
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_DWELL,  	hostcmd_antparm_ram.QueryTime[i]);			//单天线盘点时�
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_RFPOWER,	hostcmd_antparm_ram.AntPower[i]);
        hostcmd_macops->hostif.loc_wr_reg(HST_ANT_DESC_INV_CNT,	hostcmd_antparm_ram.QueryCount[i]);

        //QueryCircle[16];暂时不支持配置天线内循环周期�
    }

    hostcmd_macops->hostif.loc_rd_reg(HST_RFTC_CURRENT_PROFILE, &profile_link_num);

    if((hostcmd_antparm_ram.ProfileNum != profile_link_num)||profile_modify)	//若不同则更新
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_RFTC_CURRENT_PROFILE,  hostcmd_antparm_ram.ProfileNum);
        hostcmd_macops->rftc.api.UpdateLinkProfile(hostcmd_macops);	//直接调用函数
    }

    hostcmd_macops->hostif.rem_wr_reg(HST_CMNDIAGS, 0x212);
}


/*********************************************************************************************************
** 函数名称: antparm_init
** 函数功能: 天线参数初始�
** 输入参数: None
** 输出参数: �
** 返回�:   �
*********************************************************************************************************/
void antparm_init(void)
{
    antparm_load(&hostcmd_antparm_ram);

    if(hostcmd_antparm_ram.CheckCode != CHECK_CODE)
    {
        antparm_set_default();
    }

    antparm_config(0);
}


/*********************************************************************************************************
** 函数名称: antparm_set_default
** 函数功能: 天线参数恢复初始�
** 输入参数: None
** 输出参数: �
** 返回�:   �
*********************************************************************************************************/
void antparm_set_default(void)
{
    antparm_save(AntParm_Default);
    antparm_load(&hostcmd_antparm_ram);	//重新载入到ram�
}

/*********************************************************************************************************
** 函数名称: antparm_load
** 函数功能: 导出天线参数
** 输入参数: antparm: [输入/出]
** 输出参数: �
** 返回�:   �
*********************************************************************************************************/
void antparm_load(HostCmd_AntParm_Def *antparm)
{
    memcpy((uint8_t*)antparm, (uint8_t*)hostcmd_antparm_flash, sizeof(HostCmd_AntParm_Def));
}


/*********************************************************************************************************
** 函数名称: antparm_save
** 函数功能: 写入天线参数
** 输入参数: antparm: [输入/出]
** 输出参数: �
** 返回�:   �
*********************************************************************************************************/
void antparm_save(HostCmd_AntParm_Def antparm)
{
    uint32_t oemval;

    hostcmd_macops->cpu.wr_nv(FLASH_ANT_PARM_ADDR, (uint8_t*)&antparm, sizeof(HostCmd_AntParm_Def));

    oemval = (antparm.ProfileNum<<8)| 0x00000001;
    hostcmd_macops->oemcfg.local_write(OEMCFGADDR_DEFAULT_LINK_PROFILE, oemval);
    hostcmd_macops->oemcfg.flush();
}


