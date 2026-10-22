/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_cmd.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-05-06
* Description:
*******************************************************************************/

#include <mac.h>
#include "uart.h"
#include "usbd_cdc_vcp.h"

#define RIP_DIS_JFM     (1<<0)
#define RIP_DIS_GX      (1<<1)
#define RIP_DIS_CH      (1<<2)
#define RIP_DIS_IPJ     (1<<3)
#define RIP_DIS_7383    (1<<4)


/* local copy of mac operations pointer */
struct macops* hostcmd_macops;

HostCmd_Data_Def	HostCmdData;

uint8_t tagPacket[256];		//标签包数据
uint16_t tagLen;			//标签包长度
uint16_t tagSeqNo;			//标签包序号
uint8_t tagType;			//标签类型


extern uint8_t prot2_tagdata_zone;		//读指令的数据域tag
extern uint16_t prot2_tagresp_mid;		//高半字节为resp_act标志，后半字节为应答mid

uint8_t hostcmd_tagflag_query;		//盘点的标志位
uint8_t hostcmd_hstcmd_exec;		//hst_mcd执行标识
uint8_t hostcmd_hstcmd_write;		//hst_mcd写命令标志

uint32_t hostcmd_runtime_sec;	//计时程序上电时间，单位1s

static uint32_t hostcmd_idle_count;


extern int hostuart_rx(unsigned char* buff, unsigned int* bufflen);
extern int hostuart_tx(unsigned char* buff, unsigned int* bufflen);
extern int hostusb_rx(unsigned char* buff, unsigned int* bufflen);
extern int hostusb_tx(unsigned char* buff, unsigned int* bufflen);


void hostcmd_resp(uint8_t *data, uint32_t len);

void hostcmd_recv_process(void);
void hostcmd_resp_process(void);
void hostcmd_reset_process(void);

void hostcmd_idle_recount(void);
void hostcmd_event_idlecount(void);
void hostcmd_intomode_normal(void);
uint8_t handle_tag_query(uint8_t inv_tid);
/*********************************************************************************************************
** 函数名称: hostcmd_init
** 函数功能:
** 输入参数: themacops: [输入/出]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
int hostcmd_init(struct macops* themacops)
{
    /* setup this modules copy of macops pointer*/
    hostcmd_macops = themacops;

    hostcmd_prot_clr();
    hostcmd_recv_clr();
    hostcmd_resp_clr();

    AppCmd1_Data_Init();

    hostcmd_runtime_sec = 0;
    hostcmd_idle_count = 0;

    return HOSTIF_IO_OK;
}



/*********************************************************************************************************
** 函数名称: hostcmd_prot_clr
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_prot_clr(void)
{
    HostCmdData.interface = CMD_CH_HOSTUART;
    HostCmdData.prot_num = 0;
    HostCmdData.reset_flag = 0;
    HostCmdData.tx_disable = 0;
}


/*********************************************************************************************************
** 函数名称: hostcmd_recv_clr
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_recv_clr(void)
{
    HostCmdData.recv_flag = 0;
    HostCmdData.recv_length = 0;
    ClrLongBuf(HostCmdData.recv_buf,sizeof(HostCmdData.recv_buf));
}

/*********************************************************************************************************
** 函数名称: hostcmd_resp_clr
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_resp_clr(void)
{
    HostCmdData.resp_flag = 0;
    HostCmdData.resp_length = 0;
    ClrLongBuf(HostCmdData.resp_buf,sizeof(HostCmdData.resp_buf));
}

/*********************************************************************************************************
** 函数名称: hostcmd_datarecv
** 函数功能: 解析命令数据
** 输入参数: dch: [输入] (UART/USB)
**			 idata: [输入]
**			 datalen: [输入]
** 输出参数: 无
** 返回值:   RX_DATA_COMPLETE		0
			 RX_DATA_INCOMPLETE		1
			 RX_DATA_ERROR			-1
*********************************************************************************************************/
int16_t hostcmd_datarecv(uint8_t interface, uint8_t *idata, uint16_t datalen)
{
    uint8_t Head  = idata[0];

    HostCmdData.interface = interface;
    HostCmdData.tx_disable = 0;

    switch (Head)
    {
    case FM_DLE:
        hostcmd_resp((u8*)"\x10", 1);
        return RX_DATA_COMPLETE;

    case FM_STX:
        return AppCmd1_DataCheck(idata,datalen);



    default:
        return RX_DATA_ERROR;
    }
}

