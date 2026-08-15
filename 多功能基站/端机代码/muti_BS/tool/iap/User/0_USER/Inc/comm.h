/**
************************************* Copyright ****************************** 
* (C) Copyright 2020,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : comm.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2020-03-17         
* Description:    
*******************************************************************************/


#ifndef __COMM_H_
#define __COMM_H_


#include "function.h"

/*********************************************************************************************************
 宏定义和全局函数
*********************************************************************************************************/

#define BUF_LENTH				2500		//缓存区长度


#define STX		0x02			//串口开始符
#define ETX		0x03			//串口结束符
#define DLE		0x10			//此处用作握手
#define ACK		0x06			//xmodem ACK
#define ACK_C	0x43			//xmodem update ACK
#define ADD		0x11			//此处用作查询蓝牙地址
#define DIS		0x12			//断开蓝牙连接
#define BCTC  	0x31			//测试指令“101099xx”
#define CSWD  	0x46			//测试指令“FM399 close SWD!”

#define STX		0x02
#define ETX		0x03
#define DLE		0x10	
	
#define REPORT_ID			0x01		//RID
#define PROTOCOL_VER		0x01		//协议版本号
#define CMD_VER				0x01		//指令层版本号

#define SLOT_CTL			0x00	//非接
#define SLOT_CT_SAM			0x01	//接触小卡SAM
#define SLOT_CT_ID1			0x02	//接触大卡ID1
#define SLOT_CT_SIM			0x03	//接触小卡SIM
#define SLOT_TOKEN			0x04	//单程票非接通道
#define SLOT_BLE			0x11	//蓝牙通道
#define SLOT_EVENT			0x12	//事件通道

typedef enum
{
	COMM_NO = 0,			//无连接
	COMM_ING,				//正在通讯中
	COMM_USB,				//USB
	COMM_UART,				//uart
	COMM_VCP,				//虚拟串口
//	COMM_BLE,				//蓝牙
}eConnSta;


//初始化缓存数组,所有内容清零
//#define ClrLongBuf(buf) 		memset(buf, 0x00, sizeof(buf));

//设备状态宏定义
#define DEV_STA_INI      	0X00		//设备自检状态
#define DEV_STA_ERR			0X01		//设备异常状态	
#define DEV_STA_IDLE	    0X02		//设备空闲状态
#define DEV_STA_WORK	    0X03		//设备工作状态

//POLLING 配置
#define POLLING_OFF		0			
#define POLLING_RF		0x01		//触发RFID扫描
#define POLLING_QR		0x02		//触发二维码扫描
#define POLLING_ALL		(POLLING_RF|POLLING_QR)		//触发所有模块的扫描


//HID传输层状态以及错误码
#define COMM_OK				0X00		//正常状态
#define COMM_CMD_PROC		0X01		//指令处理状态
#define COMM_TO_RESET		0X02		//传输层需复位
#define COMM_SEND_AGAIN		0X03		//需要重发帧
#define COMM_SEND_ACK		0X04		//需要发送ACK
#define COMM_SEND_NAK		0X05		//需要发送NAK
#define COMM_SEND_NEXT		0X06		//需要发送下一链接帧

#define COMM_ERR_SEQ		0X10		//SEQ字节错误
#define COMM_ERR_CTRL		0X11		//CTRL字节错误
#define COMM_ERR_LEN		0X12		//帧长度错误
#define COMM_ERR_OVERFLOW	0X13		//帧溢出
#define COMM_ERR_CMD   		0X14		//指令帧错误
#define COMM_ERR_RID   		0X15		//reportID错误
#define COMM_ERR_COMM   		0X16		//通讯被占用

//传输层CTRL字节宏定义
#define TRAN_CTRL_CHAIN		0x80		//链接帧标示
//#define TRAN_CTRL_DATA	0x40		//数据帧标示
#define TRAN_CTRL_DATA		0x00		//数据帧标示---老8301不支持该位判断
#define TRAN_CTRL_NAK		0x20		//NAK帧标示
#define TRAN_CTRL_ACK		0x00		//ACK帧标示

