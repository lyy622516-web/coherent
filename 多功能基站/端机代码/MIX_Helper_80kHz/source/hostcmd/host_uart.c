/**
************************************* Copyright ******************************
* (C) Copyright 2023,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : host_uart.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2023-04-27
* Description:
*******************************************************************************/

#include <mac.h>
#include <host_usb.h>
#include "delay.h"

#include "socket.h"
#include "w5500_spi.h"
#include "w5500.h"
#include "w5500_conf.h"

extern struct macops* hostcmd_macops;

    int retval = 0;
    uint32_t reg_val = 0;

extern void delay_time(uint32_t n);
static unsigned char tx_data_buffer[TX_BUFFER_LENGTH];
static unsigned int tx_data_lenth;

static unsigned int cancelstate;        // Holds the Cancel setting.
static unsigned int abortstate;         // Holds the Abort  setting.

/* low level interface functions */
static int hostuart_linkmgr(void);
static int hostuart_flush(void);
void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);

int hostuart_rx(unsigned char* buff, unsigned int* bufflen);
int hostuart_tx(unsigned char* buff, unsigned int* bufflen);

/* low level interface CANCEL related functions */
static  int hostuart_isCANCEL(void);
static void hostuart_clrCANCEL(void);
static void hostuart_setCANCEL(void);

/* low level interface ABORT related functions */
static int  hostuart_isABORT(void);
static void hostuart_clrABORT(void);
static void hostuart_setABORT(void);


/* flag to let bootloader know if uart communication has been detected */
static int host_comm_detected;

/* local copy of mac operations pointer */
static struct macops* hostuart_macops;

//========LG============
extern uint8_t power_detect_flag;		//状态字节
 
extern int re_times;

extern uint8_t auto_cfg_ok;
extern uint8_t rx_channel_high_freq_flag;
uint8_t receiver_helper_sel = 1;

uint8_t buffw5500[1024]; /*定义一个2KB的缓存*/

uint8_t W5500_init_flag = 1;
uint8_t W5500_have_data_flag;
//========LG============

/*
  hostuart_init

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
int hostuart_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    int retval = HOSTIF_IO_OK;

    /* Setup the low level interface pointers for the USART in the MACOPS structure. */
    hostuart_macops = themacops;
    hostuart_macops->hostif.llif.linkmgr    = hostuart_linkmgr;
    hostuart_macops->hostif.llif.rx         = hostuart_rx;
    hostuart_macops->hostif.llif.tx         = hostuart_tx;
    hostuart_macops->hostif.llif.flush      = hostuart_flush;
    hostuart_macops->hostif.llif.isCANCEL   = hostuart_isCANCEL;
    hostuart_macops->hostif.llif.clrCANCEL  = hostuart_clrCANCEL;
    hostuart_macops->hostif.llif.setCANCEL  = hostuart_setCANCEL;
    hostuart_macops->hostif.llif.isABORT    = hostuart_isABORT;
    hostuart_macops->hostif.llif.clrABORT   = hostuart_clrABORT;
    hostuart_macops->hostif.llif.setABORT   = hostuart_setABORT;
    hostuart_macops->hostif.llif.rxmax      = UARTRXMAX;
    hostuart_macops->hostif.llif.txmax      = UARTTXMAX;

    hostuart_lowlevel_init(hostuart_macops, baud_rate, stopbit, parity);

    return retval;
}

/*
  hostuart_flush

  Description:
  Flush all remaining tx buffers. Flush all remaining rx data to the bit bucket.

  Returns on success:
  HOSTIF_IO_OK

  Returns otherwise:
  HOSTIF_IO_CRITERR
*/
static int hostuart_flush(void)
{
    return HOSTIF_IO_OK;
}

/* low level interface CANCEL related functions */
static int hostuart_isCANCEL(void)
{
    return cancelstate;
}

static void hostuart_clrCANCEL(void)
{
    cancelstate = 0;
}

static void hostuart_setCANCEL(void)
{
    cancelstate = 1;
}