/*********************************************************************************************************
** 函数名称: hostcmd_ctrl_inpacket
** 函数功能: 功能帧组帧
** 输入参数: packet_type: [输入]
**			 status: [输入]
**			 data: [输入]补充数据域，可是时起始帧和结束帧的信息
**			 datalen: [输入]
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_ctrl_inpacket(uint8_t packet_type, uint8_t status, uint8_t *data, uint16_t datalen)
{
    if(HostCmdData.prot_num==CMD_PROT_1)
    {
        AppCmd1_Ctrl_InPacket(packet_type, status, data, datalen);
    }

    hostcmd_resp_process();
}

/*********************************************************************************************************
** 函数名称: hostcmd_tagsend
** 函数功能: 标签数据组帧
** 输入参数: RFID_PACKET_18K6C_INVENTORY *tagInvPacket,
**			 uint16_t PacketLength,
**			 uint16_t PayloadLength
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_tag_inpacket(RFID_PACKET_18K6C_INVENTORY *tagInvPacket, uint16_t PacketLength, uint16_t PayloadLength)
{
    uint32_t profile_protocol;

    uint8_t tagPacket_invdata[256];
    uint16_t invdataLen = PayloadLength;

    memcpy(tagPacket_invdata, tagInvPacket->inv_data, invdataLen);

    hostcmd_macops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);

    ClrLongBuf(tagPacket,sizeof(tagPacket));
    tagLen = 0;

    if(HostCmdData.prot_num==CMD_PROT_1)
    {
        AppCmd1_Tag_InPacket(tagInvPacket,PacketLength,PayloadLength);
    }

    hostcmd_resp_process();
}


/*********************************************************************************************************
** 函数名称: hostcmd_tagacc_inpacket
** 函数功能: 读写访问操作应答包组帧
** 输入参数: RFID_PACKET_18K6C_TAG_ACCESS tagAccPacket
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_tagacc_inpacket(RFID_PACKET_18K6C_TAG_ACCESS *tagAccPacket, uint16_t PacketLength, uint8_t *tagRdData, uint16_t tagRdLength)
{
    if(HostCmdData.prot_num==CMD_PROT_1)
    {
        AppCmd1_TagAcc_InPacket(tagAccPacket, PacketLength, tagRdData, tagRdLength);
    }

    hostcmd_resp_process();
}

/*********************************************************************************************************
** 函数名称: hostcmd_resp
** 函数功能: 命令相应
** 输入参数: uint8_t *data, uint16_t len
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_proc(uint8_t *data, uint16_t len)
{
    if(HostCmdData.prot_num==CMD_PROT_1)
    {
        AppCmd1_Proc(data,len);
    }

}

/*********************************************************************************************************
** 函数名称: hostcmd_data_rx
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_data_rx(void)
{
    uint32_t templength = 0;

    if( host_interface_type==HOST_UART || host_interface_type==HOST_AUTO )
    {
        hostuart_rx(NULL,&templength);
    }

    if( host_interface_type==HOST_USB || host_interface_type==HOST_AUTO )
    {
        hostusb_rx(NULL,&templength);
    }
}

/*********************************************************************************************************
** 函数名称: hostcmd_data_tx
** 函数功能:
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_data_tx(uint8_t *data, uint32_t len)
{
    hostcmd_macops->hostif.llif.tx(data, &len);
}


/*********************************************************************************************************
** 函数名称: hostcmd_resp
** 函数功能: 命令相应
** 输入参数: uint8_t *data, uint16_t len
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_resp(uint8_t *data, uint32_t len)
{
    /* always call hostif_macops->hostif.pre_cmdresp_tx_task() (if valid)
       prior to trying to TX to usb */
    if(hostcmd_macops->hostif.pre_cmdresp_tx_task != 0x00000000)
    {
        hostcmd_macops->hostif.pre_cmdresp_tx_task();
    }

    hostcmd_data_tx(data, len);
}