#define TRAN_CTRL_RESP_MASK			0x07		//数据帧标示
#define TRAN_CTRL_RESP_OK			0x00		//通讯正常
#define TRAN_CTRL_RESP_RIDERR		0x01		//report id err
#define TRAN_CTRL_RESP_FRAMEERR		0x02		//帧长度错误
#define TRAN_CTRL_RESP_BUFFERR		0x03		//数据缓冲区溢出
#define TRAN_CTRL_RESP_OVERTIME		0x04		//超时错误
#define TRAN_CTRL_RESP_FORMATERR	0x05		//帧格式错误
#define TRAN_CTRL_RESP_INAVAIL			0x06		//通讯被占用


//NAK机制的EC值
#define COMM_EC_DEFAULT			0x00		//其它error code
#define COMM_EC_OVERFLOW		0x01		//传输层接收数据缓存溢出
#define COMM_EC_TRANSFER		0xFF		//传输层异常

//指令层状态以及错误码（部门规约定义错误码）
#define FM_OK					0X00		//正常状态

#define FM_CMD_ERR				0X10		//VER错误
#define FM_CMD_NOT				0X11		//VER不支持
#define FM_LEN_ERR				0X12		//LEN错误
#define FM_BCC_ERR				0X13		//BCC错误
#define FM_CLA_ERR				0X14		//CLA错误
#define FM_INS_ERR				0X15		//INS错误
#define FM_P_ERR				0X16		//P错误

#define FM_SC_ERR				0X20		//安全控制字错误
#define FM_SP_ERR				0X21		//安全参数错误
#define FM_CHK_ERR				0X22		//校验数据错误

#define FM_PIPE_ERR				0X30		//无法找到通道

#define FM_DEVDEFINE_FAIL		0X40		//设备自定义错误

#define ERR_FM_NOCARD			0x01			//卡无响应
//#define ERR_FM_CRC_ERR		0x02			//从卡中接收到了错误的CRC校验
#define ERR_FM_OVERFLOW			0x03			//值溢出
#define ERR_FM_AUTH_FAIL		0x04			//M1卡Auth失败
//#define ERR_FM_PARITY_ERR		0x05			//从卡中接收到了错误的奇偶校验位
#define ERR_FM_CODE_ERR			0x06			//通信错误
#define ERR_FM_OVERTIME			0x07			//超时
#define ERR_FM_SERNR_ERR		0x08			//在防冲突时读到了错误的串行码
#define ERR_FM_SELECT_ERR		0x09			//SELECT错误
#define ERR_FM_NOTAUTH_FAIL		0x0A			//M1卡未进行Auth，导致的后续操作失败
#define ERR_FM_BITCNT_ERR		0x0B			//从卡片接收到的位数错误
#define ERR_FM_BYTECNT_ERR		0x0C			//从卡片接收到的字节数错误
#define ERR_FM_REST_ERR			0x0D			//restore错误
#define ERR_FM_TRANS_ERR		0x0E			//transfer错误
#define ERR_FM_WRITE_ERR		0x0F			//write错误
#define ERR_FM_INCR_ERR			0x10			//increment错误
#define ERR_FM_DECR_ERR			0x11			//decrement错误
#define ERR_FM_READ_ERR			0x12			//read错误
#define ERR_FM_LOADKEY_ERR		0x13			//loadkey错误
#define ERR_FM_FRAMING_ERR		0x14			//FM17帧错误
#define ERR_FM_REQ_ERR			0x15			//寻卡失败
#define ERR_FM_ANTISEL_ERR		0x16			//防冲突选卡失败
#define ERR_FM_RATS_ERR			0x17			//RATS失败
#define ERR_FM_INTIVAL_ERR		0x18			//高级初始化指令错误
#define ERR_FM_READVAL_ERR		0x19			//高级读块值函数错误，包括读取数据不符合协议
#define ERR_FM_DESELECT_ERR		0x1A			//Type B DeseleCardType命令错误
#define ERR_FM_BADPROTOCOL		0x1B			//应答不符合协议
#define ERR_FM_CMD_ERR			0x1C			//命令错误
#define ERR_FM_HW_ERR 			0x1D			//硬件错误
#define ERR_FM_INFO 			0x1E			//取设备信息信息错
#define ERR_FM_ERRREG 			0x1F			//17错误寄存器报错
#define ERR_FM_ERASEFLASH 		0x20			//擦除flash失败
#define ERR_FM_WRITEFLASH 		0x21			//写flash失败
#define ERR_FM_ATTRIB_ERR		0x22			//Attrib失败
#define ERR_FM_PPS_ERR			0x23			//PPS失败
#define FM_PRO_TIMERON			0x24			//防插拔时间到
#define ERR_FM_CRC_FAIL			0x25			//固件更新CRC校验失败