/* low level interface ABORT related functions */
static int hostuart_isABORT(void)
{
    return abortstate;
}

static void hostuart_clrABORT(void)
{
    abortstate = 0;
}

static void hostuart_setABORT(void)
{
    abortstate = 1;
}

static void InitBuffers(void)
{
    ClrLongBuf(tx_data_buffer,sizeof(tx_data_buffer));
    tx_data_lenth = 0;

    ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
    Uart_Host_ReSize = 0;
}


/*
    hostuart_lowlevel_init

    Description:
    Programs the UART registers

*/
void hostuart_lowlevel_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    hostuart_macops = themacops;

    InitBuffers();

    UART_Init(UART_HOST,baud_rate,stopbit,parity);		//初始化dma uart

    __uart_tx_dma_init(UART_HOST_TX_DMA_CH,UART_HOST_TX_DMA_CH_PRI,UART_HOST_TX_DMA_CH_TRIG);
    __uart_rx_dma_init(UART_HOST_RX_DMA_CH,UART_HOST_RX_DMA_CH_PRI,UART_HOST_RX_DMA_CH_TRIG,UART_HOST_SIZE);

    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);

    NVIC_SetPriority(UART_HOST_RX_DMA_CH_IRQ,NVIC_EncodePriority(NVIC_GetPriorityGrouping(),2,1));
    NVIC_EnableIRQ(UART_HOST_RX_DMA_CH_IRQ);
}


void do_udp()
{

    int16_t len = 0;
	
    if ((len = getSn_RX_RSR(SOCK_UDPS)) > 0) /*接收到数据*/
    {
        recvfrom(SOCK_UDPS, buffw5500, len, remote_ip, &remote_port); /*W5500接收计算机发送来的数据*/
        receiver_helper_sel  = 1;
			  W5500_have_data_flag = 1;
		}
		
		
    iinchip_csoff(); // 0x002748

    IINCHIP_SpiSendData(0x00);
    IINCHIP_SpiSendData(0x27);
    IINCHIP_SpiSendData(0x48);
}


