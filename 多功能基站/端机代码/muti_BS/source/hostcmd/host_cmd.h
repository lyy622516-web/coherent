/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_cmd.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-05-06
* Description:
*******************************************************************************/


#ifndef __HOST_CMD_H_
#define __HOST_CMD_H_

#include "function.h"
#include "rfid_packets.h"

#define TX_BUFFER_LENGTH    800
#define RX_BUFFER_LENGTH    800

#define RX_DATA_COMPLETE		0
#define RX_DATA_INCOMPLETE		-1
#define RX_DATA_ERROR			-2

#define CMD_CH_HOSTUART			0
#define CMD_CH_HOSTUSB			1

#define BUF_LENTH		RX_BUFFER_LENGTH


#define PACKET_TYPE_DATA		0x00
#define PACKET_TYPE_BEGIN		0x10
#define PACKET_TYPE_TAG			0x20
#define PACKET_TYPE_END			0x30
#define PACKET_TYPE_HEART		0x40
#define PACKET_TYPE_ERROR		0x50


#define PROFILE_PROT_6C  		0
#define PROFILE_PROT_GB  		1
#define PROFILE_PROT_6B  		3
#define PROFILE_PROT_GJB  		2

/****************fmsh 协议 start****************************************/
#define HW_STX					0x48			//华为上位机下发起始命令


#define CMD_PROT_1				1

#define FM_STX					0x02			//串口开始符
#define FM_ETX					0x03			//串口结束符
#define FM_DLE					0x10			//此处用作握手
#define FM_CMD_VER				0x00			//此处用作握手

//指令层状态以及错误码（部门规约定义错误码）
#define FM_OK					0X00		//正常状态

#define FM_CMD_ERR				0X10		//VER错误
#define FM_CMD_NOT				0X11		//VER不支持
#define FM_LEN_ERR				0X12		//LEN错误
#define FM_BCC_ERR				0X13		//BCC错误
#define FM_CLA_ERR				0X14		//CLA错误
#define FM_INS_ERR				0X15		//INS错误
#define FM_P_ERR				0X16		//P错误

#define FM_DEVDEFINE_FAIL		0X40		//设备自定义错误

#define ERR_FM_CMD_ERR			0x1C	//命令错误

#define ERR_FM_ERASEFLASH		0x20	//擦除flash失败
#define ERR_FM_WRITEFLASH 		0x21	//写flash失败
#define FM_UPDATE_CHK_ERR		0x22	//程序更新校验失败
#define FM_JUMP_FAIL			0x23	//程序跳转失败
#define FM_OEM_INIT_FAIL		0x24	//恢复出厂设置失败

#define FM_REG_NO				0x31	//寄存器不支持
#define FM_REG_ERR				0x32	//寄存器读写失败
#define FM_PARAM_SET_ERR		0x33	//天线参数设置失败
#define FM_PARAM_GET_ERR		0x34	//天线参数读取失败
#define FM_TAG_ERR				0x35	//盘存标签失败

extern uint8_t hostcmd_tagflag_query;		//盘点的标志位
extern uint8_t hostcmd_hstcmd_exec;			//hst_mcd执行标识
extern uint8_t hostcmd_hstcmd_write;		//hst_mcd写命令标志

extern const uint8_t DeviceRunMode;		//0-APP;1-Boot
extern const uint8_t DeviceType[2];		//设备类型
extern const uint8_t DeviceVersion[3];	//设备版本
extern char DeviceInfo[]; 				//设备描述
extern const char DeviceManuInfo[];		//厂商信息