#define ERR_FM_CONFIG			0x30			//二维码模块配置失败




//部分通信标识字节参数的宏定义
//#define COMM_USB				0			//USB通信接口
//#define COMM_UART				1			//UART通信接口
//#define COMM_BLE				2			//蓝牙通信接口

#define FRAME_R					0			//接收帧
#define FRAME_S					1			//发送帧
#define MESSAGE_R				2			//接收报文
#define MESSAGE_S				3			//发送报文

#define SEND_LENTH		(BUF_LENTH+7)		//发送缓存区长度
#define RECV_LENTH		(BUF_LENTH+7)		//接收缓存区长度
#define FRAME_LENTH				64			//设备传输帧大小
#define INF_LENTH				60			//帧信息域长度
#define FRAME_NUM	RECV_LENTH/INF_LENTH+1		//传输层数据缓存大小倍数



//通讯帧格式定位
#define _RID				sbuf[0]
#define	_COMMSEQ			sbuf[1]
#define _CTRL				sbuf[2]
#define _LEN				sbuf[3]
#define	_INF(p)				sbuf[4+p]

//接受的指令格式	(stx seq len0 len1 cla ins pid p data bcc etx)
#define R_STX				rbuf[0]
#define R_CMDSEQ			rbuf[1]
#define R_VER				rbuf[2]
#define R_LEN0				rbuf[3]
#define R_LEN1				rbuf[4]
#define R_CMD_LEN			( ( (u16)R_LEN1 )<<8 | R_LEN0)
#define R_DATA_LEN			(R_CMD_LEN-4)
#define R_CLA				rbuf[5]
#define R_INS				rbuf[6]
#define R_PID				rbuf[7]
#define R_P					rbuf[8]
#define R_DATA(p)			rbuf[9+p]
#define R_BCC				rbuf[5+R_CMD_LEN]
#define R_ETX				rbuf[6+R_CMD_LEN]

//发送指令格式定位	(stx seq len0 len1 cla ins pid sta data bcc etx)
#define S_STX				sbuf[0]
#define S_CMDSEQ			sbuf[1]
#define S_VER				sbuf[2]
#define S_LEN0				sbuf[3]
#define S_LEN1				sbuf[4]
#define S_CLA				sbuf[5]
#define S_INS				sbuf[6]
#define S_PID				sbuf[7]
#define S_STA				sbuf[8]
#define S_DATA(p)			sbuf[9+p]
#define S_BCC				sbuf[5+datalen]
#define S_ETX				sbuf[6+datalen]

//指令类型
#define	CLA_DEV				0x00		//读卡器操作指令
#define	CLA_IAP				0x00		//读卡器IAP操作指令
#define	INS_READCRC			0xAA		//获取应用程序CRC
#define	INS_LEDCTRL			0x31		//LED灯圈控制命令
#define	INS_BEEP			0x91		//蜂鸣器操作命令
#define	INS_DSPDATA			0x35		//显示操作命令
#define	INS_GETINFO			0x4F		//获取应用程序版本信息
#define	INS_TYPESEL			0x71		//卡类型选择
#define	INS_RESETRF			0x4E		//对RF芯片复位一段时间，单位ms
#define	INS_JUMPIAP			0x0B		//执行该命令后，程序进入到IAP程序部分，IAP开始时，擦除FLASH中APP程序有效标志
#define	INS_CLOSERF			0x40		//该命令执行后，RF芯片一直处于复位状态，即非接触端无场
#define	INS_FUNCSETUP		0x01		//该指令可以配置FM8303的相关功能以及参数。（新增）
#define	INS_RESET			0x0C		//读卡器重新进入自寻卡模式，所有配置参数复位。（新增）

