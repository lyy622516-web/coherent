/************************************************************
 Shanghai Fudan MicroeleCardTyperonics Group Company Limited

 file name:comm.c

 version:v0.10

 projeCardType:FM8413
*************************************************************/

#include <string.h>

#include "function.h"
#include "delay.h"
#include "comm.h"

#include "uart.h"
#include "board.h"
#include "flash.h"

#if APP_MODE
#include "antiplug.h"
#include "card_ctrl.h"
#include "contactless.h"
#include "contact.h"
#include "tda8035.h"
#endif

#include "usbd_customhid_core.h"
#include "usbd_cdc_vcp.h"

extern USB_OTG_CORE_HANDLE           USB_OTG_dev;


/*********************************************************************************************************
全局变量声明
前缀说明：整形（g_n），16进制（g_h），比特（g_b），结构体（g_s）
*********************************************************************************************************/
//设备信息相关
#define	ADDR_UID0	0x3FFF1940		//
#define	ADDR_UID1	0x3FFF1944		//
#define	ADDR_UID2	0x3FFF1948		//

const uint8_t DeviceRunMode	= 1;				//0-APP;1-Boot
const uint8_t DeviceType[2] = {0x84,0x18};		//设备类型
const uint8_t DeviceVersion[3] = {1,2,2};		//设备版本
char DeviceInfo[]="FM8418E-BOOT-V1.22"; 		//设备描述

u8 CmdBuf[BUF_LENTH]= {0};
u16 CmdLen=0;

u8 RespBuf[BUF_LENTH]= {0};
u16 RespLen=0;

u8 cmd_data_in = OFF;			//命令数据是否存在
u8 resp_data_out = OFF;			//命令数据需要响应
u8 rst_flag_in = OFF;			//复位标志

//设备信息相关
u8 g_hSendFrameBuf[FRAME_LENTH];	//应答帧缓存

u8 g_hSendDataBuf[SEND_LENTH + 7];	//发送报文缓存
u8 g_hSendDataLen;					//发送报文长度

u8 *g_point;							//指针

u8 g_nLastSEQ;						//上一帧序号
u8 g_nCommSEQ;						//当前帧序号-通讯层
u8 g_nCmdSEQ;							//当前帧序号_指令层
u32 g_nRemainLenth = 0;				//剩余待发送字节数

u8 g_nWTXM = 50;						//上位机发送的WTXM，默认50
u8 g_bFlagLink = OFF;					//标识下一帧是否有链接
u8 g_nRecvFrameCount;				//接受链接帧接受计数帧

u8 g_bConnStatus	= COMM_NO;		//数据通讯状态

u16 g_nCmdTime = 0;						//指令执行时间
u16 g_nLastCmdTime = 0;				//上一条指令执行时间
u8 g_bCmdTimeFlag = OFF;			//指令计时标志



/*********************************************************************************************************
** 函数名称:	ResetVari
** 函数功能:	复位系统参数变量
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void ResetVari(void)
{
    g_bFlagLink = OFF;							//链接帧标识关闭
    g_nRemainLenth = 0;
    g_nRecvFrameCount = 0;						//接收链接帧技术清0

    ClrLongBuf(g_hSendFrameBuf,sizeof(g_hSendFrameBuf));			//清空缓存数组内容
}


/*********************************************************************************************************
** 输入参数:    UsbRecvProcess
** 函数功能:    USB口数据接受处理函数: 处理传输层协议
** 输入参数:    无
** 输出参数:    无
** 返回值:     处理结果
*********************************************************************************************************/
u8 UsbRecvProcess(u8 *ibuf, u32 ilen)
{
    unsigned char status = FM_OK;				//临时状态参数变量

    status = RecvFrameProcess(ibuf,ilen);			//接受帧处理——解帧

    //该状态进行帧的处理
    switch(status)
    {
    case COMM_SEND_NEXT:
        //UsbSendProcess(g_point, g_nRemainLenth);
        break;

    case COMM_SEND_ACK:
        SendACK();							//ACK应答帧发送
        break;

    case COMM_ERR_RID:
    case COMM_ERR_OVERFLOW:
    case COMM_ERR_CTRL:
    case COMM_ERR_LEN:
    case COMM_ERR_CMD:
    case COMM_ERR_COMM:
        SendNAK(status);	//NAK帧发送
        ResetVari();
        break;

    default:
        break;
    }

    return status;
}