void AppCmd1_Data_Init(void);
int16_t AppCmd1_DataCheck(uint8_t *idata, uint16_t datalen);
int16_t HW_AppCmd1_DataCheck(uint8_t *idata, uint16_t datalen);
void AppCmd1_Resp_InPacket(uint8_t status, uint8_t *data, uint16_t datalen);
void AppCmd1_Ctrl_InPacket(uint8_t packet_type, uint8_t status, uint8_t *data, uint16_t datalen);
void AppCmd1_Tag_InPacket(RFID_PACKET_18K6C_INVENTORY *tagInvPacket, uint16_t PacketLength, uint16_t PayloadLength);
void AppCmd1_TagAcc_InPacket(RFID_PACKET_18K6C_TAG_ACCESS *tagAccPacket, uint16_t PacketLength, uint8_t *tagRdData, uint16_t tagRdLength);
void AppCmd1_Proc(uint8_t *data, uint16_t len);

/****************fmsh 协议 end****************************************/










typedef union {
    uint32_t raw;
    struct {
        uint32_t  inv_algo: 6,
                  match_rep : 8,
                  auto_sel : 1,
                  disable_inv	: 1,
                  get_tid	: 1,
                  read_bank :	1,
                  reserved_31_18 : 14;
    } fld;
} hstInvCfg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t  reserved_3_0  : 4,
                  query_target  : 1,
                  query_session : 2,
                  query_sel     : 2,
                  reserved_31_9 : 22;
    } fld;
} hstQueryCfg_t;


typedef struct
{
    uint8_t interface;
    uint8_t prot_num;

    uint8_t reset_flag;
    uint8_t tx_disable;

    uint8_t recv_flag;
    uint16_t recv_length;
    uint8_t recv_buf[RX_BUFFER_LENGTH];

    uint8_t resp_flag;
    uint16_t resp_length;
    uint8_t resp_buf[TX_BUFFER_LENGTH];
} HostCmd_Data_Def;

typedef struct
{
    uint8_t		hw_recv_buf[RX_BUFFER_LENGTH];
	uint8_t		rev_receiver_ID;
	uint8_t		helper_ID_num;
	uint16_t	rev_crc;
	_Bool		is_Q_fix;		
	_Bool		is_sjc_fix;
	uint8_t		session;
	uint8_t		Q_start;
	uint8_t		Q_max;
	uint8_t		Q_min;
	uint8_t		hw_profile;
	uint8_t		tx_power;
	uint8_t		helper_ant_num;
	uint16_t	helper_para[20];//表示最多与20个helper组网
	uint16_t	helper_ID[20];	//表示要组网第i个helper的ID
	uint8_t		ant_ID[20];		//表示第i个helper的工作的天线ID
	uint8_t		ant_pwr[20];	//表示第i个helper的发射功率
	uint8_t		receiver_ant;	//表示receiver的天线选择
	uint8_t		freq_sel;		//表示选择定频还是跳频
	_Bool		inv_flag;		//1表示开始盘存，0表示停止盘存
	
} HW_Recv_Buffer;


extern HostCmd_Data_Def	HostCmdData;
extern HW_Recv_Buffer HW_Host_Parameter;
extern uint32_t hostcmd_runtime_sec;	//计时程序上电时间，单位1s


void hostcmd_prot_clr(void);
void hostcmd_recv_clr(void);
void hostcmd_resp_clr(void);

int hostcmd_init(struct macops* themacops);
int16_t hostcmd_datarecv(uint8_t dch, uint8_t *idata, uint16_t datalen);

void hostcmd_ctrl_inpacket(uint8_t packet_type, uint8_t status, uint8_t *data, uint16_t datalen);
void hostcmd_tag_inpacket(RFID_PACKET_18K6C_INVENTORY *tagInvPacket, uint16_t PacketLength, uint16_t PayloadLength);
void hostcmd_tagacc_inpacket(RFID_PACKET_18K6C_TAG_ACCESS *tagAccPacket, uint16_t PacketLength, uint8_t *tagRdData, uint16_t tagRdLength);

void hostcmd_event_tick(void);
void hostcmd_idle_process(int32_t recv_flag);
void hostcmd_event_process(void);
void hostcmd_idle_recount(void);


#endif