#define	INS_ERASEFLASH		0x07		//擦除flash
#define	INS_ERASEFLASHPAGE	0x08		//按page擦除flash
#define	INS_WRITEFLASH		0x09		//写flash
#define	INS_IAPFINISH		0x0A		//iap结束
#define INS_JUMPAPP			0x0B		//跳转到APP

#define CLA_RF				0x01		//非接触卡操作指令
#define INS_REQUESTA		0x41		//TypeA卡寻卡
#define INS_ANTICOLL		0x42		//防冲突指令
#define INS_SELECT			0x43		//选卡
#define INS_LOADKEY			0x4C		//M1加载密钥。
#define INS_AUTHENTICATION	0x44		//M1认证
#define INS_HALTA			0x45		//将操作后的卡片置于halt模式，透传指令，支持TypeA卡		
#define INS_HALTB			0x50		//将操作后的卡片置于halt模式，透传指令，支持TypeB卡
#define INS_READ			0x46		//M1读块操作
#define INS_WRITE			0x47		//M1写块/页操作
#define INS_INITVAL			0x56		//M1初始化钱包。
#define INS_INCREMENT		0x48		//增值操作
#define INS_DECREMENT		0x49		//减值操作
#define INS_RESTORE			0x4A		//对钱包进行恢复操作，读出数据，指令执行结果存放在卡内的寄存器中。
#define INS_TRANSFER		0x4B		//此操作只能在执行increment、decrement和restore操作后才可以直接调用。
#define INS_READVAL			0x58		//读值操作
#define INS_RATS			0x74		//复位应答
#define INS_PPS				0x75		//PPS
#define INS_BLOCK			0x6F		//半双工块传输命令，该指令为透传指令，不处理协议
#define INS_CLAPDU			0x79		//应用数据传输命令，该指令处理14443-4协议，包括PCB、CID、WTX、链接帧的等协议处理
#define INS_REQUESTB		0x63		//TypeB卡片寻卡
#define INS_ATTRIB			0x64		//TypeB卡片选卡操作
#define INS_ISO15693		0xA0		//iso15693透传指令
#define INS_ULTRALIGHT		0xA3		//Ultralight卡片通用命令，该指令也可以作为14443-3 TypeA的透传指令，可透传包括寻卡，防冲突指令。

#define CLA_CT				0x02		//接触卡操作指令
#define INS_WARMRESET		0xA7		//接触式卡片热复位
#define INS_COLDRESET		0xA6		//接触式卡片冷复位（仅支持大卡槽）		
#define INS_DSIACTIVE		0xB4		//卡片断电（仅支持大卡槽）
#define INS_CTPPS			0xB5		//PPS协议交互
#define INS_CTAPDU			0xB6		//接触式Apdu命令，该指令处理ISO7816过程字节，包括非扩展模式Case1~4的处理
#define INS_CTTPDU			0xBE		//接触卡TPDU命令，只处理0x60过程字节，其它数据皆为透传交互
#define INS_SETBPS			0xB8		//设置接触卡初始波特率，该指令必须在冷热复位前使用，针对卡片初始波特率不为9600bps的情况。（修改）
#define INS_CTCLKCTRL		0xA8		//大卡槽clk控制指令，只对大卡槽有效，建议只在测试环境下使用，
#define INS_SETTIME			0xA9		//设置接触卡时间间隔，以etu为设置单位，
#define INS_SETCTFREQ		0xAA		//设置接触卡的频率，1M~8M可调，上电默认3.57M，只支持大卡槽（新增）
#define INS_SETCTVOLT		0xAB		//设置接触卡VCC电压，1.8V、3V、5V可选，上电默认3V（新增）