/*********************************************************************************************************
** 函数名称:	RecvFrameProcess
** 函数功能:	处理接受帧，仅处理USB协议帧
** 输入参数:    u8 *sbuf,u8 slen
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
u8 RecvFrameProcess(u8 *sbuf,u8 slen)
{
//	u8 lenth;
    if(_RID != REPORT_ID)	return COMM_ERR_RID;

    g_nCommSEQ = _COMMSEQ;			//存储当前帧序号

    //序列号满足要求，则处理CTRL字节
    //if((_CTRL & TRAN_CTRL_DATA)==TRAN_CTRL_DATA)		//判断为是否为数据帧
    if(( (_CTRL & 0x7F) == 0x00)&&(_LEN>0))		//配合dll错误做此判断
    {
        if(_LEN > INF_LENTH)			//INF长度不能超过60字节
        {
            return COMM_ERR_LEN;							//信息域长度错误
        }

        g_bConnStatus = COMM_USB;
        return FrameToMessage(_CTRL,&_INF(0),_LEN);
    }
    else if(_CTRL == TRAN_CTRL_ACK)		//判断是否为ack
    {
        if(g_bFlagLink == ON)				//只有下帧有链接帧时才接受ACK，否则为错
        {
            return COMM_SEND_NEXT;
        }
        else
        {
            return COMM_ERR_CTRL;
        }
    }
    else
    {
        return COMM_ERR_CTRL;
    }
}


/*********************************************************************************************************
** 函数名称:FrameToMessage
** 函数功能:	帧数据存入请求报文结构
** 输入参数:    chain
** 输出参数:    无
** 返回值:      处理状态值
*********************************************************************************************************/
u8 FrameToMessage(u8 chain,u8 *sbuf,u8 slen)
{
    if(g_bFlagLink == OFF)
    {
        ClrLongBuf(CmdBuf,sizeof(CmdBuf));
        CmdLen = 0;
    }

    memcpy(&CmdBuf[CmdLen],sbuf,slen);
    CmdLen += slen;

    if(chain & TRAN_CTRL_CHAIN)		//有链接
    {
        g_bFlagLink = ON;

        return COMM_SEND_ACK;				//发送ACK 流程
    }
    else
    {
        g_bFlagLink = OFF;

        if((CmdBuf[0]==STX)&&(CmdBuf[CmdLen-1]==ETX))
        {
            return COMM_CMD_PROC;				//进入指令处理状态
        }
        else
        {
            return COMM_ERR_CMD;
        }
    }
}