int hostuart_rx(unsigned char* buff, unsigned int* bufflen)
{
    int32_t packet_len,buffer_len;

    buffer_len = RX_BUFFER_LENGTH - LL_DMA_GetMajorLoopCiter(UART_HOST_RX_DMA_CH);
    hostcmd_idle_process(buffer_len);

		//===========LG============
		    uint8_t  bcc_cal;
	
	
		do_udp();

	  
		if(receiver_helper_sel==1)
		{

      Uart_Host_DataBuf[0] = 0x48;
      buffer_len  = 1 ;
			W5500_init_flag = 1;
		}		
	
	
	
		if(auto_cfg_ok==1)
		{
			
//	LL_GPIO_ResetOutputPin(GPIOE,LL_GPIO_PIN_1);//拉低
	
	if(1)
	{
			
			
		if(power_detect_flag==0)
		{
			buffer_len=19;
			
//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x2D;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x02;
//    Uart_Host_DataBuf[9]=0x9F;
//    Uart_Host_DataBuf[10]=0x00;
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;
//    Uart_Host_DataBuf[13]=0x12;//power not detect is 0x12,nor 0x00	
//    Uart_Host_DataBuf[14]=0x02;
//    Uart_Host_DataBuf[15]=0x10;
//    Uart_Host_DataBuf[16]=0x01;
//    Uart_Host_DataBuf[17]=0xEB;	
//    Uart_Host_DataBuf[18]=0x03;		

    power_detect_flag=power_detect_flag+1;				
		}
		else 	if(power_detect_flag==1)
		{
			buffer_len=19;

//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x33;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x01;
//    Uart_Host_DataBuf[9]=0x00;
//    Uart_Host_DataBuf[10]=0x07;	
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;
//    Uart_Host_DataBuf[13]=0xFF;
//    Uart_Host_DataBuf[14]=0xFF;
//    Uart_Host_DataBuf[15]=0x00;
//    Uart_Host_DataBuf[16]=0x00;
//    Uart_Host_DataBuf[17]=0x6F;
//    Uart_Host_DataBuf[18]=0x03;				

    power_detect_flag=power_detect_flag+1;			
		}
		
		else 	if(power_detect_flag==2)
		{
			buffer_len=19;

//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x52;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x01;
//    Uart_Host_DataBuf[9]=0x0A;
//    Uart_Host_DataBuf[10]=0x01;	
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;
//    Uart_Host_DataBuf[13]=0x32;
//    Uart_Host_DataBuf[14]=0xF7;
//    Uart_Host_DataBuf[15]=0x0d;
//    Uart_Host_DataBuf[16]=0x00;
			
    bcc_cal=CalcBCC(&Uart_Host_DataBuf[1],16);	
			
    Uart_Host_DataBuf[17]=bcc_cal;
    Uart_Host_DataBuf[18]=0x03;				

    power_detect_flag=power_detect_flag+1;			
		}		
		else 	if(power_detect_flag==3)
		{
			buffer_len=19;

//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x54;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x01;
//    Uart_Host_DataBuf[9]=0x08;
//    Uart_Host_DataBuf[10]=0x01;	
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;
//    Uart_Host_DataBuf[13]=0x01;
//    Uart_Host_DataBuf[14]=0x01;
//    Uart_Host_DataBuf[15]=0x00;
//    Uart_Host_DataBuf[16]=0x00;
//    Uart_Host_DataBuf[17]=0x06;
//    Uart_Host_DataBuf[18]=0x03;				

    power_detect_flag=power_detect_flag+1;				
		}		
		else 	if(power_detect_flag==4)
		{
			buffer_len=19;

//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x56;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;//write reg
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x01;
//    Uart_Host_DataBuf[9]=0x00;
//    Uart_Host_DataBuf[10]=0xF0;	
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;//addr==0000F000
//    Uart_Host_DataBuf[13]=0x27;
//    Uart_Host_DataBuf[14]=0x00;
//    Uart_Host_DataBuf[15]=0x00;
//    Uart_Host_DataBuf[16]=0x00;//data=00000027,update frequency
//    Uart_Host_DataBuf[17]=0xDA;
//    Uart_Host_DataBuf[18]=0x03;				

    power_detect_flag=power_detect_flag+1;				
		}		
		
		else 	if(power_detect_flag==5)
		{
			buffer_len=19;

//    Uart_Host_DataBuf[0]=0x02;
//    Uart_Host_DataBuf[1]=0x58;
//    Uart_Host_DataBuf[2]=0x01;
//    Uart_Host_DataBuf[3]=0x0C;
//    Uart_Host_DataBuf[4]=0x00;
//    Uart_Host_DataBuf[5]=0x05;
//    Uart_Host_DataBuf[6]=0x52;
//    Uart_Host_DataBuf[7]=0x00;
//    Uart_Host_DataBuf[8]=0x01;
//    Uart_Host_DataBuf[9]=0x00;
//    Uart_Host_DataBuf[10]=0x01;	
//    Uart_Host_DataBuf[11]=0x00;
//    Uart_Host_DataBuf[12]=0x00;
//    Uart_Host_DataBuf[13]=0x06;
//    Uart_Host_DataBuf[14]=0x00;
//    Uart_Host_DataBuf[15]=0x00;
//    Uart_Host_DataBuf[16]=0x00;
//    Uart_Host_DataBuf[17]=0x04;
//    Uart_Host_DataBuf[18]=0x03;				

    power_detect_flag=power_detect_flag+1;				
		}		
		
		else 	if(power_detect_flag==6)
		{
			uint8_t i=0;
			
//    Uart_Host_DataBuf[i++]=0x02;
//    Uart_Host_DataBuf[i++]=0x59;
//    Uart_Host_DataBuf[i++]=0x01;
//    Uart_Host_DataBuf[i++]=0x0C;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x05;
//    Uart_Host_DataBuf[i++]=0x52;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x01;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0xF0;	
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x04;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;

    Uart_Host_DataBuf[3]=i-5; //length			
			
    bcc_cal=CalcBCC(&Uart_Host_DataBuf[1],i-1);	
			
    Uart_Host_DataBuf[i++]=bcc_cal;
    Uart_Host_DataBuf[i++]=0x03;				

		buffer_len=i;

    power_detect_flag=power_detect_flag+1;		
		
		}		
		else 	if(power_detect_flag==7)
		{
    uint8_t i=0;

    Uart_Host_DataBuf[i++]=0x02;
    Uart_Host_DataBuf[i++]=0x5A;
    Uart_Host_DataBuf[i++]=0x01;
    Uart_Host_DataBuf[i++]=0x1D;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x05;
    Uart_Host_DataBuf[i++]=0x57;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x01; //save mode
    Uart_Host_DataBuf[i++]=0x01;	//1byte
    Uart_Host_DataBuf[i++]=0x01; //donot save
    Uart_Host_DataBuf[i++]=0x21;//ant profile num
    Uart_Host_DataBuf[i++]=0x01;//length=1bytes
    Uart_Host_DataBuf[i++]=0x00;//HW_Host_Parameter.hw_profile;	//profile=2;
    Uart_Host_DataBuf[i++]=0x23;// set session
    Uart_Host_DataBuf[i++]=0x01;//length=4bytes
    Uart_Host_DataBuf[i++]=HW_Host_Parameter.session;		
    Uart_Host_DataBuf[i++]=0x31;//ant channel
    Uart_Host_DataBuf[i++]=0x02;//length=4bytes
    Uart_Host_DataBuf[i++]=0x01;
    Uart_Host_DataBuf[i++]=0x00;			
    Uart_Host_DataBuf[i++]=0x32;//power set
    Uart_Host_DataBuf[i++]=0x04;//length=4bytes
    Uart_Host_DataBuf[i++]=0x2C;
    Uart_Host_DataBuf[i++]=0x01;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x33;//query time
    Uart_Host_DataBuf[i++]=0x04;//length=4bytes
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x00;
    Uart_Host_DataBuf[i++]=0x00;		
			
    Uart_Host_DataBuf[3]=i-5; //length			
			
    bcc_cal=CalcBCC(&Uart_Host_DataBuf[1],i-1);	
			
    Uart_Host_DataBuf[i++]=bcc_cal;
    Uart_Host_DataBuf[i++]=0x03;				

		
    power_detect_flag=power_detect_flag+1;	

			buffer_len=i;
		}
		else 	if(power_detect_flag==8)
		{
			uint8_t i=0;

//    Uart_Host_DataBuf[i++]=0x02;
//    Uart_Host_DataBuf[i++]=0x5B;
//    Uart_Host_DataBuf[i++]=0x01;
//    Uart_Host_DataBuf[i++]=0x0A;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x05;
//    Uart_Host_DataBuf[i++]=0x5B;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x02; //RF select,3=920~925MHz
//    Uart_Host_DataBuf[i++]=0x00;	//0=fix frequency
//    Uart_Host_DataBuf[i++]=0xF8; //frequency value lowest
//    Uart_Host_DataBuf[i++]=0xDC;//
//    Uart_Host_DataBuf[i++]=0x0C;//
//    Uart_Host_DataBuf[i++]=0x00;	//

    bcc_cal=CalcBCC(&Uart_Host_DataBuf[1],i-1);	
			
    Uart_Host_DataBuf[i++]=bcc_cal;
    Uart_Host_DataBuf[i++]=0x03;				

    power_detect_flag=power_detect_flag+1;			
		
		buffer_len=i;
		
		}
		
		else 	if(power_detect_flag==9)		//{0x02,0x5F, 0x01, 0x05, 0x00, 0x05, 0x12, 0x00, 0x00, 0x00, 0x4C, 0x03};
		{
			
		uint8_t i=0;
			
//    Uart_Host_DataBuf[i++]=0x02;
//    Uart_Host_DataBuf[i++]=0x5F;
//    Uart_Host_DataBuf[i++]=0x01;
//    Uart_Host_DataBuf[i++]=0x05;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x05;
//    Uart_Host_DataBuf[i++]=0x12;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;
//    Uart_Host_DataBuf[i++]=0x00;
			
    Uart_Host_DataBuf[3]=i-5; //length			
			
    bcc_cal=CalcBCC(&Uart_Host_DataBuf[1],i-1);	
			
    Uart_Host_DataBuf[i++]=bcc_cal;
    Uart_Host_DataBuf[i++]=0x03;				

    power_detect_flag=power_detect_flag+1;	

		buffer_len=i;
		auto_cfg_ok = 0;
		
		}
		
	}
		
}
	//=============LG===================	

	
	
    if(buffer_len == 0)
    {
        *bufflen = 0;
        return HOSTIF_IO_OK;
    }

    if(!host_comm_detected)
    {
        host_comm_detected = 1;
    }

    if( HostCmdData.interface != CMD_CH_HOSTUART )
    {
        hostuart_macops->hostif.llif.tx         = hostuart_tx;
        hostuart_macops->hostif.llif.rxmax      = UARTRXMAX;
        hostuart_macops->hostif.llif.txmax      = UARTTXMAX;
    }

    *bufflen = buffer_len;
    if(buff)	//确保buff地址不为空
    {
        memcpy(buff,Uart_Host_DataBuf,buffer_len);
    }
    packet_len = hostcmd_datarecv( CMD_CH_HOSTUART, &Uart_Host_DataBuf[Uart_Host_ReSize], buffer_len);
		
	
				
		
		
    if(packet_len == RX_DATA_INCOMPLETE)
    {
        return HOSTIF_IO_OK;
    }
    else if( packet_len == RX_DATA_ERROR || packet_len == RX_DATA_COMPLETE || (Uart_Host_ReSize+packet_len) >= buffer_len )
    {
        ClrLongBuf(Uart_Host_DataBuf,sizeof(Uart_Host_DataBuf));	//清串口缓存
        Uart_Host_ReSize = 0;

        UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
        LL_UART_ClearAllFlag(DMA_UART_HOST);
    }
    else if( (Uart_Host_ReSize+packet_len) < buffer_len )
    {
        Uart_Host_ReSize += packet_len;
    }

    return HOSTIF_IO_OK;
}