#define	CLA_SE					0x03		//安全算法指令
#define	INS_LOAD_KEY			0x10		//LoadKey
#define	INS_LOAD_HASH			0x11		//LoadHashValue
#define	INS_SM3_HASH			0x12		//SM3 HASH计算
#define	INS_SM2_VERIFY_MEM		0x13		//SM2验签（预存数据计算）
#define	INS_SM2_VERIFY_DATA		0x15		//SM2验签（直接数据计算）
#define	INS_SM2_PUBKEY_UNZIP	0x14		//SM2公钥解压缩
#define	INS_SAVE_KEY			0x16		//密钥写入FLASH
#define INS_BCA_ENCDEC			0x17		//BCA加解密运算
#define INS_HASH_CALC			0x18		//HASH运算
#define INS_ECC_CALC			0x19		//ECC运算
#define INS_ECC_KEYPAIR_GEN		0x20		//生成ECC密钥对
#define	INS_RSA_INIT			0x21		//RSA初始化
#define	INS_LOAD_RSA_KEY		0x22		//导入RSA密钥参数
#define	INS_RSA_KEYPAIR_GEN		0x23		//生成RSA密钥对
#define	INS_RSA_CALC			0x24		//RSA运算
#define	INS_MAC_CALC			0x25		//MAC运算
#define	INS_GET_RND				0x26		//取随机数

#define CLA_HL					0x0E		//高级指令
#define INS_FIELDON				0x76		//FieldOn命令用于封装执行TypeSel、RequestA、Anticoll和SeleCardType指令。
#define INS_HL_DECREMENT		0x30		//操作过程相当于执行下列低级函数操作
#define INS_HL_INCREMENT		0x31		//操作过程相当于执行下列低级函数操作
#define INS_HL_WRITE			0x32		//操作过程相当于执行下列低级函数操作
#define INS_HL_READ				0x33		//操作过程相当于执行下列低级函数操作
#define INS_HL_INITIVAL			0x34		//操作过程相当于执行下列低级函数操作
#define INS_HL_READVAL			0x3E		//操作过程相当于执行下列低级函数操作
#define INS_HL_READ_TOKEN		0x57		//验证密钥读Token卡
#define INS_HL_WRITE_TOKEN		0x59		//验证密钥写Token卡
#define INS_HL_READNOAUTH_TOKEN	0x3A		//无验证密钥读Token卡（即读无密钥的块数据） 

#define CLA_QR					0x04		//二维码模块指令
#define INS_DECODE_SET			0x20		//码制配置
#define INS_LENGTH_OUT			0x21		//输出码长度字节配置
#define INS_CON_INTVAL			0x22		//连续模式下扫码间隔时间
#define INS_BARCODE_CTRL		0x23		//一维码码制控制
#define INS_VOICE_CTRL			0x24		//语音播放控制

#define INS_CONFIG_CH			0x01		//QR码配置开关
#define INS_OUTPUT_CH			0x02		//输出通道
#define INS_BACKLIGHT_LV		0x03		//背光亮度
#define INS_BEEP_VOL			0x04		//蜂鸣器音量
#define INS_BEEP_CTRL			0x05		//蜂鸣器控制
#define INS_MODE_SET			0x06		//识别模式
#define INS_QR_INVERSE			0x07		//反色识别
#define INS_TIMEOUT_SET			0x08		//超时设置
#define INS_LEDOFF_TIMER		0x09		//LED关闭时间设置
#define INS_INFO_OUTPUT			0x0A		//开机信息输出
#define INS_PRE_SUFFIX			0x0B		//前后缀设置

#define INS_START_SCAN			0x11		//开启扫描指令
#define INS_CONFIG_OPER			0x12		//配置信息操作