/*********************************************************************************************************
** 函数名称:	UsbSendProcess
** 函数功能:	Usb发送处理函数
** 输入参数:   sbuf :待发送帧缓存
** 				slen:待发送帧缓存长度
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UsbSendProcess(u8 *rbuf, u16 rlen)
{
    u8 sbuf[FRAME_LENTH] = {0};
    g_nRemainLenth = rlen;
    g_point = rbuf;

    while(g_nRemainLenth>0)
    {
        ClrLongBuf(sbuf,sizeof(sbuf));

        _RID = REPORT_ID;					//ReportID
        _COMMSEQ = g_nCommSEQ;

        if(g_nRemainLenth <= INF_LENTH)					//发送应答报文不大于INF域最大长度，直接发送
        {
            _LEN = g_nRemainLenth;		//信息域长度为待发送长度

            memset(&_INF(0),0x00,INF_LENTH);	//清空帧INF域
            memcpy(&_INF(0),g_point,g_nRemainLenth);

            _CTRL = TRAN_CTRL_DATA;			//该帧链接帧，则该帧为尾帧

            g_nRemainLenth = 0;

            memcpy(g_hSendFrameBuf,sbuf,FRAME_LENTH);	//接收信息域内容
            UsbSendFrame();
        }
        else													//发送应答报文大于INF域最大长度，需要拆帧
        {
            _LEN	= INF_LENTH;				//信息域长度为待发送长度INF域最大长度

            memset(&_INF(0),0x00,INF_LENTH);	//清空帧INF域
            memcpy(&_INF(0),g_point,INF_LENTH);
            g_nRemainLenth -= INF_LENTH;		//待发送报文长度减INF_LENTH
            g_point += INF_LENTH;

            _CTRL = TRAN_CTRL_CHAIN | TRAN_CTRL_DATA;	//该帧链接帧

            memcpy(g_hSendFrameBuf,sbuf,FRAME_LENTH);	//接收信息域内容
            UsbSendFrame();
            DelayMs(2);	//增加延时保证后续帧发送不出问题
        }

        g_nCommSEQ++;		//序号
    }
}


/*********************************************************************************************************
** 函数名称:UsbSendFrame
** 函数功能:	发送帧处理
** 输入参数:    sta
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void UsbSendFrame(void)
{
    USBD_CUSTOM_HID_SendReport(&USB_OTG_dev, g_hSendFrameBuf, FRAME_LENTH);
}


/*********************************************************************************************************
** 函数名称:	SendACK
** 函数功能:	发送ACK响应帧
** 输入参数:    无
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void SendACK(void)
{
    u8 sbuf[FRAME_LENTH]= {0};

    _RID = REPORT_ID;						//ReportID
    _COMMSEQ = g_nCommSEQ;			//序号
    _CTRL = TRAN_CTRL_ACK;				//控制字节
    _LEN = 0x00;							//信息域长度

    memcpy(g_hSendFrameBuf,sbuf,FRAME_LENTH);	//其它字节padding"0x00"

    UsbSendFrame();									//发送ACK帧
}

/*********************************************************************************************************
** 函数名称:	SendNAK
** 函数功能:	发送NAK帧
** 输入参数:    seq:NAK序列号
** 				error:NAK错误类型
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void SendNAK(u8 error)
{
    u8 CardTyperl_status=0x00;
    ClrLongBuf(g_hSendFrameBuf,sizeof(g_hSendFrameBuf));

    g_hSendFrameBuf[0] =  REPORT_ID;			//ReportID
    g_hSendFrameBuf[1] =  g_nCommSEQ;				//序号

    switch(error)
    {
    case COMM_ERR_RID:
        CardTyperl_status = TRAN_CTRL_RESP_RIDERR;		//控制字节
        break;

    case COMM_ERR_OVERFLOW:
        CardTyperl_status = TRAN_CTRL_RESP_BUFFERR;		//控制字节
        break;

    case COMM_ERR_LEN:
        CardTyperl_status = TRAN_CTRL_RESP_FRAMEERR;		//控制字节
        break;

    case COMM_ERR_CTRL:
    case COMM_ERR_CMD:
        CardTyperl_status = TRAN_CTRL_RESP_FORMATERR;		//控制字节
        break;

    case COMM_ERR_COMM:
        CardTyperl_status = TRAN_CTRL_RESP_INAVAIL;		//控制字节
        break;

    default:
        break;
    }

    g_hSendFrameBuf[2] =  TRAN_CTRL_NAK|CardTyperl_status;
    UsbSendFrame();						//发送NAK帧
}


/*********************************************************************************************************
** 函数名称:	GetUID
** 函数功能:	取设备UID,(12字节,96bit)
** 输入参数:  无
** 输出参数:  rbuf输出字节
** 返回值:    UID字节长度，理论为12
*********************************************************************************************************/
u8 GetUID(u8* rbuf)
{
    u32 id0 = *(__I u32 *)(ADDR_UID0);
    u32 id1 = *(__I u32 *)(ADDR_UID1);
    u32 id2 = *(__I u32 *)(ADDR_UID2);

    cpu_to_le32p(&rbuf[0],id0);
    cpu_to_le32p(&rbuf[4],id1);
    cpu_to_le32p(&rbuf[8],id2);

    return 12;
}