/*********************************************************************************************************
** 函数名称: hostcmd_idle_recount
** 函数功能: 重置空闲计数
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_idle_recount(void)
{
    hostcmd_idle_count = 3;	//3*1s
}


/*********************************************************************************************************
** 函数名称: hostcmd_intomode_normal
** 函数功能: 进入normal状态
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_intomode_normal(void)
{
    uint32_t reg_tval = 0;

    hostcmd_macops->hostif.loc_rd_reg(HST_PWRMGMT_STATUS, &reg_tval);
    if(reg_tval==HST_PWRMGMT_MODE_LOWPOWER_STANDBY)
    {
        hostcmd_macops->cpu.delay_us(2000);
        printf("HST_PWRMGMT_MODE_NORMAL\r\n");
        hostcmd_macops->csm.setPwrMgmtMode(HST_PWRMGMT_MODE_NORMAL);
    }
}

/*********************************************************************************************************
** 函数名称: hostcmd_intomode_normal
** 函数功能: 进入standby状态
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_intomode_stanby(void)
{
    uint32_t reg_tval = 0;
    hostcmd_macops->hostif.loc_rd_reg(HST_PWRMGMT_STATUS, &reg_tval);
    if(reg_tval==HST_PWRMGMT_MODE_NORMAL && protsched_state.state == PROTSCHED_STATE_IDLE && hostcmd_macops->rftc.api.carrierWaveIsOn == 0)
    {
        if(hostcmd_macops->csm.auto_low_power_config & 1)
        {
            printf("HST_PWRMGMT_MODE_LOWPOWER_STANDBY\r\n");
            hostcmd_macops->csm.setPwrMgmtMode(HST_PWRMGMT_MODE_LOWPOWER_STANDBY);
        }
    }
}

/*********************************************************************************************************
** 函数名称: hostcmd_recv_process
** 函数功能: 指令数据处理
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_recv_process(void)
{
    //处理指令接收
    if (HostCmdData.recv_flag)
    {
        hostcmd_proc(HostCmdData.recv_buf,HostCmdData.recv_length);
        hostcmd_recv_clr();
    }
}


/*********************************************************************************************************
** 函数名称: hostcmd_resp_process
** 函数功能: 应答响应处理
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_resp_process(void)
{
    //处理指令应答
    if ((HostCmdData.resp_flag)&&(!HostCmdData.tx_disable))
    {
        hostcmd_resp(HostCmdData.resp_buf,HostCmdData.resp_length);
        hostcmd_resp_clr();

        hostcmd_idle_recount();
    }
}

/*********************************************************************************************************
** 函数名称: hostcmd_reset_process
** 函数功能: 复位操作处理
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_reset_process(void)
{
    if (HostCmdData.reset_flag)
    {
        hostcmd_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);
        //感觉没必要调用系统接口
//    NVIC_SystemReset();
        while(1);
    }
}

void hostcmd_event_tagquery(void)
{
    handle_tag_query(0);
}

/*********************************************************************************************************
** 函数名称: hostcmd_event_tick
** 函数功能: 处理心跳任务,1s心跳
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_event_tick(void)
{
    if (hostcmd_antparm_ram.Heartbeat)
    {
        // 发送心跳包
        hostcmd_ctrl_inpacket(PACKET_TYPE_HEART,FM_OK,NULL,0);
    }

    hostcmd_runtime_sec++;	//上电计时
    if(run_mode_cfg)
    {
        if(hostcmd_runtime_sec >= 10)
        {
            handle_tag_query(0); 	// 添加通讯处理任务
            run_mode_cfg = 0;
        }
    }
    if(hostcmd_idle_count>0)
        hostcmd_idle_count--;
    timer_task_add(hostcmd_event_tick, TASK_TIMER_1S, TASK_TYPE_MAIN);	// 添加定时任务
}


/*********************************************************************************************************
** 函数名称: hostcmd_idle_process
** 函数功能: 处理空闲状态调整
** 输入参数: recv_flag
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_idle_process(int32_t recv_flag)
{
    if (recv_flag>0)	//串口收到数据，调整模式
    {
        if(!hostcmd_idle_count)
        {
            hostcmd_intomode_normal();
        }
        hostcmd_idle_recount();	//3s计时
    }

    if(hostcmd_idle_count==0)
    {
        //计时结束,进入低功耗
        hostcmd_intomode_stanby();
    }
}


/*********************************************************************************************************
** 函数名称: hostcmd_event_process
** 函数功能: 命令处理
** 输入参数: None
** 输出参数: 无
** 返回值:   无
*********************************************************************************************************/
void hostcmd_event_process(void)
{
    if(hostcmd_macops->csm.auto_low_power_config == 0)
    {
        hostcmd_intomode_normal();
    }
    hostcmd_data_rx();

    hostcmd_recv_process();
    hostcmd_resp_process();
    hostcmd_reset_process();

    timer_task_add(hostcmd_event_process, TASK_TIMER_START, TASK_TYPE_MAIN); // 添加定时任务
}