#define	CLA_TEST				0x0F		//测试指令
#define	INS_READREG				0x70		//读FMXX芯片寄存器值
#define	INS_WRITEREG			0x78		//写FMXX芯片寄存器值
#define	INS_READTIME			0x5B		//读上一条指令的交互时间，读卡器处理命令开始到卡片返回结束的时间。
#define	INS_PROHABITPULL		0x51		//防拔指令。时间单位为10us
#define	INS_GETATR				0x52		//取当前卡片的ATR数据
#define INS_SETCAM				0x60		//设置二维码
#define INS_CAMPRO				0x11		//二维码模块透传指令

#define	CLA_OTHER					0x0D		//非RFID指令
#define INS_STARTPOLLING			0x01		//命令描述
#define INS_CLOSEPOLLING			0x02		//停止轮询
#define INS_BLEOPEN					0x03		//建立蓝牙连接
#define INS_BLECLOSE				0x04		//关闭蓝牙连接
#define INS_BLEREAD					0x05		//蓝牙读取应用数据
#define INS_BLEWRITE				0x06		//蓝牙写入应用数据
#define INS_BLEOPERATION			0x07		//蓝牙信息传输指令
#define INS_BLESETUUID				0x08		//设置蓝牙UUID
#define INS_FIRMWAREUPDATE			0x09		//固件更新启动和停止
#define INS_RECEIVEFIRMWAREUPDATE	0x0A		//固件更新数据接收
#define INS_ERASEFIRMWARE			0x0B		//清除固件内所有内容
#define INS_GETFIRMWAREVERSION		0x0C		//获得固件版本号
#define INS_RESETFIRMWARE			0x0D		//复位固件
#define INS_GETPOLLDATA				0x0E		//获取二维码扫描和RFID卡片寻卡状态

#define CLA_QRMOD 				0xB0	//二维码模块指令高字节
#define INS_QRMOD_RST 			0x00	//二维码模块指令低字节-复位
#define INS_QRMOD_SET 			0x01	//二维码模块指令低字节-设置
#define INS_QRMOD_GET 			0x02	//二维码模块指令低字节-读码
#define INS_QRMOD_VER 			0x03	//二维码模块指令低字节-查询版本号
#define INS_QRMOD_PAR 			0x04	//二维码模块指令低字节-查询设备参数
#define INS_QRMOD_UPD 			0x05	//二维码模块指令低字节-开始firmware更新
#define INS_QRMOD_TRS 			0xFF	//透传指令（自定义非模块协议）


//全局变量声明
extern const char D_VER[];	//V1.00
extern const char D_ID[];	//设备ID
extern u8 D_UID[4];


extern u8 g_hSendFrameBuf[FRAME_LENTH];		//应答帧缓存

extern u32 g_nRemainLenth;						//剩余待发送字节数

extern u8 *g_point;								//指针

extern u8 g_hSendDataBuf[SEND_LENTH + 7];	//发送报文缓存
extern u8 g_hSendDataLen;					//发送报文长度

extern u8 g_nLastSEQ;				//上一帧序号
extern u8 g_nCommSEQ;						//当前帧序号-通讯层
extern u8 g_nCmdSEQ;							//当前帧序号_指令层

extern u8 g_bFlagLink;				//标识下一帧是否链接帧
extern u8 g_nRecvFrameCount;		//接受链接帧接受计数帧

extern u8 g_nWTXM;					//上位机发送的WTXM，默认50

extern u8 g_bConnStatus;		//数据通讯状态

extern u8 CmdBuf[BUF_LENTH];
extern u16 CmdLen;

extern u8 RespBuf[BUF_LENTH];
extern u16 RespLen;


extern u8 cmd_data_in;
extern u8 resp_data_out;
extern u8 rst_flag_in;



//函数申明
void ResetVari(void);
u8 UsbRecvProcess(u8 *ibuf, u32 ilen);
u8 RecvFrameProcess(u8 *sbuf,u8 slen);
u8 FrameToMessage(u8 chain,u8 *sbuf,u8 slen);
void UsbSendProcess(u8 *sbuf, u16 slen);
void UsbSendFrame(void);
void SendACK(void);
void SendNAK(u8 error);
void CmdProc(u8 *rbuf,u16 rlen);
void CmdResp(u8 *rbuf,u16 rlen);



#endif

