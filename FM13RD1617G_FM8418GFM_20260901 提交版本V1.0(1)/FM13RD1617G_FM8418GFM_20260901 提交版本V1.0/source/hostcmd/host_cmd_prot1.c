/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_cmd_prot1.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-09-12
* Description:
*******************************************************************************/


/****************fmsh 协议 start****************************************/

#include <mac.h>
#include "uart.h"
#include "flash.h"
#include "seccom29k.h"


const uint8_t DeviceRunMode	= 0x00;					//0-APP;1-Boot
const uint8_t DeviceType[2] = {0x84,0x18};			//设备类型
const uint8_t DeviceVersion[3] = {1,0,0};			//设备版本

char DeviceInfo[]="FM8418EXYN-001-V1.00"; 			//设备描述
const char DeviceManuInfo[] = "Shanghai Fudan Microelectronics Co.,Ltd";	//厂商信息
const char ChipInfo[] = "RD1617";  //芯片信息
unsigned char smode;

//指令类型
#define	CLA_DEV					0x00		//读卡器操作指令
#define	CLA_IAP					0x00		//读卡器IAP操作指令
#define	INS_GET_CRC				0xAA		//获取应用程序CRC
#define	INS_GET_INFO			0x4F		//获取应用程序版本信息
#define	INS_GET_UID				0x4A		//获取唯一序列号
#define INS_GET_MANUF			0x4B		//读取厂商信息
#define	INS_BEEP_CTRL			0x91		//蜂鸣器操作	
#define	INS_GPIO_CTRL			0x92		//GPIO操作	
#define	INS_SET_BPS				0x93		//波特率设置

#define INS_JUMP				0x0B		//跳转到IAP/APP
#define	INS_RESET				0x0C		//复位，可选择配置参数复位

#define	CLA_SE					0x02		//SE操作指令指令
#define	INS_SE_RESET			0xA6		//SE复位指令
#define	INS_SE_DISACTIVE		0xB4		//SE模块断电
#define	INS_SE_APDU				0xB6		//SE模块APDU命令，处理交互数据，该指令需要处理协议
#define	INS_SE_TPDU				0xBE		//SE模块TPDU命令，处理交互数据，该指令不处理协议，只做数据透传

#define CLA_ENCDEC              0x03        //GJB加密操作指令
#define	INS_GET_RAND			0x01		//获取随机数
#define	INS_GET_DATAENCMAC		0x02		//获取数据加密和计算MAC指令
#define	INS_GET_DATADECMAC		0x03		//获取数据解密和计算MAC指令
#define	INS_MGMT_ACCESS		    0x04		//修改管理口令
#define	INS_ACCESS_INIT		    0x05		//配置口令和启动分量
#define	INS_GET_BASICINFO		0x06		//获取安全模组基本信息
#define	INS_EM_RESET		    0x07		//安全模组冷复位
#define	INS_EM_INIT		        0x08		//安全模组自检初始化

#define	CLA_RF900M				0x05		//900M模块指令
#define	INS_REG_READ			0x51		//读寄存器
#define	INS_REG_WRITE			0x52		//写寄存器
#define	INS_OEMIMG_OPE			0x53		//OEM镜像操作

#define	INS_SET_MATCHRULE		0x56		//设置匹配规则
#define	INS_SET_ANTPARAM		0x57		//设置天线参数
#define	INS_GET_ANTPARAM		0x58		//获取天线参数
#define	INS_GET_PROFDESC		0x59		//获取天线描述内容
#define	INS_SET_HOPFREQ			0x5A		//设置跳频频率
#define	INS_SET_FIXFREQ			0x5B		//设置固定频率
#define	INS_GET_HOPFREQ			0x5C		//获取跳频频率
//通用标签
#define	INS_TAG_QUERY			0x12		//盘点标签
#define	INS_TAG_READ			0x13		//读标签
#define	INS_TAG_WRITE			0x14		//写标签
#define	INS_TAG_ERASE			0x15		//擦除标签
#define	INS_TAG_LOCK			0x16		//锁定标签
#define	INS_TAG_KILL			0x17		//灭活标签
#define	INS_TAG_QUERYLOCK		0x18		//获取锁定状态
#define	INS_TAG_TRANS			0x1C		//数据透传

//测温标签
#define	INS_TEMPTAG_TLOGGER		0x21		//测温标签定时测温
#define	INS_TEMPTAG_READVAL		0x22		//读测温标签传感器数据
#define	INS_TEMPTAG_READMEM		0x23		//读测温标签存储数据
#define	INS_TEMPTAG_WRITEMEM	0x24		//写测温标签存储数据
#define	INS_TEMPTAG_MODECHK	    0x25		//测温标签模式检测
#define	INS_TEMPTAG_WAKEUP	    0x26		//测温标签唤醒
#define	INS_TEMPTAG_DEEPSLEEP	0x27		//测温标签睡眠
#define	INS_TEMPTAG_INITREGFILE	0x28		//标签EPC初始化
//私有
#define	INS_FMTAG_READFIFO			0x31		//私有标签读FIFO
#define	INS_FMTAG_WRITEFIFO			0x32		//私有标签写FIFO
#define	INS_FMTAG_LEDCTRL			0x33		//私有标签LED控制
#define	INS_FMTAG_FASTACCREAD		0x34		//私有标签快速读
#define	INS_FMTAG_FASTACCWRITE		0x35		//私有标签快速写

const uint32_t FreqCfg_List[6][50] =
{
    {   //FCC
        0x00300E1B,0x00300E1D,0x00300E1F,0x00300E21,0x00300E23,		//(1-5)902.75,903.25,903.75,904.25,904.75,
        0x00300E25,0x00300E27,0x00300E29,0x00300E2B,0x00300E2D,		//(6-10)905.25,905.75,906.25,906.75,907.25,
        0x00300E2F,0x00300E31,0x00300E33,0x00300E35,0x00300E37,		//(11-15)907.75,908.25,908.75,909.25,909.75,
        0x00300E39,0x00300E3B,0x00300E3D,0x00300E3F,0x00300E41,		//(16-20)910.25,910.75,911.25,911.75,912.25,
        0x00300E43,0x00300E45,0x00300E47,0x00300E49,0x00300E4B,		//(21-25)912.75,913.25,913.75,914.25,914.75,
        0x00300E4D,0x00300E4F,0x00300E51,0x00300E53,0x00300E55,		//(26-30)915.25,915.75,916.25,916.75,917.25,
        0x00300E57,0x00300E59,0x00300E5B,0x00300E5D,0x00300E5F,		//(31-35)917.75,918.25,918.75,919.25,919.75,
        0x00300E61,0x00300E63,0x00300E65,0x00300E67,0x00300E69,		//(36-40)920.25,920.75,921.25,921.75,922.25,
        0x00300E6B,0x00300E6D,0x00300E6F,0x00300E71,0x00300E73,		//(41-45)922.75,923.25,923.75,924.25,924.75,
        0x00300E75,0x00300E77,0x00300E79,0x00300E7B,0x00300E7D,		//(46-50)925.25,925.75,926.25,926.75,927.25,
    },
    {   //ETSI
        0x007821D1,0x007821D7,0x007821DD,0x007821E3, 				//865.7,866.3,866.9,867.5
    },
    {   //China840
        0x00601A41,0x00601A43,0x00601A45,0x00601A47,0x00601A49, 	//(1-5)  840.125,840.375,840.625,840.875,841.125,
        0x00601A4B,0x00601A4D,0x00601A4F,0x00601A51,0x00601A53, 	//(6-10) 841.375,841.625,841.875,842.125,842.375,
        0x00601A55,0x00601A57,0x00601A59,0x00601A5B,0x00601A5D, 	//(11-15)842.625,842.875,843.125,843.375,843.625,
        0x00601A5F,0x00601A61,0x00601A63,0x00601A65,0x00601A67,     //(16-20)843.875,844.125,844.375,844.625,844.875
    },
    {   //China920
        0x00601CC1,0x00601CC3,0x00601CC5,0x00601CC7,0x00601CC9,     //(1-5)  920.125,920.375,920.625,920.875,921.125,
        0x00601CCB,0x00601CCD,0x00601CCF,0x00601CD1,0x00601CD3,     //(6-10) 921.375,921.625,921.875,922.125,922.375,
        0x00601CD5,0x00601CD7,0x00601CD9,0x00601CDB,0x00601CDD,     //(11-15)922.625,922.875,923.125,923.375,923.625,
        0x00601CDF,0x00601CE1,0x00601CE3,0x00601CE5,0x00601CE7,     //(16-20)923.875,924.125,924.375,924.625,924.875
    },
    {   //JANPAN
        0x00782532,0x00782534,0x00782536,0x00782538,0x0078253A,		//(1-5)952.2,952.4,952.6,952.8,953.0,
        0x0078253C,0x0078253E,0x00782540,0x00782542,                //(6-9)953.2,953.4,953.6,953.8
    },
    {   //FCC-Expand0 800.75~996.75
        0x00300C83,0x00300C93,0x00300CA3,0x00300CB3,0x00300CC3,		//(1-5)
        0x00300CD3,0x00300CE3,0x00300CF3,0x00300D03,0x00300D13,		//(6-10)
        0x00300D23,0x00300D33,0x00300D43,0x00300D53,0x00300D63,		//(11-15)
        0x00300D73,0x00300D83,0x00300D93,0x00300DA3,0x00300DB3,		//(16-20)
        0x00300DC3,0x00300DD3,0x00300DE3,0x00300DF3,0x00300E03,		//(21-25)
        0x00300E13,0x00300E23,0x00300E33,0x00300E43,0x00300E53,		//(26-30)
        0x00300E63,0x00300E73,0x00300E83,0x00300E93,0x00300EA3,		//(31-35)
        0x00300EB3,0x00300EC3,0x00300ED3,0x00300EE3,0x00300EF3,		//(36-40)
        0x00300F03,0x00300F13,0x00300F23,0x00300F33,0x00300F43,		//(41-45)
        0x00300F53,0x00300F63,0x00300F73,0x00300F83,0x00300F93,		//(46-50)
    },
};



typedef struct
{
    uint8_t seq;
    uint8_t ver;
    uint16_t clen;
    uint16_t dlen;
    uint8_t cla;
    uint8_t ins;
    uint8_t pid;
    uint8_t p;
    uint8_t bcc;
    uint8_t *data;
} CmdPacket_Def;	//命令帧结构

static CmdPacket_Def AppCmd_Packet;

extern uint8_t tagPacket[256];		//标签包数据
extern uint16_t tagLen;			//标签包长度
extern uint16_t tagSeqNo;			//标签包序号
extern uint8_t tagType;			//标签类型

uint8_t cmd_query_sn;		//盘点帧序号

uint8_t hostcmd_match_rule_bitmap;	//盘点规则bitmap


extern struct macops* hostcmd_macops;

extern int hostif_region_frqch_init(unsigned int region_sel);


static uint8_t handle_setconfig_default(uint8_t p);
static uint8_t handle_write_jumpflag(uint8_t jump_mode);
static uint8_t handle_calculate_appcrc(uint8_t *crc, uint16_t *crc_len);
static uint8_t handle_get_deviceinfo(uint8_t info_tag, uint8_t *info_data, uint16_t *info_len);