int hostuart_tx(unsigned char* buff, unsigned int* bufflen)
{
    while ((LL_DMA_GetMajorLoopCiter(UART_HOST_TX_DMA_CH)>0) || (LL_UART_GetLengthTxFifo(UART_HOST)>0))
        ;	//等待发送FIFO空

    tx_data_lenth = *bufflen;
    memcpy(tx_data_buffer,buff,tx_data_lenth);
    UART_SendBytes_DMA(UART_HOST, UART_HOST_TX_DMA_CH, tx_data_buffer, tx_data_lenth, LL_DMA_IT_DISABLE);

    return HOSTIF_IO_OK;
}

/*
  hostuart_linkmgr

  Description:

  Returns on Success:
  0

  Returns on Failure:
  -1
*/
static int hostuart_linkmgr(void)
{
    // Ask the DMA engine to service any tx/rx changes.

    return HOSTIF_IO_OK;
}

/*
    hostuart_comm_detected

    Description:
    Once a setup packet has been detected the host_comm_detected flag
    will be set. This function is intended to only be called as part of the
    auto host detect feature of the bootloader.

    Returns on true:  1
    Returns on false: 0
*/
int hostuart_comm_detected(void)
{
    return host_comm_detected;
}

void UART_HOST_RX_DMA_Handler(void)
{
    LL_DMA_CLEAR_FLAG_IT(UART_HOST_RX_DMA_CH);
    LL_DMA_CLEAR_DONE(UART_HOST_RX_DMA_CH);
    UART_RecvBytes_DMA(DMA_UART_HOST,UART_HOST_RX_DMA_CH,Uart_Host_DataBuf,UART_HOST_SIZE);
}