/*********************************************************************************************************
** 函数名称:	GetInfo
** 函数功能:	取机具信息
** 输入参数:    pram：标签，sbuf:输出参数，datalen：输出长度
** 输出参数:    无
** 返回值:      处理结果
*********************************************************************************************************/
u8 GetInfo(u8 info_tag, u8 *info_data, u16 *info_len)
{
    uint8_t info[100]= {0};
    uint8_t tag[4] = {0x00,0x20,0x21,0x22};		//标签索引
    uint8_t tag_lenth[4] = {1,2,3,strlen(DeviceInfo)};			//标签内容
    uint8_t *tag_value_p[4] = {(uint8_t*)&DeviceRunMode,(uint8_t*)&DeviceType,(uint8_t*)&DeviceVersion,(uint8_t*)&DeviceInfo}; 	//标签值

    uint16_t tlen=0;
    uint16_t i=0;

    for(uint8_t j=0; j<4; j++)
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


#if IAP_MODE
/*********************************************************************************************************
** 函数名称:	CmdProc
** 函数功能:	IAP指令处理函数
** 输入参数:    无
** 输出参数:    sBuf
** 返回值:      指令处理长度
*********************************************************************************************************/
void CmdProc(u8 *rbuf,u16 rlen)
{
    u8 sbuf[BUF_LENTH] = {0};
    u16 datalen = 0;//数据域长度变量
    u16 slen = 0;
    u8 ret = 0;
    u16 crc = 0;

    if(R_VER != CMD_VER)			//判断版本号是否正确
    {
        S_STA = FM_CMD_ERR;			//VER错误
    }
    else if(R_CMD_LEN !=  (rlen-7) )			//判断报文长度是否正确
    {
        S_STA = FM_LEN_ERR;			//LEN错误(rlen-stx-seq-ver-len*2-bcc-etx)
    }
    else if(CalcBCC(&R_CMDSEQ,(rlen-3))!=R_BCC)
    {
        S_STA = FM_BCC_ERR;			//BCC错误		(rlen-stx-bcc-etx)
    }
    else
    {
        switch(R_CLA)
        {
        case CLA_IAP:
            switch(R_INS)
            {
            case INS_JUMPAPP:		//执行该命令后，程序进入到APP程序部分
                JumpToAPP();
                rst_flag_in = ON;
                S_STA = FM_OK;
                break;

            case INS_GETINFO:	//获取应用程序版本信息
                S_STA = GetInfo(R_DATA(0),&S_DATA(0),&datalen);
                break;

            case INS_READCRC:				//获取应用程序CRC
                S_DATA(0) = 0x00;
                S_DATA(1) = 0x02;
                cpu_to_le16p(&S_DATA(2),CalculateIapCrc());

                S_STA = FM_OK;
                datalen = 4;
                break;

            case INS_ERASEFLASH:				//擦除flash
                ret = EraseFlashAPP();

                if(ret != FM_OK)
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ret;
                }
                break;

            case INS_ERASEFLASHPAGE:		//按page擦除flash
                if((R_DATA(0)>=32)&&(R_DATA(0)<250))
                {
                    ret = EraseFlashSector(R_DATA(0));

                    if(ret != FM_OK)
                    {
                        S_STA = FM_DEVDEFINE_FAIL;
                        S_DATA(0) = ret;
                    }
                }
                break;

            case INS_WRITEFLASH:						//写flash
                memcpy(sbuf,&R_DATA(0),R_DATA_LEN);

                sbuf[0] = 0x00;		//st版本地址0x0800 0000;399版本为0x0000 0000
                sbuf[1]+= 0x01;		//增加app偏移量 0x10000
                ret = WriteFlash(sbuf,&sbuf[4],&sbuf[6]);

                ClrLongBuf(sbuf,sizeof(sbuf));	//sbuf此处临时用作缓存,用完释放sbuf
                slen = 0;

                if(ret != FM_OK)
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ret;
                }
                break;

            case INS_IAPFINISH:						//iap结束
                if(R_DATA_LEN == 6)	//带校验长度
                {
                    u32 chk_len =  be32p_to_cpu(&R_DATA(2));
                    crc = ComputeCrc(0xffff,(u8 *)PROGRAM_APP_BASE,chk_len);
                }
                else if(R_DATA_LEN == 2)	//默认长度
                {
                    crc = ComputeCrc(0xffff,(u8 *)PROGRAM_APP_BASE,PROGRAM_APP_LENGTH);
                }
                else
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ERR_FM_CMD_ERR;
                    break;
                }

                if(le16p_to_cpu(&R_DATA(0)) != crc)
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ERR_FM_CRC_FAIL;
                }
                else
                {
                    JumpToAPP();
                    rst_flag_in = ON;
                    S_STA = FM_OK;
                }
                break;

            default:
                S_STA = FM_INS_ERR;	//INS错误
                break;
            }
            break;

        case CLA_OTHER:		//测试指令
            switch(R_INS)
            {
            case INS_FIRMWAREUPDATE:				//固件更新启动和停止
                if(R_DATA(0) == 0xFF)		//停止固件更新
                {
                    JumpToAPP();
                    rst_flag_in = ON;
                    S_STA = FM_OK;
                    break;
                }
                else
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ERR_FM_CMD_ERR;
                }
                break;

            case INS_RECEIVEFIRMWAREUPDATE:	//固件更新数据接收
                ret = WriteFlash(&R_DATA(0),&R_DATA(4),&R_DATA(6));

                if(ret != FM_OK)
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ret;
                }
                break;


            case INS_ERASEFIRMWARE:					//清除固件内所有内容
                ret = EraseFlashAPP();

                if(ret != FM_OK)
                {
                    S_STA = FM_DEVDEFINE_FAIL;
                    S_DATA(0) = ret;
                }
                break;

            case INS_GETFIRMWAREVERSION:		//获得固件版本号
                S_DATA(0) = DeviceRunMode;
                S_DATA(1) = DeviceVersion[0];
                S_DATA(2) = (DeviceVersion[1]<<4) | DeviceVersion[2];
                crc = CalculateIapCrc();
                S_DATA(3) = (u8)(crc&0xff);	 //数据与
                S_DATA(4) = (u8)((crc>>8) &0xff);

                S_STA = FM_OK;
                datalen = 5;
                break;

            case INS_RESETFIRMWARE:					//复位固件
                rst_flag_in = ON;
                S_STA = FM_OK;
                break;

            default:
                break;
            }
            break;


        default:
            S_STA = FM_CLA_ERR;			//CLA错误
            break;
        }
    }

    if(S_STA == FM_DEVDEFINE_FAIL)
    {
        datalen = 1;
    }

    datalen += 4;		//cla+ins+pid+sta

    S_STX = STX;
    S_CMDSEQ = R_CMDSEQ;
    S_VER = R_VER;
    S_LEN0 = (u8)(datalen & 0x00FF);
    S_LEN1 = (u8)((datalen & 0xFF00) >> 8);
    S_CLA = R_CLA | 0x80;		//应答CLA赋值
    S_INS = R_INS;
    S_PID = R_PID;

    slen = datalen + 4;	//seq+ver+len*2
    S_BCC = CalcBCC(&S_CMDSEQ,slen);
    S_ETX = ETX;
    slen += 3;		//stx bcc etx

    RespLen = slen;
    memcpy(RespBuf,sbuf,RespLen);
    resp_data_out = ON;
}
#endif


/*********************************************************************************************************
** 函数名称:	CmdResp
** 函数功能:	响应上位机函数
** 输入参数:    u8 *rbuf,u16 rlen
** 输出参数:    无
** 返回值:      无
*********************************************************************************************************/
void CmdResp(u8 *rbuf,u16 rlen)
{
    if(g_bConnStatus == COMM_USB)
    {
        UsbSendProcess(rbuf,rlen);
    }
    else if(g_bConnStatus == COMM_UART)
    {
        UART_SendBytes(UART_APP,rbuf,rlen);
    }
    else if(g_bConnStatus == COMM_VCP)
    {
        VCP_SendBytes(rbuf,rlen);
    }
    g_bConnStatus = COMM_NO;
}