uint8_t handle_get_uid(uint8_t *uid, uint16_t *uid_len);

static uint8_t handle_get_manuinfo(uint8_t *manu_info, uint16_t *manu_len);

uint8_t handle_beep_ctrl(uint8_t mode, uint16_t delay_time);
uint8_t handle_gpio_ctrl(uint8_t *io_cfg_data,  uint8_t io_cfg_datalen, uint8_t *io_rd_level);

static uint8_t handle_uart_setbps(uint8_t *uart_cfg, uint8_t uart_cfg_len);

uint8_t handle_reg_read(uint8_t p, uint32_t addr, uint32_t *data);
uint8_t handle_reg_write(uint8_t p, uint32_t addr, uint32_t data);
static uint8_t handle_oemimg_operate( uint8_t mode);

uint8_t handle_set_matchrule(uint8_t p, uint8_t *match_data, uint16_t data_len, uint8_t *rule_bitmap);

static uint8_t handle_set_antparam(uint8_t *wr_param, uint16_t param_len);
static uint8_t handle_get_antparam(uint8_t *tagdata, uint16_t tagdata_len, uint8_t *rd_param, uint16_t *param_len);
static uint8_t handle_get_profiledesc(uint8_t profilenum, uint8_t *descrpt_data, uint16_t *descrpt_len);

static uint8_t handle_set_hopfreq(uint8_t *freq_param, uint16_t param_len);
static uint8_t handle_set_fixfreq(uint8_t *freq_param, uint16_t param_len);
static uint8_t handle_get_hopfreq(uint8_t *freq_param, uint16_t *param_len);

uint8_t handle_tag_end(uint8_t mode);
uint8_t handle_tag_query(uint8_t inv_tid);
uint8_t handle_tag_expand_query(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_read_inv(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_read(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_testread(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_write(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_testwrite(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_testwrite_inv(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_write_inv(uint8_t *acc_data, uint16_t data_len);

uint8_t handle_tag_erase(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_lock(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_tag_kill(uint8_t *acc_data, uint16_t data_len);

#ifdef SUPPORT_6B
uint8_t handle_tag_querylock(uint8_t *acc_data, uint16_t data_len);
#endif

uint8_t handle_tag_transmission(uint8_t mode, uint8_t *trans_data, uint16_t trans_len);
uint8_t handle_temptag_readvalue(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_fmtag_rtctemp(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_fmtag_readmem(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_fmtag_writemem(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_temptag_wakeup(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_temptag_deepsleep(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_temptag_initregfile(uint8_t *acc_data, uint16_t data_len);
uint8_t handle_temptag_statecheck(uint8_t *acc_data, uint16_t data_len);


static uint8_t handle_fmtag_ledcrl(uint8_t *acc_data, uint16_t data_len);

#if defined SUPPORT_29K && GB_SECCOMM
static uint8_t handle_se_reset(uint8_t mode, uint8_t* resp_data, uint16_t* resp_len);
static uint8_t handle_se_disactive(void);
static uint8_t handle_se_apdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len);
static uint8_t handle_se_tpdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len);
#endif



/*********************************************************************************************************
** 函数名称: AppCmd1_Data_Init
** 函数功能: 协议参数初始化
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_Data_Init(void)
{
    ClrLongBuf((uint8_t*)&AppCmd_Packet,sizeof(CmdPacket_Def));

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    hostcmd_tagflag_query = 0;
    hostcmd_hstcmd_exec = 0;
    hostcmd_hstcmd_write = 0;
    hostcmd_match_rule_bitmap = 0;

    antparm_init();
    handle_set_matchrule(1,NULL,0,NULL);
}

/*********************************************************************************************************
** 函数名称: AppCmd1_DataCheck
** 函数功能: 帧解析
** 输入参数: idata: [输入]
**			 datalen: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int16_t AppCmd1_DataCheck(uint8_t *idata, uint16_t datalen)
{
    uint16_t explen;

    uint8_t etx;

    if(idata[0]!=FM_STX)
        return RX_DATA_ERROR;

    if(datalen<5)
        return RX_DATA_INCOMPLETE;

    explen = idata[3] + ((uint16_t)idata[4]<<8) + 7;		//期望的数据长度

    if(datalen >= explen)
    {
        etx = idata[explen-1];
        if(etx == FM_ETX)		//收到完整数据
        {
            HostCmdData.recv_length = explen;
            memcpy(HostCmdData.recv_buf,idata,HostCmdData.recv_length);

            HostCmdData.prot_num = CMD_PROT_1;
            HostCmdData.recv_flag = 1;

            return HostCmdData.recv_length;
        }

        return RX_DATA_ERROR;
    }
    else if(explen > BUF_LENTH)
    {
        return RX_DATA_ERROR;
    }

    return RX_DATA_INCOMPLETE;
}


/*********************************************************************************************************
** 函数名称: AppCmd1_Recv_DePacket
** 函数功能: 命令数据解包
** 输入参数: data: [输入]
**			 len: [输入]
** 输出参数: 无
** 返回值:   结果
*********************************************************************************************************/
uint8_t AppCmd1_Recv_DePacket(uint8_t *data, uint16_t len)
{
//STX	SEQn VER LEN(2)	CLA	INS	PID	P0	DATA	BCC	ETX
//LEN = CLA~DATA
    AppCmd_Packet.seq = data[1];
    AppCmd_Packet.ver = data[2];
    AppCmd_Packet.clen = (data[4]<<8)|data[3];
    AppCmd_Packet.dlen = AppCmd_Packet.clen -4;
    AppCmd_Packet.cla = data[5];
    AppCmd_Packet.ins = data[6];
    AppCmd_Packet.pid = data[7];
    AppCmd_Packet.p = data[8];
    AppCmd_Packet.bcc = data[9+AppCmd_Packet.dlen];
    AppCmd_Packet.data = &data[9];

//    if(AppCmd_Packet.ver != FM_CMD_VER)
//        return FM_CMD_ERR;

    if(AppCmd_Packet.clen < 4)
        return FM_LEN_ERR;

    if(AppCmd_Packet.bcc != CalcBCC(&data[1],(len-3)))
        return FM_BCC_ERR;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: AppCmd1_Resp_InPacket
** 函数功能: 应答帧组帧
** 输入参数: status: [输入]
**			 data: [输入]
**			 datalen: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_Resp_InPacket(uint8_t status, uint8_t *data, uint16_t datalen)
{
//STX	SEQn VER LEN(2)	CLA	INS	PID	STA	DATA	BCC	ETX
//LEN = CLA~DATA
    uint16_t len = 4 + datalen;

    HostCmdData.resp_buf[0] = FM_STX;
    HostCmdData.resp_buf[1] = AppCmd_Packet.seq;
    HostCmdData.resp_buf[2] = AppCmd_Packet.ver;
    HostCmdData.resp_buf[3] = (u8)len;
    HostCmdData.resp_buf[4] = (u8)(len>>8);
    HostCmdData.resp_buf[5] = 0x80|AppCmd_Packet.cla;
    HostCmdData.resp_buf[6] = AppCmd_Packet.ins;
    HostCmdData.resp_buf[7] = AppCmd_Packet.pid;

    HostCmdData.resp_buf[8] = status;

    memcpy(&HostCmdData.resp_buf[9],data,datalen);

    HostCmdData.resp_buf[9+datalen] = CalcBCC(&HostCmdData.resp_buf[1],(datalen+8));
    HostCmdData.resp_buf[10+datalen] = FM_ETX;

    HostCmdData.resp_length = 11+datalen;
    HostCmdData.resp_flag = 1;
}

/*********************************************************************************************************
** 函数名称: AppCmd1_Ctrl_InPacket
** 函数功能: 功能帧组帧
** 输入参数: packet_type: [输入]
**			 status: [输入]
**			 data: [输入]
**			 datalen: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_Ctrl_InPacket(uint8_t packet_type, uint8_t status, uint8_t *data, uint16_t datalen)
{
    u8 tdata[10]= {0};
    u16 tlen=0;

    if(packet_type == PACKET_TYPE_BEGIN)
    {
        RFID_PACKET_COMMAND_BEGIN *cmdbegin = (RFID_PACKET_COMMAND_BEGIN*)data;

        tdata[0] = packet_type;
        cpu_to_le32p(&tdata[1],cmdbegin->ms_ctr);
        tlen = 5;
    }
    else if( (packet_type == PACKET_TYPE_END) || (packet_type == PACKET_TYPE_HEART) )
    {
        tdata[0] = packet_type;
        tlen = 1;
    }

    AppCmd1_Resp_InPacket(status,tdata,tlen);
}

/*********************************************************************************************************
** 函数名称: AppCmd1_Tag_InPacket
** 函数功能: 标签数据组帧
** 输入参数: RFID_PACKET_18K6C_INVENTORY *tagInvPacket,
**			 uint16_t PacketLength,
**			 uint16_t PayloadLength
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_Tag_InPacket(RFID_PACKET_18K6C_INVENTORY *tagInvPacket, uint16_t PacketLength, uint16_t PayloadLength)
{
    uint16_t i=0;
    uint32_t profile_protocol;
    uint8_t tag_profile = 0;

    uint8_t tagPacket_invdata[256];
    uint16_t invdataLen = PayloadLength;
    int16_t nb_rssi = tagInvPacket->nb_rssi;
    int16_t rssi = tagInvPacket->rssi;
    int16_t phase = tagInvPacket->phase;
    int16_t phase_c = 0;
    uint8_t chan_index = (uint8_t)(tagInvPacket->chidx_phyant&0x3F);
    uint8_t ant_num = (uint8_t)((tagInvPacket->chidx_phyant)>>6);
    uint32_t ms_ctr = tagInvPacket->ms_ctr;

    memcpy(tagPacket_invdata, tagInvPacket->inv_data, invdataLen);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;

    if(profile_protocol==PROFILE_PROT_6C) 		tag_profile=1;
    else if(profile_protocol==PROFILE_PROT_GB) 	tag_profile=2;
    else if(profile_protocol==PROFILE_PROT_6B) 	tag_profile=3;
    else if(profile_protocol==PROFILE_PROT_GJB) tag_profile=4;

    tagType = PACKET_TYPE_TAG | tag_profile;

    tagPacket[i++] = tagType;	//标签类型
    tagPacket[i++] = (uint8_t)tagSeqNo;
    tagPacket[i++] = (uint8_t)(tagSeqNo>>8);
    tagSeqNo++;
    if(invdataLen < 4)
    {
        return;
    }
    memcpy(&tagPacket[i],tagPacket_invdata,invdataLen);	//盘存数据
    i+=invdataLen;

    tagPacket[i++] = (uint8_t)nb_rssi;
    tagPacket[i++] = (uint8_t)(nb_rssi>>8);
    tagPacket[i++] = (uint8_t)rssi;
    tagPacket[i++] = (uint8_t)(rssi>>8);
    tagPacket[i++] = (uint8_t)phase;
    tagPacket[i++] = (uint8_t)(phase>>8);
    tagPacket[i++] = (uint8_t)phase_c;
    tagPacket[i++] = (uint8_t)(phase_c>>8)|(smode<<6);

    tagPacket[i++] = chan_index;
    tagPacket[i++] = ant_num;

    tagPacket[i++] = (uint8_t)ms_ctr;
    tagPacket[i++] = (uint8_t)(ms_ctr>>8);
    tagPacket[i++] = (uint8_t)(ms_ctr>>16);
    tagPacket[i++] = (uint8_t)(ms_ctr>>24);

    tagLen = i;

    if(hostcmd_tagflag_query)	//盘点帧，直接发送
    {
        AppCmd1_Resp_InPacket(FM_OK,tagPacket,tagLen);
    }
}

/*********************************************************************************************************
** 函数名称: AppCmd1_TagAcc_InPacket
** 函数功能: 读写访问操作应答包组帧
** 输入参数: RFID_PACKET_18K6C_TAG_ACCESS tagAccPacket
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_TagAcc_InPacket(RFID_PACKET_18K6C_TAG_ACCESS *tagAccPacket, uint16_t PacketLength, uint8_t *tagRdData, uint16_t tagRdLength)
{
    uint8_t tagAccData[600] = {0};
    uint16_t tagAccLen = 0;

    uint8_t tag_err = tagAccPacket->tag_error_code;
    uint8_t acc_err = (uint8_t)tagAccPacket->prot_error_code;

    if(tagLen>4)
    {
        memcpy(tagAccData,tagPacket,(tagLen-4));	//前半段为标签数据,4字节时间戳不要
        tagAccLen = tagLen-4;
    }
    else
    {
        uint32_t profile_protocol;
        uint8_t tag_profile = 0;

        hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
        if(profile_protocol==PROFILE_PROT_6B)
            tag_profile=3;
        else
            return;

        tagType = PACKET_TYPE_TAG | tag_profile;

        tagAccData[tagAccLen++] = tagType;
        tagAccData[tagAccLen++] = (uint8_t)tagSeqNo;
        tagAccData[tagAccLen++] = (uint8_t)(tagSeqNo>>8);
    }

    tagAccData[tagAccLen++] = tag_err;
    tagAccData[tagAccLen++] = acc_err;

    if(tagRdLength)
    {
        memcpy(&tagAccData[tagAccLen],tagRdData,tagRdLength);
        tagAccLen += tagRdLength;
    }

    AppCmd1_Resp_InPacket(FM_OK,tagAccData,tagAccLen);

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
}


/*********************************************************************************************************
** 函数名称: AppCmd1_Proc
** 函数功能: 命令处理
** 输入参数: uint8_t *data, uint16_t len
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void AppCmd1_Proc(uint8_t *data, uint16_t len)
{
    uint8_t status_h = 0;		//状态字节
    uint8_t status_l = 0;		//错误码字节，当status_h=0x40时有效
    uint8_t resp_d[500]= {0};
    uint16_t resp_l = 0;

    uint32_t taddr = 0;
    uint32_t tdata = 0;

    status_h = AppCmd1_Recv_DePacket(data,len);

    if(status_h)
        goto CMD_END;

    switch(AppCmd_Packet.cla)
    {
    case CLA_DEV:		//读卡器操作指令
        switch(AppCmd_Packet.ins)
        {
        case INS_JUMP:	//跳转到APP
            status_l = handle_write_jumpflag(1);
            HostCmdData.reset_flag = 1;
            break;

        case INS_RESET:		//复位
            status_l = handle_setconfig_default(AppCmd_Packet.p);
            HostCmdData.reset_flag = 1;
            break;

        case INS_GET_CRC:	//获取应用程序CRC
            status_l = handle_calculate_appcrc(&resp_d[2],&resp_l);

            resp_d[0] = 0x00;
            resp_d[1] = resp_l;

            resp_l += 2;
            break;

        case INS_GET_INFO:	//获取应用程序版本信息
            status_l =  handle_get_deviceinfo(AppCmd_Packet.data[0], resp_d, &resp_l);
            break;

        case INS_GET_UID:	//获取唯一序列号
            status_l = handle_get_uid(resp_d,&resp_l);
            break;

        case INS_GET_MANUF:	//读取厂商信息
            status_l = handle_get_manuinfo(resp_d,&resp_l);
            break;

        case INS_BEEP_CTRL:	//蜂鸣器操作
            status_l = handle_beep_ctrl(AppCmd_Packet.data[0], (uint16_t)((AppCmd_Packet.data[1]<<8)|AppCmd_Packet.data[2]));
            break;

        case INS_GPIO_CTRL:	//GPIO操作
            status_l = handle_gpio_ctrl(AppCmd_Packet.data,AppCmd_Packet.dlen, resp_d);
            if((!status_l)&&(AppCmd_Packet.data[1]==0x02))
            {
                resp_l = 1;
            }
            break;

        case INS_SET_BPS:	//波特率设置
            status_l = handle_uart_setbps(AppCmd_Packet.data,AppCmd_Packet.dlen);
            break;

        default:
            status_h = FM_INS_ERR;
            break;
        }
        break;

#if defined SUPPORT_29K && GB_SECCOMM
    case CLA_SE:	//SE操作指令指令
        switch(AppCmd_Packet.ins)
        {
        case INS_SE_RESET:		//SE复位指令
            status_l = handle_se_reset(AppCmd_Packet.data[0], resp_d, &resp_l);
            break;

        case INS_SE_DISACTIVE:	//SE模块断电
            status_l = handle_se_disactive();
            break;

        case INS_SE_APDU:		//SE模块APDU命令，处理交互数据，该指令需要处理协议
            status_l = handle_se_apdu(AppCmd_Packet.data, AppCmd_Packet.dlen, resp_d, &resp_l);
            break;

        case INS_SE_TPDU:		//SE模块TPDU命令，处理交互数据，该指令不处理协议，只做数据透传
            status_l = handle_se_tpdu(AppCmd_Packet.data, AppCmd_Packet.dlen, resp_d, &resp_l);
            break;

        default:
            status_h = FM_INS_ERR;
            break;
        }
        break;
#endif


    case CLA_RF900M:	//900M模块指令
        switch(AppCmd_Packet.ins)
        {
        case INS_REG_READ:	//读寄存器
            taddr = le32p_to_cpu(&AppCmd_Packet.data[0]);
            status_l = handle_reg_read(AppCmd_Packet.p, taddr, (uint32_t*)&tdata);
            if(!status_l)
            {
                resp_l = 4;
                memcpy(resp_d,(uint8_t*)&tdata,resp_l);
            }
            break;

        case INS_REG_WRITE:	//写寄存器
            taddr = le32p_to_cpu(&AppCmd_Packet.data[0]);
            tdata = le32p_to_cpu(&AppCmd_Packet.data[4]);
            status_l = handle_reg_write(AppCmd_Packet.p, taddr, tdata);

            if((hostcmd_hstcmd_write==1)&&(!status_l))
            {
                return;
            }
            break;

        case INS_OEMIMG_OPE:	//OEM镜像操作
            status_l = handle_oemimg_operate(AppCmd_Packet.data[0]);
            break;

        case INS_SET_MATCHRULE:		//设置匹配规则
            status_l = handle_set_matchrule(AppCmd_Packet.p, AppCmd_Packet.data, AppCmd_Packet.dlen, resp_d);
            if(!status_l)
            {
                resp_l = 1;
            }
            break;

        case INS_SET_ANTPARAM:		//设置天线参数
            status_l = handle_set_antparam(AppCmd_Packet.data, AppCmd_Packet.dlen);
            break;

        case INS_GET_ANTPARAM:		//获取天线参数
            status_l = handle_get_antparam(AppCmd_Packet.data, AppCmd_Packet.dlen, resp_d, &resp_l);
            break;

        case INS_GET_PROFDESC:		//获取天线描述内容
            status_l = handle_get_profiledesc(AppCmd_Packet.data[0], resp_d, &resp_l);
            break;

        case INS_SET_HOPFREQ:		//设置跳频频率
            status_l = handle_set_hopfreq(AppCmd_Packet.data, AppCmd_Packet.dlen);
            break;

        case INS_SET_FIXFREQ:		//设置固定频率
            status_l = handle_set_fixfreq(AppCmd_Packet.data, AppCmd_Packet.dlen);
            break;

        case INS_GET_HOPFREQ:		//获取跳频频率
            status_l = handle_get_hopfreq(resp_d, &resp_l);
            break;

        case INS_TAG_QUERY:			//盘点标签
            if(AppCmd_Packet.p)
            {
                status_l = handle_tag_end(AppCmd_Packet.p);
                if(!status_l)	//不在盘点中，直接应答结束帧
                {
                    resp_l = 1;
                    resp_d[0] = PACKET_TYPE_END;
                    status_l = FM_OK;
                }
                else
                    return;
            }
            else
            {
                status_l = handle_tag_expand_query(AppCmd_Packet.data,AppCmd_Packet.dlen);
                if(!status_l)
                {
                    return;
                }
            }
            break;

        case INS_TAG_READ:	//读标签
            if(AppCmd_Packet.p == 1)	//群读
            {
                status_l = handle_tag_read_inv(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }

            else if(AppCmd_Packet.p == 3)//test read
            {
                status_l = handle_tag_testread(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            else if(AppCmd_Packet.p == 4)//test read 群读
            {
                status_l = handle_tag_testread(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            else	//单张
            {
                status_l = handle_tag_read(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }

            if(!status_l)
            {
                return;
            }
            break;

        case INS_TAG_WRITE:	//写标签
            hostcmd_macops->cpu.get_msctr(&hostcmd_macops->macCommandStartTimeMs);
            //printf("hostcmd_macops->macCommandStartTimeMs %d \r\n",hostcmd_macops->macCommandStartTimeMs);
            if(AppCmd_Packet.p == 1)	//群写 write
            {
                //handle_tag_testwrite_inv
                status_l = handle_tag_write_inv(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            else if(AppCmd_Packet.p == 3)//test write
            {
                status_l = handle_tag_testwrite(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            else if(AppCmd_Packet.p == 4)//群写 test write
            {
                status_l = handle_tag_testwrite_inv(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            else
            {
                status_l = handle_tag_write(AppCmd_Packet.data, AppCmd_Packet.dlen);
            }
            if(!status_l)
            {
                return;
            }

            break;

        case INS_TAG_ERASE:	//擦除标签
            status_l = handle_tag_erase(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TAG_LOCK:	//锁定标签
            status_l = handle_tag_lock(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TAG_KILL:	//灭活标签
            status_l = handle_tag_kill(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

#ifdef SUPPORT_6B
        case INS_TAG_QUERYLOCK:		//获取锁定状态
            status_l = handle_tag_querylock(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TAG_TRANS:		//数据透传
            status_l =  handle_tag_transmission(AppCmd_Packet.p, AppCmd_Packet.data, AppCmd_Packet.dlen);
            break;
#endif

        case INS_TEMPTAG_READVAL:		//读测温标签传感器数据
            status_l = handle_temptag_readvalue(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TEMPTAG_READMEM:		//读测温标签存储数据
            status_l = handle_fmtag_readmem(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TEMPTAG_WRITEMEM:		//写测温标签存储数据
            status_l = handle_fmtag_writemem(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_TEMPTAG_TLOGGER:		//测温标签定时测温
            status_l = handle_fmtag_rtctemp(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;
        case INS_TEMPTAG_WAKEUP:		//测温标签唤醒
            status_l = handle_temptag_wakeup(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;
        case INS_TEMPTAG_DEEPSLEEP:		//测温标签睡眠
            status_l = handle_temptag_deepsleep(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;
        case INS_TEMPTAG_INITREGFILE:   //测温标EPC初始化
            status_l = handle_temptag_initregfile(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;
        case INS_TEMPTAG_MODECHK:   //模式检测，可以检测电池状态
            status_l = handle_temptag_statecheck(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        case INS_FMTAG_LEDCTRL:		//标签LED控制
            status_l = handle_fmtag_ledcrl(AppCmd_Packet.data, AppCmd_Packet.dlen);
            if(!status_l)
            {
                return;
            }
            break;

        default:
            status_h = FM_INS_ERR;
            break;
        }
        break;

    default:
        status_h = FM_CLA_ERR;
        break;
    }

    if(status_h)
        goto CMD_END;

    if(status_l)
    {
        status_h = FM_DEVDEFINE_FAIL;
        resp_d[0] = status_l;
        resp_l = 1;
        goto CMD_END;
    }

CMD_END:
    AppCmd1_Resp_InPacket(status_h,resp_d,resp_l);
}

/*********************************************************************************************************
** 函数名称: handle_setconfig_default
** 函数功能: 设备复位
** 输入参数: None
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_setconfig_default(uint8_t p)
{
    if(p)
    {
        //天线参数恢复默认值
        antparm_set_default();

        if(p==2)
        {
            handle_oemimg_operate(1);	//将镜像区备份载入OEM
        }
    }
    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_write_jumpflag
** 函数功能: 写跳转标志位
** 输入参数: jump_mode(0-APP;1-Boot)
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_write_jumpflag(uint8_t jump_mode)
{
    KeyDataInfo_Def KeyDataInfo;

    LoadKeyData(&KeyDataInfo);

    if(jump_mode==1)
    {
        KeyDataInfo.JumpFlag = 0xFFFFFFFF;
    }
    else
    {
        KeyDataInfo.JumpFlag = 0x0000AA55;
    }

    SaveKeyData(KeyDataInfo);

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_calculate_appcrc
** 函数功能: 计算CRC值
** 输入参数: crc_16bit: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_calculate_appcrc(uint8_t *crc, uint16_t *crc_len)
{
    uint16_t crc_16bit = CalculateAppCrc();

    //低字节在前
    crc[0] = (uint8_t)crc_16bit;
    crc[1] = (uint8_t)(crc_16bit>>8);
    *crc_len = 2;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_get_deviceinfo
** 函数功能: 设备信息
** 输入参数: info_tag: [输入]
**			 info_data: [输出]
**			 info_len: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_get_deviceinfo(uint8_t info_tag, uint8_t *info_data, uint16_t *info_len)
{
    uint8_t info[100]= {0};
    uint8_t tag[5] = {0x00,0x20,0x21,0x22,0x23};		//标签索引
    uint8_t tag_lenth[5] = {1,2,3,strlen(DeviceInfo),strlen(ChipInfo)};			//标签内容
    uint8_t *tag_value_p[5] = {(uint8_t*)&DeviceRunMode,(uint8_t*)&DeviceType,(uint8_t*)&DeviceVersion,(uint8_t*)&DeviceInfo, (uint8_t*)&ChipInfo}; 	//标签值

    uint16_t tlen=0;
    uint16_t i=0;

    //此处读取硬件信息
    char hw_str[5]= {0};
    uint16_t hw_int =0;
//	char DeviceInfo[]="FM8418J04N-001-V1.10"; 			//设备描述

    hw_int = (hw_ver_flag&0x00FF0000)>>16;
    sprintf(hw_str, "%02d", hw_int);
    memcpy(&DeviceInfo[7],&hw_str,2);		//更新通道数

    hw_int = hw_ver_flag&0x0FFF;
    sprintf(hw_str, "%04X", hw_int);
    memcpy(&DeviceInfo[11],&hw_str[1],3);	//更新硬件版本

    hw_int = (hw_ver_flag&0xFF000000)>>28;
    if(hw_int==0x04)
    {
        DeviceInfo[9]='B';
    }
    else if(hw_int==0x08)
    {
        DeviceInfo[9]='A';
    }
    else if(hw_int==0x0C)
    {
        DeviceInfo[9]='C';
    }
    else
    {
        DeviceInfo[9]='N';
    }
    DeviceInfo[16]='0'+DeviceVersion[0];
    DeviceInfo[18]='0'+DeviceVersion[1];
    DeviceInfo[19]='0'+DeviceVersion[2];

    for(uint8_t j=0; j<5; j++)
    {
        info[i] = tag[j];
        info[i+1] = tag_lenth[j];
        memcpy(&info[i+2],tag_value_p[j],tag_lenth[j]);

        tlen = 2+tag_lenth[j];
        if(info_tag == tag[j])	//返回信息
        {
            *info_len = tlen;
            memcpy(info_data,&info[i],tlen);
            return FM_OK;
        }

        i+=tlen;
    }

    if(info_tag == 0xFF)
    {
        *info_len = i;
        memcpy(info_data,info,i);
        return FM_OK;
    }

    return ERR_FM_CMD_ERR;
}


/*********************************************************************************************************
** 函数名称: handle_get_uid
** 函数功能: 获取设备UID
** 输入参数: uid: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_get_uid(uint8_t *uid, uint16_t *uid_len)
{
    uint32_t UID[3];
    /**
     * @brief Return the unique device identifier (UID based on 96 bits)
     * @param UID pointer to 3 words array.
     * @retval Device identifier
     */
    UID[0]  = (uint32_t)(READ_REG(*((uint32_t *) UID_BASE)));
    UID[1]  = (uint32_t)(READ_REG(*((uint32_t *)(UID_BASE + 4U))));
    UID[2]  = (uint32_t)(READ_REG(*((uint32_t *)(UID_BASE + 8U))));

    cpu_to_le32p((u8*)&uid[0],UID[0]);
    cpu_to_le32p((u8*)&uid[4],UID[1]);
    cpu_to_le32p((u8*)&uid[8],UID[2]);

    *uid_len = 12;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_get_manuinfo
** 函数功能: 获取厂商信息
** 输入参数: manu_info: [输入/出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_get_manuinfo(uint8_t *manu_info, uint16_t *manu_len)
{

    *manu_len = strlen(DeviceManuInfo);
    memcpy(manu_info,DeviceManuInfo,*manu_len);

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_beep_ctrl
** 函数功能: 蜂鸣器控制
** 输入参数: mode: [输入]
**			 delay_time: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_beep_ctrl(uint8_t mode, uint16_t delay_time)
{
    if(mode == 2)	//测试模式
    {
        uint32_t temp = led_beep_flag;
        led_beep_flag = 0x08;
        hostcmd_macops->cpu.beep_ctrl(ON, 3, delay_time);
        led_beep_flag = temp;

        return FM_OK;
    }

    //非测试模式，需要修改OEM
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_LED_BEEP_AVAIL,&led_beep_flag);
    if(mode == 0)	//关闭
    {
        led_beep_flag &= ~0x08;
    }
    else if(mode == 1)	//开启
    {
        led_beep_flag |= 0x08;
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }
    hostcmd_macops->oemcfg.local_write(OEMCFGADDR_LED_BEEP_AVAIL,led_beep_flag);
    hostcmd_macops->oemcfg.flush();

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_gpio_ctrl
** 函数功能: gpio控制
** 输入参数: io_num:[输入]
** 			 io_mode: [输入]
**			 io_cfg: [输入]
**			 io_wr_level: [输入]
**			 io_rd_level: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_gpio_ctrl(uint8_t *io_cfg_data,  uint8_t io_cfg_datalen, uint8_t *io_rd_level)
{
    GPIO_TypeDef *GPIO_IOPort[4]= {CPUPORT_GPIO_0,CPUPORT_GPIO_1,CPUPORT_GPIO_2,CPUPORT_GPIO_3};
    uint32_t GPIO_IOPinx[4]= {CPUIO_GPIO_0,CPUIO_GPIO_1,CPUIO_GPIO_2,CPUIO_GPIO_3};

    uint32_t GPIO_Pull[3] = {LL_GPIO_PULL_NO, LL_GPIO_PULL_UP, LL_GPIO_PULL_DOWN};
    uint32_t GPIO_Dir[2] = {LL_GPIO_DIRECTION_OUT, LL_GPIO_DIRECTION_IN};

    GPIO_TypeDef *GPIOx;
    uint32_t GPIOPinx;
    uint32_t inout;
    uint32_t pullupctl;
    uint32_t rd_level;

    uint8_t io_num =  io_cfg_data[0];
    uint8_t io_mode = io_cfg_data[1];
    uint8_t io_cfg = io_cfg_data[2];
    uint8_t io_wr_level = io_cfg_data[3];

    uint32_t hw_ch = (hw_ver_flag&0x00FF0000)>>16;
    uint32_t hw_ver = hw_ver_flag&0x0FFF;

    if( hw_ch == 1)
    {
        if( hw_ver==1 || hw_ver==4 )
        {
            GPIO_IOPort[0] = GPIOE;
            GPIO_IOPort[1] = GPIOE;
            GPIO_IOPort[2] = GPIOA;

            GPIO_IOPinx[0] = GPIO_PIN_1;
            GPIO_IOPinx[1] = GPIO_PIN_5;
            GPIO_IOPinx[2] = GPIO_PIN_5;
        }
        else if( hw_ver== 3 )//U03不支持
        {
        }
        else
        {
            GPIO_IOPort[0] = GPIOE;
            GPIO_IOPort[1] = GPIOE;
            GPIO_IOPort[2] = GPIOE;
            GPIO_IOPort[3] = GPIOE;

            GPIO_IOPinx[0] = GPIO_PIN_2;
            GPIO_IOPinx[1] = GPIO_PIN_3;
            GPIO_IOPinx[2] = GPIO_PIN_4;
            GPIO_IOPinx[3] = GPIO_PIN_5;
        }
    }
    else if( hw_ch == 4 )
    {
        GPIO_IOPort[0] = GPIOE;
        GPIO_IOPort[1] = GPIOE;
        GPIO_IOPort[2] = GPIOE;
        GPIO_IOPort[3] = GPIOE;

        GPIO_IOPinx[0] = GPIO_PIN_2;
        GPIO_IOPinx[1] = GPIO_PIN_4;
        GPIO_IOPinx[2] = GPIO_PIN_3;
        GPIO_IOPinx[3] = GPIO_PIN_5;
    }
    else
    {
        GPIO_IOPort[0] = GPIOE;
        GPIO_IOPort[1] = GPIOE;
        GPIO_IOPort[2] = GPIOE;
        GPIO_IOPort[3] = GPIOE;

        GPIO_IOPinx[0] = GPIO_PIN_2;
        GPIO_IOPinx[1] = GPIO_PIN_3;
        GPIO_IOPinx[2] = GPIO_PIN_4;
        GPIO_IOPinx[3] = GPIO_PIN_5;
    }

    if( io_cfg_datalen<4 || io_num>3 || ((io_cfg>>4)&0x0F)>2 || (io_cfg&0x0F)>1 )
        return ERR_FM_CMD_ERR;

    GPIOx = GPIO_IOPort[io_num];
    GPIOPinx = GPIO_IOPinx[io_num];

    pullupctl = GPIO_Pull[(io_cfg>>4)&0x0F];
    inout = GPIO_Dir[io_cfg&0x0F];

    if(io_mode==0x00)	//配置模式
    {
        hostcmd_macops->cpu.cfg_gpio(GPIOx, GPIOPinx, inout, pullupctl);
        hostcmd_macops->cpu.wr_gpio(GPIOx, GPIOPinx, io_wr_level);
    }
    else if(io_mode==0x01)	//输出模式
    {
        hostcmd_macops->cpu.wr_gpio(GPIOx, GPIOPinx, io_wr_level);
    }
    else if(io_mode==0x02)	//输入模式
    {
        hostcmd_macops->cpu.rd_gpio(GPIOx, GPIOPinx, &rd_level);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    *io_rd_level = (uint8_t)rd_level;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_uart_setbps
** 函数功能: 配置uart参数
** 输入参数: uart_cfg: [输入]
**			 uart_cfg_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_uart_setbps(uint8_t *uart_cfg, uint8_t uart_cfg_len)
{
    uint8_t parity;
    uint8_t stopbit;

    uint32_t bps;
    uint32_t cfg;

    if(uart_cfg_len<3 || uart_cfg[0]>9 || uart_cfg[1]>2 || uart_cfg[2]>2)
        return ERR_FM_CMD_ERR;

    bps = UART_BPS[uart_cfg[0]];
    parity = UART_PARITY[uart_cfg[1]];
    stopbit = UART_STOPBIT[uart_cfg[2]];

//	hostuart_lowlevel_init(hostcmd_macops, bps, stopbit, parity);	//复位生效，此处不修改

    cfg = (parity<<4) | stopbit;
    bps = (cfg<<24)|bps;

    hostcmd_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS5,bps);
    hostcmd_macops->oemcfg.flush();

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_reg_read
** 函数功能: 读寄存器
** 输入参数: p: [输入]
**			 addr: [输入]
**			 data: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_reg_read(uint8_t p, uint32_t addr, uint32_t *data)
{
    int retval = 0;
    uint32_t reg_val = 0;

    if(p == 0x00)	//rfid
    {
        retval |= hostcmd_macops->FM13RDif.rd_reg((uint16_t)addr, (uint16_t*)&reg_val );
    }
    else if(p == 0x01)	//host local
    {
        retval = hostcmd_macops->hostif.loc_rd_reg((uint16_t)addr, &reg_val);
    }
    else if(p == 0x02)	//oem
    {
        if(addr == 0x11A3 || addr == 0x11A4)
        {
            return ERR_FM_CMD_ERR;
        }
        retval = hostcmd_macops->oemcfg.local_read(addr, &reg_val);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    if(retval != 0)
    {
        return FM_REG_ERR;
    }

    *data = reg_val;
    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_reg_write
** 函数功能: 写寄存器
** 输入参数: p: [输入/出]
**			 addr: [输入/出]
**			 data: [输入/出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_reg_write(uint8_t p, uint32_t addr, uint32_t data)
{
    int retval = 0;

    if(p == 0x00)	//rfid
    {
        retval |= hostcmd_macops->FM13RDif.wr_reg((uint16_t)addr, (uint16_t)data );
    }
    else if(p == 0x01)	//host local
    {
        retval = hostcmd_macops->hostif.loc_wr_reg((uint16_t)addr, data);

        if(addr == HST_CMD)	//如果是hstcmd寄存器，需要开启执行
        {
            hostcmd_macops->csm.state = MACSTATE_EXEC;
            hostcmd_hstcmd_write = 1;
        }
    }
    else if(p == 0x02)	//oem
    {
        retval |= hostcmd_macops->oemcfg.local_write(addr, data);
        retval |= hostcmd_macops->oemcfg.flush();
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    if(retval != 0)
    {
        return FM_REG_ERR;
    }

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_oemimg_operate
** 函数功能: OEM镜像操作
** 输入参数: mode: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_oemimg_operate(uint8_t mode)
{
    uint32_t dest;
    uint32_t *src;
    uint32_t l = OEMIMGLEN/4;	//word 长度

    if(mode == 1)	//将镜像备份值载入至当前OEM区
    {
        dest = OEMCFGSTART;
        src = (uint32_t*)OEMIMGSTART;
    }
    else			//将OEM区保存至镜像区进行备份
    {
        dest = OEMIMGSTART;
        src = (uint32_t*)OEMCFGSTART;
    }
    return FLASH_Write(dest,src,l);
}

/*********************************************************************************************************
** 函数名称: handle_set_matchrule
** 函数功能: 设置匹配规则
** 输入参数: p: [输入]
**			 match_data: [输入]
**			 data_len: [输入]
**			 rule_bitmap: [输出]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_set_matchrule(uint8_t p, uint8_t *match_data, uint16_t data_len, uint8_t *rule_bitmap)
{
    int i=0,j= 0;

    int tmpret    = 0;
    char inv_tgt  = 0,
         action   = 0,
         membank  = 0;

    uint32_t mem_sel = 0;
    uint32_t mem_ptr = 0;

    uint32_t bit_len   = 0;
    uint32_t byte_len  = 0;
    uint32_t dword_len = 0;

    uint32_t mask[16]= {0};
    uint32_t mask_desc_cfg = 0;
    uint32_t profile_protocol;

    uint8_t sel;
    uint32_t ptr;
    uint32_t blen,dlen;

    if(p)	//重置规则,所有参数清零
    {
        //HST_TAGMSK_DESC清除过滤数据
        for(i=0; i<8; i++)
        {
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_SEL, i );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_CFG, 0 );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_BANK, 0 );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_PTR,  0 );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_LEN,  0 );
            for(j=0; j<8; j++)
            {
                tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_0_3+j,  0);
            }
        }

        //清除EPC匹配数据
        tmpret |= hostcmd_macops->hostif.loc_wr_reg(HST_INV_EPC_MATCH_CFG, 0 );

        for(j=0; j<16; j++)
        {
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_INV_EPCDAT_0_3+j,  0);
        }

        hostcmd_match_rule_bitmap = 0;
        return FM_OK;
    }

    //创建规则
    if( data_len < 9 )	//先判断指令长度正常
    {
        return ERR_FM_CMD_ERR;
    }

    mem_sel = match_data[0];
    mem_ptr = le32p_to_cpu(&match_data[1]);
    bit_len = le32p_to_cpu(&match_data[5]);

    byte_len = (bit_len%8)?(bit_len/8+1):(bit_len/8);		//bit len -> byte len
    dword_len = (bit_len%32)?(bit_len/32+1):(bit_len/32);		//bit len -> dword len

    if( data_len < (byte_len+9) )	//再判断数据域长度
    {
        return ERR_FM_CMD_ERR;
    }

    memcpy((u8*)&mask, &match_data[9], byte_len);

    if(	mem_sel == 0x04)	//HST_INV_EPC
    {
        tmpret |= hostcmd_macops->hostif.loc_wr_reg(HST_INV_EPC_MATCH_CFG, mem_ptr<<11 | bit_len<<2 | 0x1 );

        for(j=0; j<dword_len; j++)
        {
            tmpret |= hostcmd_macops->hostif.loc_wr_reg(HST_INV_EPCDAT_0_3+j, mask[j] );
        }
    }
    else	//HST_TAGMSK
    {
        inv_tgt  = 0x4;		//100b-SL
        action   = 0x0;		//000b-assert SL or inventoried → A
        membank  = mem_sel;

#ifdef SUPPORT_29K
        hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
        if((profile_protocol == PROFILE_PROT_GB)&&!(membank&0xF0))	//G
        {
            membank <<= 4;
        }
#endif
        sel = (bit_len%224)?(bit_len/224+1):(bit_len/224);      //7个word,一个SEL
        mask_desc_cfg = (0x0001) | (inv_tgt<<1) | (action<<4);
        for( i=0; i<sel; i++)
        {
            ptr = mem_ptr+i*224;
            blen = (bit_len>=224)?224:bit_len;
            dlen = (blen%32)?(blen/32+1):(blen/32);
            if(i == 0)
            {
                inv_tgt  = 0x4;		//100b-SL
                action   = 0x0;		//000b-assert SL or inventoried → A
                sel = (bit_len%224)?(bit_len/224+1):(bit_len/224);      //7个word,一个SEL
                mask_desc_cfg = (0x0001) | (inv_tgt<<1) | (action<<4);
            }
            else
            {
                inv_tgt  = 0x4;		//100b-SL
                action   = 0x2;		//000b-assert SL or inventoried → A
                sel = (bit_len%224)?(bit_len/224+1):(bit_len/224);      //7个word,一个SEL
                mask_desc_cfg = (0x0001) | (inv_tgt<<1) | (action<<4);
            }
            tmpret  = hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_SEL, i );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_CFG, mask_desc_cfg );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_BANK, membank );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_PTR,  ptr);
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_LEN,  blen );

            for(j=0; j<dlen; j++)
            {
                tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_0_3+j, mask[j+i*7] );
            }
            bit_len-=blen;
        }

        for(i=sel; i<8; i++)
        {
            tmpret  = hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_SEL, i );
            tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_CFG, 0 );
        }
    }

    hostcmd_match_rule_bitmap = (1<<mem_sel);
    *rule_bitmap = hostcmd_match_rule_bitmap;
    return FM_OK;
}



/*********************************************************************************************************
** 函数名称: handle_set_antparam
** 函数功能: 天线参数
** 输入参数: wr_param: [输入]
**			 param_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_set_antparam(uint8_t *wr_param, uint16_t param_len)
{
    uint16_t i=0;
    uint8_t tag;
    uint8_t len;

    uint8_t profile_modify=0;

    HostCmd_AntParm_Def	temp_antparm;
    memcpy((uint8_t*)&temp_antparm,(uint8_t*)&hostcmd_antparm_ram,sizeof(HostCmd_AntParm_Def));

    while(i<param_len)
    {
        tag = wr_param[i];
        len = wr_param[i+1];

        switch(tag)
        {
        case SAVEMODE_TAG:
            temp_antparm.SaveMode = wr_param[i+2];
            break;

        case HEARTBEAT_TAG:
            temp_antparm.Heartbeat = wr_param[i+2];
            break;

        case PROFILENUM_TAG:
            temp_antparm.ProfileNum = wr_param[i+2];
            profile_modify = 1;
            if( temp_antparm.ProfileNum >= RFTC_NUM_DEFAULT_PROFILES )
                return ERR_FM_CMD_ERR;
            break;

        case TARGET_TAG:
            temp_antparm.TARGET = wr_param[i+2];
            if( temp_antparm.TARGET > 1 )
                return ERR_FM_CMD_ERR;
            break;

        case SESSION_TAG:
            temp_antparm.SESSION = wr_param[i+2];
            if( temp_antparm.SESSION > 3 )
                return ERR_FM_CMD_ERR;
            break;

        case TAGFOCUS_TAG:
            temp_antparm.TagFocus = le32p_to_cpu(&wr_param[i+2]);
            break;

        case ANT_CHAN_TAG:
            temp_antparm.AntChannel = le16p_to_cpu(&wr_param[i+2]);
            break;

        case ANT_POWER_TAG:
            memcpy((uint8_t*)&temp_antparm.AntPower,&wr_param[i+2],len);
            break;

        case QUERY_TIME_TAG:
            memcpy((uint8_t*)&temp_antparm.QueryTime,&wr_param[i+2],len);
            break;

        case QUERY_CNT_TAG:
            memcpy((uint8_t*)&temp_antparm.QueryCount,&wr_param[i+2],len);
            break;

        case QUERY_CIR_TAG:
            memcpy((uint8_t*)&temp_antparm.QueryCircle,&wr_param[i+2],len);
            break;

        case ANT_INT_TAG:
            temp_antparm.AntInterval = le32p_to_cpu(&wr_param[i+2]);
            break;

        case ANT_CIR_INT_TAG:
            temp_antparm.AntCirInterval = le32p_to_cpu(&wr_param[i+2]);
            break;

        case ANT_CIR_CNT_TAG:
            temp_antparm.AntCirCount = le32p_to_cpu(&wr_param[i+2]);
            break;

        default:
            return ERR_FM_CMD_ERR;
        }

        i+=(2+len);
    }

    if(temp_antparm.SaveMode)
    {
        antparm_save(temp_antparm);		//天线参数掉电保存
        antparm_load(&hostcmd_antparm_ram);
    }
    else
    {
        memcpy((uint8_t*)&hostcmd_antparm_ram,(uint8_t*)&temp_antparm,sizeof(HostCmd_AntParm_Def));
    }
    antparm_config(profile_modify);	//写入host寄存器

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_get_antparam
** 函数功能: 获取天线参数
** 输入参数: tagdata: [输入]
**			 tagdata_len: [输入]
**			 rd_param: [输出]
**			 param_len: [输出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_get_antparam(uint8_t *tagdata, uint16_t tagdata_len, uint8_t *rd_param, uint16_t *param_len)
{
    const uint8_t tag[] = {
        SAVEMODE_TAG, HEARTBEAT_TAG,PROFILENUM_TAG,TARGET_TAG,SESSION_TAG,
        TAGFOCUS_TAG,
        ANT_CHAN_TAG,ANT_POWER_TAG,QUERY_TIME_TAG,QUERY_CNT_TAG,QUERY_CIR_TAG,
        ANT_INT_TAG,ANT_CIR_INT_TAG,ANT_CIR_CNT_TAG,
    };

    uint16_t i=0,j=0;
    uint16_t len;
    HostCmd_AntParm_Def	*antparm;

    uint8_t location = tagdata[0];
    uint8_t read_tag = tagdata[1];
    uint8_t read_num;

    if(!tagdata_len)
    {
        return ERR_FM_CMD_ERR;
    }

    if(location)	//读取flash值
    {
        antparm = hostcmd_antparm_flash;
    }
    else
    {
        antparm = &hostcmd_antparm_ram;
    }

    if(read_tag == 0xFF)	//读取全部标签
    {
        read_num = sizeof(tag);
    }
    else	//读取单一标签
    {
        read_num = 1;
    }

    for(j=0; j<read_num; j++)
    {
        if(read_tag == 0xFF)	//全标签就是轮询
        {
            rd_param[i] = tag[j];
        }
        else	//单标签读取当前值
        {
            rd_param[i] = read_tag;
        }

        switch(rd_param[i])
        {
        case SAVEMODE_TAG:
            len = sizeof(antparm->SaveMode);
            memcpy(&rd_param[i+2],&antparm->SaveMode,len);
            break;

        case HEARTBEAT_TAG:
            len = sizeof(antparm->Heartbeat);
            memcpy(&rd_param[i+2],&antparm->Heartbeat,len);
            break;

        case PROFILENUM_TAG:
            len = sizeof(antparm->ProfileNum);
            memcpy(&rd_param[i+2],&antparm->ProfileNum,len);
            break;

        case TARGET_TAG:
            len = sizeof(antparm->TARGET);
            memcpy(&rd_param[i+2],&antparm->TARGET,len);
            break;

        case SESSION_TAG:
            len = sizeof(antparm->SESSION);
            memcpy(&rd_param[i+2],&antparm->SESSION,len);
            break;

        case TAGFOCUS_TAG:
            len = sizeof(antparm->TagFocus);
            memcpy(&rd_param[i+2],&antparm->TagFocus,len);
            break;

        case ANT_CHAN_TAG:
            len = sizeof(antparm->AntChannel);
            memcpy(&rd_param[i+2],&antparm->AntChannel,len);
            break;

        case ANT_POWER_TAG:
            len = sizeof(antparm->AntPower);
            memcpy(&rd_param[i+2],&antparm->AntPower,len);
            break;

        case QUERY_TIME_TAG:
            len = sizeof(antparm->QueryTime);
            memcpy(&rd_param[i+2],&antparm->QueryTime,len);
            break;

        case QUERY_CNT_TAG:
            len = sizeof(antparm->QueryCount);
            memcpy(&rd_param[i+2],&antparm->QueryCount,len);
            break;

        case QUERY_CIR_TAG:
            len = sizeof(antparm->QueryCircle);
            memcpy(&rd_param[i+2],&antparm->QueryCircle,len);
            break;

        case ANT_INT_TAG:
            len = sizeof(antparm->AntInterval);
            memcpy(&rd_param[i+2],&antparm->AntInterval,len);
            break;

        case ANT_CIR_INT_TAG:
            len = sizeof(antparm->AntCirInterval);
            memcpy(&rd_param[i+2],&antparm->AntCirInterval,len);
            break;

        case ANT_CIR_CNT_TAG:
            len = sizeof(antparm->AntCirCount);
            memcpy(&rd_param[i+2],&antparm->AntCirCount,len);
            break;

        default:
            break;
        }

        rd_param[i+1] = len;
        i+=(2+len);
    }

    *param_len = i;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_get_profiledesc
** 函数功能: 获取当前profile描述
** 输入参数: profilenum: [输入]
**			 descrpt_data: [输出]
**			 descrpt_len: [输出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_get_profiledesc(uint8_t profilenum, uint8_t *descrpt_data, uint16_t *descrpt_len)
{
    int tmpret  = 0;

    if( profilenum >= RFTC_NUM_DEFAULT_PROFILES )
        return ERR_FM_CMD_ERR;

    tmpret |= hostcmd_macops->hostif.loc_wr_reg( HST_RFTC_PROF_SEL, (uint32_t)profilenum);

    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_CFG, 			(uint32_t*)&descrpt_data[0] );		//0x0B62
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_ID_HIGH, 		(uint32_t*)&descrpt_data[4] );		//0x0B63
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_ID_LOW, 			(uint32_t*)&descrpt_data[8] );		//0x0B64
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_IDVER, 			(uint32_t*)&descrpt_data[12] );		//0x0B65
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_PROTOCOL, 		(uint32_t*)&descrpt_data[16] );		//0x0B66
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_R2TMODTYPE, 		(uint32_t*)&descrpt_data[20] );		//0x0B67
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_TARI, 			(uint32_t*)&descrpt_data[24] );		//0x0B68
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_X, 				(uint32_t*)&descrpt_data[28] );		//0x0B69
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_PW, 				(uint32_t*)&descrpt_data[32] );		//0x0B6A
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_RTCAL, 			(uint32_t*)&descrpt_data[36] );		//0x0B6B
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_TRCAL, 			(uint32_t*)&descrpt_data[40] );		//0x0B6C
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_DIVIDERATIO, 	(uint32_t*)&descrpt_data[44] );		//0x0B6D
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_MILLERNUM, 		(uint32_t*)&descrpt_data[48] );		//0x0B6E
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_T2RLINKFREQ, 	(uint32_t*)&descrpt_data[52] );		//0x0B6F
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_VART2DELAY, 		(uint32_t*)&descrpt_data[56] );		//0x0B70
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_RXDELAY, 		(uint32_t*)&descrpt_data[60] );		//0x0B71
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_MINTOTT2DELAY, 	(uint32_t*)&descrpt_data[64] );		//0x0B72
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_TXPROPDELAY, 	(uint32_t*)&descrpt_data[68] );		//0x0B73
    tmpret |= hostcmd_macops->hostif.loc_rd_reg( MAC_RFTC_PROF_RSSIAVECFG, 		(uint32_t*)&descrpt_data[72] );		//0x0B74

    *descrpt_len = 76;

    if(tmpret)
    {
        *descrpt_len = 0;
        return FM_PARAM_GET_ERR;
    }
    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_set_hopfreq
** 函数功能: 设置天线的跳频频率参数
** 输入参数: freq_param: [输入]
**			 param_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_set_hopfreq(uint8_t *freq_param, uint16_t param_len)
{
    uint8_t region = freq_param[0];
    uint8_t mode = freq_param[1];
    uint16_t list_len = param_len-2;
    uint32_t cfg,freq;

    if( param_len<2 || param_len>52)
        return ERR_FM_CMD_ERR;

    hostcmd_macops->oemcfg.local_write(OEMCFGADDR_REGULATORY_REGION, region);	//频率区域

    if(mode == 0)	//读写器不自动选择频点，只能根据指定的频率列表使用频点
    {
        for(uint8_t i=0; i<50; i++)
        {
            uint32_t index = freq_param[2+i];
            if( index==0 || i>=list_len)
            {
                cfg = 0x1;
                freq = 0;
            }
            else
            {
                cfg = 0x3;
                freq = FreqCfg_List[region][index-1];
            }
            hostcmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_CHAN_INFO+(i*3), cfg);
            hostcmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_PLLDIVMULT+(i*3), freq);
        }
        hostif_region_frqch_init(region);
    }
    else			//读写器在RF频段内自动选择频点
    {
        for(uint8_t i=0; i<50; i++)
        {
            hostcmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_CHAN_INFO+(i*3), 0);
            hostcmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_PLLDIVMULT+(i*3), 0);
        }
        hostif_region_frqch_init(region);
    }

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_set_hopfreq
** 函数功能: 设置天线的跳频频率参数
** 输入参数: freq_param: [输入]
**			 param_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_set_fixfreq(uint8_t *freq_param, uint16_t param_len)
{
    uint8_t region = freq_param[0];
    uint8_t mode = freq_param[1];
    uint32_t freq = le32p_to_cpu(&freq_param[2]);

    if(param_len < 2)
        return ERR_FM_CMD_ERR;

    if(mode==0 && param_len <6)
        return ERR_FM_CMD_ERR;

    if(mode == 0)	//设置固定频率
    {
        hostcmd_macops->hostif.loc_wr_reg( HST_SET_FREQUENCY_CFG, 0x00000101 );
        hostcmd_macops->hostif.loc_wr_reg( HST_SET_FREQUENCY_KHZ, (region<<20 | freq) );

        hostcmd_macops->hostif.loc_wr_reg( HST_CMD, CMD_SET_FREQUENCY);
        hostcmd_macops->csm.state = MACSTATE_EXEC;
        hostcmd_hstcmd_exec = 1;
    }
    else			//恢复跳频频率
    {
        hostcmd_macops->hostif.loc_wr_reg( HST_TEST_FREQUENCY_PLLDIVMULT, 0 );
    }

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_get_hopfreq
** 函数功能: 获取天线的跳频频率参数
** 输入参数: freq_param: [输入]
**			 param_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_get_hopfreq(uint8_t *freq_param, uint16_t *param_len)
{
    uint32_t region;
    uint32_t cfg,freq;

    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_REGULATORY_REGION, &region);	//频率区域
    freq_param[0] = (uint8_t)region;

    for(uint8_t i=0; i<50; i++)
    {
        hostcmd_macops->oemcfg.local_read(OEMCFGADDR_FREQCFG_CHAN_INFO+(i*3), &cfg);
        hostcmd_macops->oemcfg.local_read(OEMCFGADDR_FREQCFG_PLLDIVMULT+(i*3), &freq);

        freq_param[1+i] =  0;

        if(cfg != 0x3)	//判断通道启动
            continue;

        for(uint8_t index=1; index<=50; index++)
        {
            if(freq == FreqCfg_List[region][index-1])	//从索引中获取值
            {
                freq_param[1+i] = index;
                break;
            }
        }
    }

    *param_len = 51;
    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_end
** 函数功能: 停止盘点指令
** 输入参数: p_standard: [输入]
**			 mode: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_tag_end(uint8_t mode)
{
    if(mode==0x01)	//ABORT，暂停盘点
    {
        hostcmd_macops->hostif.llif.setABORT();
    }
    else if(mode==0x02)		//CANCEL，退出盘点
    {
        hostcmd_macops->hostif.llif.setCANCEL();
    }
    unsigned int curr_cmd;
    hostcmd_macops->hostif.loc_rd_reg(HST_CMD,&curr_cmd);
    if(hostcmd_tagflag_query)	//在盘点过程中停止，则不直接应答，且序号回退
    {
        AppCmd_Packet.seq = cmd_query_sn;
        hostcmd_tagflag_query = 0;
        //    HostCmdData.tx_disable = 1;

        return 1;
    }
    else	//不在盘点中
    {
        ClrLongBuf(tagPacket,sizeof(tagPacket));
        tagLen = 0;
        tagSeqNo = 0;

        return 0;
    }
}


/*********************************************************************************************************
** 函数名称: tag_query_config
** 函数功能: 盘点参数配置
** 输入参数: uint32_t profile_protocol,协议类型
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void tag_query_config(uint32_t profile_protocol)
{
    hstQueryCfg_t hstQueryCfg= {0};
    uint32_t mask_desc_cfg;

    hostcmd_macops->hostif.loc_wr_reg( HST_TAGMSK_DESC_SEL, 0 );
    hostcmd_macops->hostif.loc_rd_reg( HST_TAGMSK_DESC_CFG, &mask_desc_cfg );	//读取匹配参数
//    hostcmd_macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg.raw);

//	inv_tgt  = 0x4;		//100b-SL
//  action   = 0x0;		//000b-assert SL or inventoried → A;匹配标志设为1；

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        if(mask_desc_cfg&1)
            hstQueryCfg.fld.query_sel  = 3;		//11: SL
        else
            hstQueryCfg.fld.query_sel  = 1;
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        if(mask_desc_cfg&1)
            hstQueryCfg.fld.query_sel  = 1;		//匹配标志为1的，参与盘点
        else
            hstQueryCfg.fld.query_sel  = 0;		//所有标签
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        if(mask_desc_cfg&1)
            hstQueryCfg.fld.query_sel  = 1;		//匹配标志为1的，参与盘点
        else
            hstQueryCfg.fld.query_sel  = 0;		//所有标签
    }
#endif
    hstQueryCfg.fld.query_target = hostcmd_antparm_ram.TARGET;
    hstQueryCfg.fld.query_session = hostcmd_antparm_ram.SESSION;
    hostcmd_macops->hostif.loc_wr_reg(HST_QUERY_CFG, hstQueryCfg.raw);
}

/*********************************************************************************************************
** 函数名称: handle_tag_query
** 函数功能: 开始盘点
** 输入参数: p_standard: [输入]
**			 idata: [输入]
**			 idata_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_query(uint8_t inv_tid)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    handle_set_matchrule(1, NULL, 0, NULL);	//清匹配规则

    if(inv_tid)
    {
        hstInvCfg.fld.get_tid = 1;
    }
    else
    {
        hstInvCfg.fld.get_tid = 0;
    }
    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 0;
    hstInvCfg.fld.auto_sel  = 0;
    hstInvCfg.fld.disable_inv = 0;

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);

    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CINV);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 3;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KINV);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BINV);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    cmd_query_sn = AppCmd_Packet.seq;	//记录盘点帧序号

    hostcmd_tagflag_query = 1;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_tag_expand_query
** 函数功能: 开始盘点
** 输入参数:
**			 idata: [输入]
**			 idata_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_expand_query(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[6];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[7]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[9]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[2]);
    uint32_t wr_data[32]= {0};
    uint8_t i=0;


    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    handle_set_matchrule(1, NULL, 0, NULL);	//清匹配规则

    if(acc_data[0] == 1)//query mode
    {
        hstInvCfg.fld.read_bank = 0;
        hstInvCfg.fld.get_tid = 1;
        hstInvCfg.fld.write_bank = 0;
        hstInvCfg.fld.test_write_bank = 0;
        hstInvCfg.fld.test_read_bank = 0;
    }
    else if(acc_data[0] == 2)//盘点读
    {
        hstInvCfg.fld.read_bank = 1;
        hstInvCfg.fld.get_tid = 0;
        hstInvCfg.fld.write_bank = 0;
        hstInvCfg.fld.test_write_bank = 0;
        hstInvCfg.fld.test_read_bank = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);
    }
    else if(acc_data[0] == 3)//盘点写
    {
        hstInvCfg.fld.read_bank = 0;
        hstInvCfg.fld.get_tid = 0;
        hstInvCfg.fld.write_bank = 1;
        hstInvCfg.fld.test_write_bank = 0;
        hstInvCfg.fld.test_read_bank = 0;

        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

        for (i=0; i<tagacc_cnt; i++)	//写的数据载入
        {
            wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[11+2*i]);
            if (i == 16)
            {
                hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
            }
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
        }
    }
    else if(acc_data[0] == 4)//盘点测试读
    {
        hstInvCfg.fld.read_bank = 0;
        hstInvCfg.fld.get_tid = 0;
        hstInvCfg.fld.write_bank = 0;
        hstInvCfg.fld.test_write_bank = 0;
        hstInvCfg.fld.test_read_bank = 1;

        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);
    }
    else if(acc_data[0] == 5)//盘点测试写
    {
        hstInvCfg.fld.read_bank = 0;
        hstInvCfg.fld.get_tid = 0;
        hstInvCfg.fld.write_bank = 0;
        hstInvCfg.fld.test_write_bank = 1;
        hstInvCfg.fld.test_read_bank = 0;

        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

        for (i=0; i<tagacc_cnt; i++)	//写的数据载入
        {
            wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[11+2*i]);
            if (i == 16)
            {
                hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
            }
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
        }
    }
    else
    {
        hstInvCfg.fld.get_tid = 0;
        hstInvCfg.fld.read_bank = 0;
    }
    //hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 0;
    hstInvCfg.fld.auto_sel  = 0;
    hstInvCfg.fld.disable_inv = 0;

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_ACKCHECK_COUNT,&ack_check_count);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CINV);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 3;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KINV);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BINV);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    cmd_query_sn = AppCmd_Packet.seq;	//记录盘点帧序号

    hostcmd_tagflag_query = 1;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_read_inv
** 函数功能: 群读指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_read_inv(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if( (data_len<10) || (tagacc_cnt>255) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 1;
    hstInvCfg.fld.inv_algo  = 1;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CINV);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KINV);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BINV);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_tag_read
** 函数功能: 处理读取指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_read(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if( (data_len<10) || (tagacc_cnt>255) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CREAD);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KREAD);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BREAD);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_testread
** 函数功能: 处理读取指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_testread(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if( (data_len<10) || (tagacc_cnt>255) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CTESTREAD);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KREAD);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BREAD);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_write_inv
** 函数功能: 群读指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_testwrite_inv(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    uint32_t wr_data[32]= {0};
    uint8_t i=0;

    if( (data_len<(tagacc_cnt*2+10)) || (tagacc_cnt>32) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.test_write_bank = 1;
    hstInvCfg.fld.write_bank = 0;
    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_EXPAND_WRITE,&expand_write_cflag);
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

    for (i=0; i<tagacc_cnt; i++)	//写的数据载入
    {
        wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[10+2*i]);
        if (i == 16)
        {
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
    }

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CINV);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KINV);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BINV);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_write_inv
** 函数功能: 群读指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_write_inv(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    uint32_t wr_data[32]= {0};
    uint8_t i=0;

    if( (data_len<(tagacc_cnt*2+10)) || (tagacc_cnt>32) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.test_write_bank = 0;
    hstInvCfg.fld.write_bank = 1;
    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_EXPAND_WRITE,&expand_write_cflag);
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

    for (i=0; i<tagacc_cnt; i++)	//写的数据载入
    {
        wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[10+2*i]);
        if (i == 16)
        {
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
    }

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CINV);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KINV);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BINV);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}
/*********************************************************************************************************
** 函数名称: handle_tag_write
** 函数功能: 写标签指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_write(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    uint32_t wr_data[32]= {0};
    uint8_t i=0;

    if( (data_len<(tagacc_cnt*2+10)) || (tagacc_cnt>32) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_EXPAND_WRITE,&expand_write_cflag);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

    for (i=0; i<tagacc_cnt; i++)	//写的数据载入
    {
        wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[10+2*i]);
        if (i == 16)
        {
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
    }

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CWRITE);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KWRITE);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BWRITE);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_write
** 函数功能: 写标签指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_testwrite(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    uint32_t wr_data[32]= {0};
    uint8_t i=0;

    if( (data_len<(tagacc_cnt*2+10)) || (tagacc_cnt>32) )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->oemcfg.local_read(OEMCFGADDR_EXPAND_WRITE,&expand_write_cflag);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);	//指令数据写入word buff

    for (i=0; i<tagacc_cnt; i++)	//写的数据载入
    {
        wr_data[i] = (i<<16)| be16p_to_cpu(&acc_data[10+2*i]);
        if (i == 16)
        {
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        }
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), wr_data[i] );	//高半字节地址偏移，低半字节数据
    }

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CTESTWRITE);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_tag_erase
** 函数功能: 擦除标签指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_erase(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = acc_data[5];
    uint16_t tagacc_ptr = le16p_to_cpu(&acc_data[6]);
    uint16_t tagacc_cnt = le16p_to_cpu(&acc_data[8]);
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if(data_len<10)
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CBLOCKERASE);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KERASE);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}



/*********************************************************************************************************
** 函数名称: handle_tag_lock
** 函数功能: 标签锁定指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_lock(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;

    uint32_t tagacc_lock_cfg;
    uint8_t lock_cfg_config = acc_data[5];
    uint32_t lock_address = acc_data[6];
    uint16_t lock_cfg_mask = le16p_to_cpu(&acc_data[6]);
    uint16_t lock_cfg_action = le16p_to_cpu(&acc_data[8]);

    hstInvCfg_t hstInvCfg = {0};

    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if(data_len<10)
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        tagacc_lock_cfg = lock_cfg_action | (lock_cfg_mask<<10);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_LOCKCFG, tagacc_lock_cfg);
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CLOCK);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        tagacc_lock_cfg = lock_cfg_action | (lock_cfg_config<<8) | (lock_cfg_mask<<16);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_LOCKCFG, tagacc_lock_cfg);
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KLOCK);
    }
#endif
#ifdef SUPPORT_6B
    else if(profile_protocol == PROFILE_PROT_6B)
    {
        hstInvCfg.fld.inv_algo  = 1;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_LOCKCFG, lock_address);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BLOCK);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_tag_lock
** 函数功能: 标签灭活指令
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   STATUS
*********************************************************************************************************/
uint8_t handle_tag_kill(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    if(data_len<5)
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_KILLPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6CKILL);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29KKILL);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

#ifdef SUPPORT_6B
/*********************************************************************************************************
** 函数名称: handle_tag_querylock
** 函数功能: 获取标签锁定状态
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_tag_querylock(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    uint32_t lock_address = acc_data[1];
    hstInvCfg_t hstInvCfg = {0};

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 1;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_LOCKCFG, lock_address);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_6BQUERYLOCK);

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}
#endif


/*********************************************************************************************************
** 函数名称: handle_tag_transmission
** 函数功能: 标签数据透传
** 输入参数: mode: [输入/出]
**			 trans_data: [输入]
**			 trans_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_tag_transmission(uint8_t mode, uint8_t *trans_data, uint16_t trans_len)
{
    uint32_t profile_protocol;

    if(mode == 0)	//数据发送，不接收
    {
        hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);

        hostcmd_macops->rftc.api.CarrierWave_On(hostcmd_macops,RFTC_CWON_FLAG_LOCKPLL);

        if (profile_protocol == PROFILE_PROT_6C) {
            hostcmd_macops->rftc.rfcomm.TxPreamble();
            hostcmd_macops->rftc.rfcomm.TxBuffer(trans_len, trans_data, 0);
        }
        else if (profile_protocol == PROFILE_PROT_GB) {
            hostcmd_macops->rftc.rfcomm29k.TxPreamble();
            hostcmd_macops->rftc.rfcomm29k.TxBuffer(trans_len, trans_data, 0);
        }
        hostcmd_macops->rftc.api.CarrierWave_Off(hostcmd_macops);
    }
    else		//数据发送并接收应答（目前不支持）
    {

    }

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_temptag_readvalue
** 函数功能: 读标签温度传感器数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_temptag_readvalue(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    if( data_len<3 || acc_data[1]!=0 )
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGMEASOPT,(uint32_t)acc_data[2]);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_MEAS);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_fmtag_ledcrl
** 函数功能: 控制LED
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_fmtag_ledcrl(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = 0x20;
    uint16_t tagacc_ptr = 0;
    uint16_t tagacc_cnt = 1;
    uint32_t tagacc_accword = le32p_to_cpu(&acc_data[1]);

    uint32_t led_time = le16p_to_cpu(&acc_data[7]);
    uint8_t led_ctrl = acc_data[6];

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    if(led_ctrl)
    {
        led_time = led_time|(1<<19);
    }
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, led_time);

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);
    if(profile_protocol == PROFILE_PROT_6C)	//G
    {
        hstInvCfg.fld.inv_algo  = 0;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_LEDCTRL);
    }
#ifdef SUPPORT_29K
    else if(profile_protocol == PROFILE_PROT_GB)	//G
    {
        hstInvCfg.fld.inv_algo  = 2;
        hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_29K_LEDCTRL);
    }
#endif
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_fmtag_rtctemp
** 函数功能: 测温标签定时测温
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_fmtag_rtctemp(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = 0;
    uint16_t tagacc_ptr = 0;
    uint16_t tagacc_cnt = 0;
    uint32_t tagacc_accword = 0;

    uint8_t opt_mode = acc_data[2];

    uint32_t vdet_step_cfg0 = le16p_to_cpu(&acc_data[3]);
    uint32_t vdet_delay_start_cfg = le16p_to_cpu(&acc_data[5]);

    uint32_t min_limit0 = le16p_to_cpu(&acc_data[7]);
    uint32_t max_limit0 = le16p_to_cpu(&acc_data[9]);

    uint32_t  rtc_cnt_limit = le16p_to_cpu(&acc_data[11]);
    uint32_t  stop_key = le32p_to_cpu(&acc_data[15]);

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    if (acc_data[1] != 0)
        return ERR_FM_CMD_ERR;

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C) //EPC
    {
        if (opt_mode == 0) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_START_TLOGGER);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_0, (vdet_delay_start_cfg << 16) | vdet_step_cfg0);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_1, (max_limit0 << 16) | min_limit0);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, rtc_cnt_limit);
        } else if (opt_mode == 1) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_STOP_TLOGGER);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_3, stop_key);
        }
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_fmtag_readmem
** 函数功能: 测温标签读取数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_fmtag_readmem(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = 0;
    uint16_t tagacc_ptr = 0;
    uint16_t tagacc_cnt = 0;
    uint32_t tagacc_accword = 0;

    uint8_t opt_mode = acc_data[2];

    uint32_t addr = le32p_to_cpu(&acc_data[3]);

    uint32_t len = acc_data[7];

    uint32_t  auth_key = le32p_to_cpu(&acc_data[8]);
    uint32_t key_type = acc_data[12] & 0x7;

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    if (acc_data[1] != 0)
        return ERR_FM_CMD_ERR;

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C) //EPC
    {
        if (opt_mode == 0) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_READMEM);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, key_type << 16);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_3, auth_key);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, addr);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, len);
        } else if (opt_mode == 1) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_REDREG);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, addr);
        }
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}


/*********************************************************************************************************
** 函数名称: handle_fmtag_writemem
** 函数功能: 测温标签写入数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_fmtag_writemem(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    uint16_t tagacc_bank = 0;
    uint16_t tagacc_ptr = 0;
    uint16_t tagacc_cnt = 0;
    uint32_t tagacc_accword = 0;

    uint8_t opt_mode = acc_data[2];

    uint32_t addr = le32p_to_cpu(&acc_data[3]);

    uint32_t len = acc_data[7];

    uint32_t  data = le32p_to_cpu(&acc_data[8]);
    uint32_t  auth_key = le32p_to_cpu(&acc_data[12]);
    uint32_t key_type = acc_data[16] & 0x7;

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    if (acc_data[1] != 0)
        return ERR_FM_CMD_ERR;

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_DESC_CFG, 6<<1);	//retry=6
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, tagacc_bank);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, tagacc_ptr);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, tagacc_cnt);
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_ACCPWD, tagacc_accword);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C) //EPC
    {
        if (opt_mode == 0) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_WRITEMEM);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, key_type << 16);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_3, auth_key);

            hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, addr);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, len);
            hostcmd_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0, data);
        } else if (opt_mode == 1) {
            hostcmd_macops->hostif.loc_wr_reg(HST_CMD, CMD_18K6C_LOADREGS);
        }
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_temptag_wakeup
** 函数功能: 读标签温度传感器数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_temptag_wakeup(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    if( data_len<3 || acc_data[1]!=0)
    {
        return ERR_FM_CMD_ERR;
    }
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, acc_data[2]);

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_WAKEUP);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_temptag_deepsleep
** 函数功能: 读标签温度传感器数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_temptag_deepsleep(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    if( data_len<3 || acc_data[1]!=0)
    {
        return ERR_FM_CMD_ERR;
    }
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, acc_data[2]);

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_DEEPSLEEP);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_temptag_initregfile
** 函数功能: 读标签温度传感器数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_temptag_initregfile(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    if( data_len<3 || acc_data[1]!=0)
    {
        return ERR_FM_CMD_ERR;
    }
    hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_2, acc_data[2]);

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_LOADREGS);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}

/*********************************************************************************************************
** 函数名称: handle_temptag_statecheck
** 函数功能: 读标签温度传感器数据
** 输入参数: acc_data: [输入]
**			 data_len: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_temptag_statecheck(uint8_t *acc_data, uint16_t data_len)
{
    uint32_t profile_protocol;
    hstInvCfg_t hstInvCfg = {0};

    if( data_len<3 || acc_data[1]!=0)
    {
        return ERR_FM_CMD_ERR;
    }
    uint32_t  data = le24p_to_cpu(&acc_data[2]);

    hostcmd_macops->hostif.loc_wr_reg(HST_TAGTLOGOPT_3, data);

    hostcmd_macops->hostif.llif.clrABORT();
    hostcmd_macops->hostif.llif.clrCANCEL();

    hstInvCfg.fld.read_bank = 0;
    hstInvCfg.fld.inv_algo  = 0;
    hstInvCfg.fld.match_rep = 1;
    hstInvCfg.fld.auto_sel  = 1;
    hstInvCfg.fld.disable_inv = 0;
    hstInvCfg.fld.get_tid = 0;
    hostcmd_macops->hostif.loc_wr_reg(HST_INV_CFG, hstInvCfg.raw);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
    tag_query_config(profile_protocol);

    if(profile_protocol == PROFILE_PROT_6C)	//EPC
    {
        hostcmd_macops->hostif.loc_wr_reg(HST_CMD,CMD_18K6C_STATECHECK);
    }
    else
    {
        return ERR_FM_CMD_ERR;
    }

    hostcmd_macops->csm.state = MACSTATE_EXEC;

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;
    tagSeqNo = 0;

    return FM_OK;
}
#if defined SUPPORT_29K && GB_SECCOMM

/*********************************************************************************************************
** 函数名称: handle_se_reset
** 函数功能: SE模块上电复位
** 输入参数: mode: [输入]
**			 resp_data: [输出]
**			 resp_len: [输出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_se_reset(uint8_t mode, uint8_t* resp_data, uint16_t* resp_len)
{
    return SE_Reset(mode, resp_data, resp_len);
}


/*********************************************************************************************************
** 函数名称: handle_se_disactive
** 函数功能: SE模块断电
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_se_disactive(void)
{
    return SE_DisActive();
}


/*********************************************************************************************************
** 函数名称: handle_se_apdu
** 函数功能: SE模块APDU命令，处理交互数据，该指令需要处理协议
** 输入参数: send_data: [输入]
**			 send_len: [输入]
**			 resp_data: [输出]
**			 resp_len: [输出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_se_apdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len)
{
    return SE_Apdu(send_data,send_len,resp_data,resp_len);
}


/*********************************************************************************************************
** 函数名称: handle_se_tpdu
** 函数功能:
** 输入参数: send_data: [输入]
**			 send_len: [输入]
**			 resp_data: [输出]
**			 resp_len: [输出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
uint8_t handle_se_tpdu(uint8_t* send_data, uint32_t send_len, uint8_t* resp_data, uint16_t* resp_len)
{
    return SE_Tpdu(send_data,send_len,resp_data,resp_len);
}


#endif



