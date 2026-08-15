/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/
#include <mac.h>
#include <string.h>
#include <stdlib.h>

#include "socket.h"
#include "w5500_spi.h"
#include "w5500.h"
#include "w5500_conf.h"

/*
 * Algorithm state variables. These are used to maintain algorithm state across
 * a frequency hop. Current state (0,1 or 2) is maintained in ops struct.
 */

static char currentQ = 0;     /* current Q value */
static char currentT = 0;     /* current target (A or B) */
static int currentS = 0;      /* current number of slots left to check */
static int currentRetryCnt;   /* current repeat count */
static unsigned int matchRep; /* Maximum number of tags to inventory */


extern uint32_t addrbsb_eth;
extern uint16_t ptr_eth;

extern uint8_t buffw5500[1024]; /*定义一个2KB的缓存*/
extern uint8_t W5500_init_flag;
extern uint8_t receiver_helper_sel;
extern uint8_t Receiver_Help_Select;

static unsigned int dbg1;

int invFixedQ(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int,char);
int invDynamicQ(struct macops* themacops,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int ttr,char restart);
int hwhelper(struct macops* themacops,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int ttr,char restart);

extern void do_udp(void);

int (*inventoryAlgs[])(struct macops*,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int,char) =
{ invFixedQ, invDynamicQ, hwhelper };

/*
 * waitTxDone
 *
 * This routine ensures we don't ramp down CW while transmitting.
 * If the last Tx FIFO entry was Tx data, then there will be a lag after the TX FIFO is empty before Tx is complete.
 * By adding a non-Tx dummy byte to the Tx FIFO, when the Tx FIFO is empty, nothing is being transmitted.
 */
int waitTxDone(struct macops* macops)
{
#define MAX_WAIT_TX_EMPTY 10

    unsigned int timeStamp;
    unsigned short dpcfg2_txfif_val;
    xmitDummyDelay(macops);

    macops->cpu.get_lltimer(&timeStamp);
    do
    {
        /* Wait while there are entries in the TX FIFO.
         * If we've been here way too long then just proceed.
         */
        macops->FM13RDif.rd_reg(FM13RD_REG_DP_CHCFG2_TXFIF, &dpcfg2_txfif_val);
    } while (((dpcfg2_txfif_val & 0x0F) != 0) && (macops->cpu.diff_ms(timeStamp) < MAX_WAIT_TX_EMPTY));

    /* Clear ISR flag */
    macops->FM13RDif.wr_reg(FM13RD_REG_INTFLAG2, 0xFFFF);

    return 0;
}

int sched2proto_notify(struct macops* macops, unsigned int events)
{
    int status;

    if(events & PROTSCHED_EVTFLAG_PROTALGRST) {
        if(macops->proto.state == 2) {
            macops->proto.state = 0;
            status = cycleEndDiag(macops,currentQ);
            if(status < 0) return status;
            status = cycleEnd(macops);
            if(status < 0) return status;
            return INVENTORY_CYCLE_END;
        }
#ifdef SUPPORT_29K
        if(macops->proto29k.state == 2) {
            macops->proto29k.state = 0;
            status = cycleEndDiag(macops,currentQ);
            if(status < 0) return status;
            status = cycleEnd(macops);
            if(status < 0) return status;
            return INVENTORY_CYCLE_END;
        }
#endif
#ifdef SUPPORT_6B						
        if(macops->proto6b.state == 2) {
            macops->proto6b.state = 0;
            status = cycleEndDiag(macops,currentQ);
            if(status < 0) return status;
            status = cycleEnd(macops);
            if(status < 0) return status;
            return INVENTORY_CYCLE_END;
        }
#endif					
    }
    return 0;
}


/*******************************************************************************
* Fixed Q algorithm for use with inventory
*******************************************************************************/

int invFixedQ(struct macops* themacops,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int ttr,char restart)
{
    unsigned int matchRep;
    int status;
    unsigned char pcEpcCrcSerTid[68];          /* maximum size for an PC + EPC + CRC + SerTid*/
    unsigned int retry;
    unsigned char session, abFlip, tagFlag, runTillNone;
    unsigned int hstQueryCfg,hstInvCfg,parm0,parm2;
    unsigned short rn16,flags;
    short epcLength;
    unsigned short tidLength;
    unsigned int timeStamp,slots;
    //char ab[2] = {'A','B'};
    //char yn[2] = {'N','Y'};

    ttr--;    /* This will prevent us from running when carrier is off. */
    /* FYI:  This interface should be modified in the future to pass in the
     *       starting timestamp instead of getting it in the next line.
     */
    themacops->cpu.get_lltimer(&timeStamp);

    themacops->hostif.loc_wr_reg(HST_INV_SEL, 0);
    themacops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &retry);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;   /* get session number (s0 - s3) */

    themacops->proto.startQ = parm0 & 0xf;          /* Starting q value */

    currentQ = themacops->proto.startQ;

    /* get toggle flag.  If set we will flip target from A to B or B to A after all retry's have run. */
    abFlip = parm2&1;

    /* get run till no tags read flag. Causes inventory rounds to be re-run until no tags are read. */
    runTillNone = (parm2>>1)&1;

    /* get maximum number of tags to inventory */
    matchRep = (hstInvCfg>>6)&0xff;

    /* Calculate how many slots are looked at in one round. 2 raised to the q */
    slots = 1<<currentQ;

    if(restart) themacops->proto.state=0;

    switch (themacops->proto.state)
    {
    case 0:
        currentT = themacops->proto.target;
        currentS = slots;
        themacops->proto.state = 1;

    case 1:
        clrInvStats(1);           /* reset all stats to zero */
        themacops->proto.state = 2;
        currentRetryCnt=retry;
        status = cycleBegin(themacops);
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;
    }

    dbg1 = themacops->hst_dbg1;

    if(dbg1&2) {
        abFlip = abFlip;
    }

    do {
        do {
            tagFlag = 0;

            status = roundBegin(themacops);
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

            status = roundBeginDiag(themacops,0,(currentQ | currentS << 4 | currentT << 21 | (currentRetryCnt & 0xff) << 22));
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

            if(themacops->cpu.diff_ms(timeStamp) >= ttr) {
                status = roundEndDiag(themacops,currentQ);
                if(status < 0) return status;

                status = roundEnd(themacops);
                if(status < 0) return status;

                return TIME_EXPIRED;
            }

            xmitQueryCmd(themacops,currentQ,currentT,hstQueryCfg);
            incInvStat(QUERYS);
            do {
                /* check the current time.  If we have exceeded our allotment then bail */
                if(themacops->cpu.diff_ms(timeStamp) >= ttr) {
                    getRN16(themacops,&rn16,0,session);  /* wait for possible xmit to finish and rx to timout */
                    status = roundEndDiag(themacops,currentQ);
                    if(status < 0) return status;
                    status = roundEnd(themacops);
                    if(status < 0) return status;
                    return TIME_EXPIRED;
                }

                currentS--;
                if(currentS > 0)
                    flags = FLAG_RXRN16_SENDACK | FLAG_RXRN16_SENDQREP;
                else
                    flags = FLAG_RXRN16_SENDACK;

                if(dbg1 & 4)
                    flags |= FLAG_RXRN16_INVERT_RN16;
                status = getRN16(themacops,&rn16,flags,session);

                if(status != 0) {
                    incInvStat(RN16TO);
                    continue;
                }
                incInvStat(RN16RCV);

                epcLength = 512;
                tidLength = 0;
                status = getPcEpcCrcSerializedTid(themacops,pcEpcCrcSerTid,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,session,&tidLength,rn16);

                if(status == PROTCRCERR) {
                    xmitT4Delay(themacops);
                    incInvStat(EPCCRC);
                    if(currentS > 0)
                        xmitQueryRep_FS(themacops,session); /* send QueryRep with FrameSync */
                    continue;
                }

                if(status) {
                    if(currentS > 0)
                        xmitQueryRep_FS(themacops,session); /* send QueryRep with FrameSync */
                    incInvStat(EPCTO);
                    continue;
                }

                tagFlag = 1;            /* We read a tag on this round */
                /* now check for an EPC match if is is enabled */
                if(epcMatch(themacops, &pcEpcCrcSerTid[2], epcLength))
                    continue;

                /* Got a good read */
                incInvStat(TAGREADS);
                if(themacops->cpu.diff_ms(timeStamp) >= ttr-1) {
                    /* It's likely CW will get ramped down in the process
                     * of sending the EPC to the host while a 18000-6C
                     * command is also being sent. Wait for command
                     * Tx to complete before proceeding and set ttr to
                     * zero to prevent further command Tx attempts.
                     */
                    waitTxDone(themacops);
                    ttr = 0;
                }
                status = callback(themacops,pcEpcCrcSerTid,epcLength,0, tidLength);
                if(status < 0 ) {
                    themacops->proto.state = 0;
                    return status;
                }
                else if (status == TIME_EXPIRED)
                    ttr = 0;

                if(--matchRep == 0) {
                    status = roundEndDiag(themacops,currentQ);
                    if(status < 0) return status;
                    status = roundEnd(themacops);
                    if(status < 0) return status;
                    status = cycleEndDiag(themacops,currentQ);
                    if(status < 0) return status;
                    status = cycleEnd(themacops);
                    if(status < 0) return status;

                    themacops->proto.state = 0;
                    return TAG_READ_COUNT_MET;
                }

                if(currentS == 0)
                    xmitT4Delay(themacops);

            } while(currentS > 0);

            status = roundEndDiag(themacops,currentQ);
            if(status < 0) return status;
            status = roundEnd(themacops);
            if(status < 0) return status;
            clrInvStats(0);
            currentS = slots;

        } while(runTillNone & tagFlag);
    } while(currentRetryCnt-- > 0);

    /* flip the target if required and leave state at 1 for next call from scheduler. */

    themacops->proto.state = 0;

    status = cycleEndDiag(themacops,currentQ);
    if(status < 0) return status;
    status = cycleEnd(themacops);
    if(status < 0) return status;

    return CYCLE_END;
}

/*******************************************************************************
* Dynamic Q algorithm for use with inventory
*******************************************************************************/

static int runRound(struct macops* themacops,
                    char thresholdMult,unsigned char session,
                    unsigned int timeStamp,
                    unsigned int ttr,
                    int callback(struct macops*,unsigned char*,short,unsigned char,short))
{
    int status;
    unsigned short rn16,slots,flags;
    unsigned short epc_bit_length;
    unsigned short tidLength;
    unsigned char pcEpcCrcSerTid[68+32]; // TID max size set as 32 bytes
    unsigned short handle;
//    unsigned int startTickCnt;
    unsigned int hostInvCfg = 0;
    unsigned short maxRetrys;
    unsigned int wordCount,bank,ptr,tagAcc_cfg;
    unsigned char tagData[512];
    struct xmit_tag_access_s tagAccParams;

    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hostInvCfg);

    slots = 1<<currentQ;             /* max slots to check */

    do {
        slots--;

        /* check the current time.  If we have exceeded our allotment then bail */
        if(themacops->cpu.diff_ms(timeStamp) >= ttr) {
            getRN16(themacops,&rn16,0,session);  /* wait for possible xmit to finish and rx to timout */
            return TIME_EXPIRED;
        }

        if(slots>0)
            flags = FLAG_RXRN16_SENDACK | FLAG_RXRN16_SENDQREP;
        else
            flags = FLAG_RXRN16_SENDACK;

        if(dbg1 & 4)
            flags |= FLAG_RXRN16_INVERT_RN16;

        //themacops->cpu.get_lltimer(&startTickCnt);
        status = getRN16(themacops,&rn16,flags,session);
        //themacops->dbg.pr_ser("themacops->cpu.diff_us(startTickCnt):%d\r\n",themacops->cpu.diff_us(startTickCnt));
        if(status != 0) {
            incInvStat(RN16TO);

            if(abs((int)(getInvRoundStat(RN16TO)-4*getInvRoundStat(EPCTO))) >= (thresholdMult*currentQ)>>2)
            {
                if(slots > 0) slots = 1; /* must take one more pass to clear this QueryRep */
            }
            continue;
        }

        incInvStat(RN16RCV);
        epc_bit_length = 512;
        tidLength = 0;
        
        if((hostInvCfg & GET_TID_IN_INV) || (hostInvCfg & READ_BANK_IN_INV)) // Get TID in Inventory
			status = getPcEpcCrcSerializedTid(themacops,pcEpcCrcSerTid,&epc_bit_length,FLAG_RXPCEPCCRC16_SENDREQUESTRN,session, &tidLength,rn16);
		else
			status = getPcEpcCrcSerializedTid(themacops,pcEpcCrcSerTid,(unsigned short *)&epc_bit_length,FLAG_RXPCEPCCRC16_SENDQUERYREP,session, &tidLength,rn16);				
        if(status == PROTCRCERR) {
            xmitT4Delay(themacops);
            incInvStat(EPCCRC);

            if(slots > 0)
                xmitQueryRep_FS(themacops,session); /* send QueryRep with FrameSync */
            continue;
        }
        /* check for epc timeout. */
        if(status) {
            incInvStat(EPCTO);

            if(abs((int)(getInvRoundStat(RN16TO)-4*getInvRoundStat(EPCTO))) > (thresholdMult*currentQ)>>2)
            {
                slots = 0;
            }

            if(slots > 0)
                xmitQueryRep_FS(themacops,session); /* send QueryRep with FrameSync */

            continue;
        }

        /* now check for an EPC match if is is enabled */
        if(epcMatch(themacops, &pcEpcCrcSerTid[2],epc_bit_length)) continue;

        /***********************此处增加组合读指令***********************/
		if ((hostInvCfg & GET_TID_IN_INV) || (hostInvCfg & READ_BANK_IN_INV)) {			
			/* xmitReqRN was sent by getPcEpcCrc() */
			status = xmitReqRN(themacops,rn16,&handle, FLAG_SKIP_SENDREQUESTRN); 
			if (status)
				continue;
		}
		
		if (hostInvCfg & GET_TID_IN_INV) {
			/* About to open the good tag for access.... */
			/* Callback for specific access routine (read, write, lock, kill, etc)*/
			status = read_tid_bank(themacops,pcEpcCrcSerTid, epc_bit_length >> 3,handle, &tidLength);			
			if (status)				
				continue;
		}

		if (hostInvCfg & READ_BANK_IN_INV) {
		    themacops->hostif.loc_rd_reg(HST_TAGACC_DESC_CFG, &tagAcc_cfg);
		    themacops->hostif.loc_rd_reg(HST_TAGACC_CNT, &wordCount);
		    themacops->hostif.loc_rd_reg(HST_TAGACC_BANK, &bank);
		    themacops->hostif.loc_rd_reg(HST_TAGACC_PTR, &ptr);

		    wordCount = wordCount & 0xff;

		    if (wordCount == 0 || wordCount > 253)
				continue;

		    /* Send an access password as necessary to move from the open to the secured state. */
		    status = xmitAccessSequence(themacops,handle,&tagAccParams, 0);
		    if (status)
		        continue;

		    maxRetrys = ((tagAcc_cfg>>1)&7);

		    /* consolidated retry loop into standalone function that can also be used by blockWrite to read TID */

		    if (tagReadCallbackImpl(themacops, handle, bank, ptr, wordCount, &tagData[0], maxRetrys, 1, 0, 0))
		        continue;
		}

	 	/***********************此处增加组合读指令***********************/
        /* Got a good read */
        incInvStat(TAGREADS);

        if(themacops->cpu.diff_ms(timeStamp)>=(ttr-1)) {
            /* It's likely CW will get ramped down in the process
             * of sending the EPC to the host while a 18000-6C
             * command is also being sent. Wait for command
             * Tx to complete before proceeding and set ttr to
             * zero to prevent further command Tx attempts.
             */
            waitTxDone(themacops);
            ttr = 0;
        }
        status = callback(themacops,pcEpcCrcSerTid,epc_bit_length,0,tidLength);		
		
		if (hostInvCfg & READ_BANK_IN_INV) {
    		struct xmit_tag_read_access_s tagRdAccParams;
			tagRdAccParams.accessCmd = RFID_18K6C_READ;
			tagRdAccParams.tagData	 = &tagData[0];
			tagRdAccParams.length	 = wordCount*2;
			
			status |= xmitTagRdAccPkt(themacops, &tagRdAccParams);
		}

        if(--matchRep == 0) return TAG_READ_COUNT_MET;

        if(status) return status;

        if(ttr == 0) return TIME_EXPIRED;

        if(slots == 0) xmitT4Delay(themacops);
    } while (slots > 0);

    return 0;
}


int hwhelper(struct macops* themacops,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int ttr,char restart)
{
    int status,roundStatus;
    unsigned int parm0,parm2;
    unsigned char session,abFlip;
    char maxq,minq;
    signed char qAdjust;
    unsigned int hstQueryCfg,hstInvCfg;
    unsigned int timeStamp,retry;
    char thresholdMult;
    int steering;
	  int hwj;
	  uint8_t query_flag, len_bit;
	  uint16_t regTxcfg;

    //char ab[2] = {'A','B'};
    //char yn[2] = {'N','Y'};

    ttr--;    /* This will prevent us from running when carrier is off. */
    /* FYI:  This interface should be modified in the future to pass in the
     * starting timestamp instead of getting it in the next line.
     */
    themacops->cpu.get_lltimer(&timeStamp);

    themacops->hostif.loc_wr_reg(HST_INV_SEL, 1);
    themacops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &retry);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;   /* Session (s0 - s3) */

    /* get toggle flag.  If set we will flip target from A to B or B to A after all retries have run. */
    abFlip = parm2&1;

    themacops->proto.startQ = parm0 & 0xf;          /* Starting q value */

    maxq = (parm0 >> 4) & 0xf;        /* Maximum q value */
    minq = (parm0 >> 8) & 0xf;        /* Minimum q value */

    /* Threshold multiplier.  Format is bbbbbb.bb giving us 2 binary 2 binary fractions bits. */
    thresholdMult = (parm0 >> 12) & 0xff;


	if(Receiver_Help_Select==1)
	  {
			
		CLEAR_BIT(GPIOD->PDOR, LL_GPIO_PIN_3);    // tx enable   //CLEAR_BIT   SET_BIT
		SET_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	//  	SW=0,two, SW=1,three	
			
			
		uint8_t c[6]={0x00,0x08,0xdc,0x11,0x11,0x10};

		/*定义默认IP信息*/
		uint8_t W5500RevData1 = 0;

		uint8_t local_ip1[4]  ={192,168,1,101};											/*定义W5500默认IP地址*/
		uint8_t subnet1[4]    ={255,255,255,0};										/*定义W5500默认子网掩码*/
		uint8_t gateway1[4]   ={192,168,1,1};											/*定义W5500默认网关*/
		uint8_t dns_server1[4]={192,168,1,1};									/*定义W5500默认DNS*/

		uint16_t local_port1=1000;	                       					/*定义本地端口*/

		/*定义远端IP信息*/
		uint8_t  remote_ip1[4]={192,168,1,22};											/*远端IP地址*/
		uint16_t remote_port1=1000;																/*远端端口号*/
		
			

		W5500_init_flag = 0;
			
		W5500_SPI_Init();//init FDW SPI0		
		//reset_w5500();											/*硬复位W5500*/
		set_w5500_mac();										/*配置MAC地址*/
		set_w5500_ip();											/*配置IP地址*/

		socket_buf_init(txsize, rxsize);		/*初始化8个Socket的发送接收缓存大小*/

		socket(SOCK_UDPS,Sn_MR_UDP,local_port,0); 
		
		IINCHIP_WRITE( Sn_DIPR0(SOCK_UDPS), remote_ip[0]);
		IINCHIP_WRITE( Sn_DIPR1(SOCK_UDPS), remote_ip[1]);
		IINCHIP_WRITE( Sn_DIPR2(SOCK_UDPS), remote_ip[2]);
		IINCHIP_WRITE( Sn_DIPR3(SOCK_UDPS), remote_ip[3]);
		IINCHIP_WRITE( Sn_DPORT0(SOCK_UDPS),(uint8_t)((remote_port & 0xff00) >> 8));
		IINCHIP_WRITE( Sn_DPORT1(SOCK_UDPS),(uint8_t)(remote_port & 0x00ff));

	//	W5500RevData = IINCHIP_READ(0x003900);
	//	W5500RevData = IINCHIP_READ(0x002E00);
		
		ptr_eth=0;
		ptr_eth = IINCHIP_READ( Sn_TX_WR0(2) );
		ptr_eth = ((ptr_eth & 0x00ff) << 8) + IINCHIP_READ(Sn_TX_WR1(2));
		addrbsb_eth = (uint32_t)(ptr_eth<<8) + (2<<5) + 0x10; 
			
			
	  }	
  else 	
	
	
		{
			
		SET_BIT(GPIOD->PDOR, LL_GPIO_PIN_3);    // tx enable   //CLEAR_BIT   SET_BIT
		CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);	//  	SW=0,two, SW=1,three	
			
			
		uint8_t mac[6]={0x00,0x08,0xdc,0x11,0x11,0x08};

		/*定义默认IP信息*/
		uint8_t W5500RevData = 0;

		uint8_t local_ip[4]  ={192,168,1,22};											/*定义W5500默认IP地址*/
		uint8_t subnet[4]    ={255,255,255,0};										/*定义W5500默认子网掩码*/
		uint8_t gateway[4]   ={192,168,1,1};											/*定义W5500默认网关*/
		uint8_t dns_server[4]={192,168,1,1};									/*定义W5500默认DNS*/

		uint16_t local_port=1000;	                       					/*定义本地端口*/

		/*定义远端IP信息*/
		uint8_t  remote_ip[4]={192,168,1,101};											/*远端IP地址*/
		uint16_t remote_port=1000;																/*远端端口号*/			
			

			
		W5500_init_flag = 0;
			
		W5500_SPI_Init();//init FDW SPI0		
		//reset_w5500();											/*硬复位W5500*/
		set_w5500_mac();										/*配置MAC地址*/
		set_w5500_ip();											/*配置IP地址*/

		socket_buf_init(txsize, rxsize);		/*初始化8个Socket的发送接收缓存大小*/

		socket(SOCK_UDPS,Sn_MR_UDP,local_port,0); 
		
		IINCHIP_WRITE( Sn_DIPR0(SOCK_UDPS), remote_ip[0]);
		IINCHIP_WRITE( Sn_DIPR1(SOCK_UDPS), remote_ip[1]);
		IINCHIP_WRITE( Sn_DIPR2(SOCK_UDPS), remote_ip[2]);
		IINCHIP_WRITE( Sn_DIPR3(SOCK_UDPS), remote_ip[3]);
		IINCHIP_WRITE( Sn_DPORT0(SOCK_UDPS),(uint8_t)((remote_port & 0xff00) >> 8));
		IINCHIP_WRITE( Sn_DPORT1(SOCK_UDPS),(uint8_t)(remote_port & 0x00ff));

	//	W5500RevData = IINCHIP_READ(0x003900);
	//	W5500RevData = IINCHIP_READ(0x002E00);
		
		ptr_eth=0;
		ptr_eth = IINCHIP_READ( Sn_TX_WR0(2) );
		ptr_eth = ((ptr_eth & 0x00ff) << 8) + IINCHIP_READ(Sn_TX_WR1(2));
		addrbsb_eth = (uint32_t)(ptr_eth<<8) + (2<<5) + 0x10; 		
	  }



   for (hwj=0; hwj<=1; hwj++)
    {
			
     CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3);  // AGC enable
		 	
     do_udp();
			

		if(receiver_helper_sel==1)
		{

			len_bit = buffw5500[0] & 0x3F;
  
			
			
			if((buffw5500[1] & 0x80) == 0x80)
		    query_flag = 1 ;
			else
				query_flag = 0 ;
			
		if(query_flag)
		  {
				themacops->rftc.rfcomm.TxPreamble();
				themacops->rftc.rfcomm.TxBuffer(len_bit, &buffw5500[1], 0);

				themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
				regTxcfg &= 0xFFDF;
				regTxcfg |= 0x40;
				themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);
		  }
	  else
		  {	
				themacops->rftc.rfcomm.TxFrameSync();
				status = themacops->rftc.rfcomm.TxBuffer(len_bit, &buffw5500[1], 0);
		  }
			
				 query_flag = 0;
			
      //hwxmitQueryCmd(themacops,currentQ,currentT,hstQueryCfg, buffw5500);

			receiver_helper_sel = 0;
		}
		
		}
 
    
		
		return CYCLE_END;
}


int invDynamicQ(struct macops* themacops,int callback(struct macops*,unsigned char*,short,unsigned char,short),unsigned int ttr,char restart)
{
    int status,roundStatus;
    unsigned int parm0,parm2;
    unsigned char session,abFlip;
    char maxq,minq;
    signed char qAdjust;
    unsigned int hstQueryCfg,hstInvCfg;
    unsigned int timeStamp,retry;
    char thresholdMult;
    int steering;
    //char ab[2] = {'A','B'};
    //char yn[2] = {'N','Y'};

    ttr--;    /* This will prevent us from running when carrier is off. */
    /* FYI:  This interface should be modified in the future to pass in the
     * starting timestamp instead of getting it in the next line.
     */
    themacops->cpu.get_lltimer(&timeStamp);

    themacops->hostif.loc_wr_reg(HST_INV_SEL, 1);
    themacops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    themacops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &retry);
    themacops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;   /* Session (s0 - s3) */

    /* get toggle flag.  If set we will flip target from A to B or B to A after all retries have run. */
    abFlip = parm2&1;

    themacops->proto.startQ = parm0 & 0xf;          /* Starting q value */

    maxq = (parm0 >> 4) & 0xf;        /* Maximum q value */
    minq = (parm0 >> 8) & 0xf;        /* Minimum q value */

    /* Threshold multiplier.  Format is bbbbbb.bb giving us 2 binary 2 binary fractions bits. */
    thresholdMult = (parm0 >> 12) & 0xff;

    if(restart) themacops->proto.state=0;

    switch (themacops->proto.state)
    {
    case 0:
        currentT = themacops->proto.target;
        themacops->proto.state = 1;
        matchRep = (hstInvCfg>>6)&0xff;   /* Stop after "matchRep" tags */

    case 1:
        currentQ = themacops->proto.startQ;
        currentRetryCnt=retry;
        clrInvStats(1);           /* reset all stats to zero */
        themacops->proto.state = 2;
        status = cycleBegin(themacops);
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;
    }

    dbg1 = themacops->hst_dbg1;

    if(dbg1&2) {
        abFlip = abFlip;
//		  char ab[2] = {'A','B'};
//      char yn[2] = {'N','Y'};
//    themacops->dbg.pr_ser("Dynamic Q: ");
//    themacops->dbg.pr_ser("startq = %d, minq = %d, maxq = %d s = %d, \
//    matchRep = %d t = %c, Toggle = %c, retry = %d, restart = %d, \
//    ttr = %d, currentQ = %d\r\n",
//    themacops->proto.startQ,minq,maxq,session,matchRep,ab[currentT],yn[abFlip],retry,
//    restart,ttr,currentQ);
    }

    do {
        status = roundBegin(themacops);
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;

        status = roundBeginDiag(themacops,1,(currentQ  | currentT << 21 | currentRetryCnt << 22));
        if(status < 0) return status;
        else if (status == TIME_EXPIRED) ttr = 0;

        if (ttr)
        {
            xmitQueryCmd(themacops,currentQ,currentT,hstQueryCfg);
            incInvStat(QUERYS);
        }
        for(;;) {                   /* for each q */
            clrInvStats(0);         /* reset per round stats to zero */

            if (ttr)
            {
                roundStatus = runRound(themacops,thresholdMult,session,timeStamp,ttr,callback);
                if(roundStatus < 0 ) {
                    themacops->proto.state = 0;
                    return roundStatus;  /* something bad happened */
                }
                else if (roundStatus == TIME_EXPIRED)
                    ttr = 0;
            }
            status = roundEndDiag(themacops,currentQ);
            if(status < 0 ) {
                themacops->proto.state = 0;
                return status;  /* something bad happened */
            }
            else if (status == TIME_EXPIRED)
                ttr = 0;
            status = roundEnd(themacops);
            if(status < 0 ) {
                themacops->proto.state = 0;
                return status;  /* something bad happened */
            }
            else if (status == TIME_EXPIRED)
                ttr = 0;

            if(roundStatus == TAG_READ_COUNT_MET) { /* check for matchRep expired */
                status = cycleEndDiag(themacops,currentQ);
                if(status < 0) return status;
                else if (status == TIME_EXPIRED) ttr = 0;

                status = cycleEnd(themacops);
                if(status < 0) return status;
                else if (status == TIME_EXPIRED) ttr = 0;

                themacops->proto.state = 0;
                return TAG_READ_COUNT_MET;
            }

            if(ttr == 0) return TIME_EXPIRED;       /* we are out of time */

            if(currentQ == minq) break;

            /* now we use our stats to adjust q */
            qAdjust = 0;
            steering = getInvRoundStat(RN16TO) - 4*getInvRoundStat(EPCTO);
            if(steering >= (thresholdMult*currentQ)>>2) {
                if(currentQ > minq) {
                    currentQ = currentQ - 1;
                    qAdjust = -1;
                }
            }

            if(steering < -(thresholdMult*currentQ)>>2) {
                if(currentQ < maxq) {
                    currentQ = currentQ + 1;
                    qAdjust = 1;
                }
            }

            status = roundBegin(themacops);
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

            status = roundBeginDiag(themacops,1,(currentQ | currentT << 21 | currentRetryCnt << 22));
            if(status < 0) return status;
            else if (status == TIME_EXPIRED) ttr = 0;

            if (ttr) xmitQueryAdj(themacops,session,qAdjust);
        }

        if(ttr == 0) return TIME_EXPIRED;       /* we are out of time */
        currentQ = themacops->proto.startQ;     /* reset the current Q value in case we retry */
    } while(currentRetryCnt-- > 0);

    status = cycleEndDiag(themacops,currentQ);
    if(status < 0) return status;
    status = cycleEnd(themacops);
    if(status < 0) return status;

    themacops->proto.state = 0;                 /* we are done with the cycle */

    return CYCLE_END;
}

/*******************************************************************************
* Fixed Q algorithm for use with access
*******************************************************************************/
int accessFixedQ(struct macops* macops, unsigned short ttr, int callback(struct macops*, unsigned char*, short, unsigned short))
{
    unsigned int matchRep;
    int status,status2,retry;
    unsigned int i,j;
    unsigned char target,session,abFlip,q,runTillNone,tagFlag;
    unsigned int hstQueryCfg,
             hstInvCfg,
             parm0,
             parm1,
             parm2;
    unsigned short handle,rn16,flags;
    unsigned int timeStamp,slots,printProtoDbg;
    unsigned char pcEpcCrcSerTid[68];
    unsigned short epcLength;
    unsigned short tidLength;
    struct xmit_tag_access_s tagAccParams;

    /* Zero initialize parameters used to build host interface packets */
    memset(&tagAccParams, 0x0, sizeof(xmit_tag_access_t));
    tagAccParams.accessCmd = RFID_18K6C_ACCESS;

    /* Flag to indicate whether to print serial debug information related to 18k6c protocol.
     * Print serial debug if enabled by HST_DBG1 or the serial debug shell is active
     */
    printProtoDbg = (macops->hst_dbg1) & 2;

    macops->cpu.get_lltimer(&timeStamp);

    macops->hostif.loc_wr_reg(HST_INV_SEL, 0);
    macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_1, &parm1);
    macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    session = (hstQueryCfg>>5)&0x3;      /* get sesssion (s0 - s3)  */

#ifndef ISO18K6C_INIT_BYPASS
    macops->proto.target = (hstQueryCfg>>4)&1;   /* Initial target (A or B) */
#endif

    macops->proto.startQ = parm0 & 0xf;          /* Starting q value */
    q = macops->proto.startQ;
    target = macops->proto.target;

    abFlip = parm2&1;                    /* get toggle flag. */
    matchRep = (hstInvCfg>>6)&0xff;

    /* get run till no tags read flag.  Causes inventory rounds to be re-run until no tags are read. */
    runTillNone = (parm2>>1)&1;

    slots = 1<<q;

    for (j=0; j<=abFlip; j++)
    {
        retry = parm1&0xff;
        do
        {
            do
            {
                tagFlag = 0;
                /* Start each inventory round here with a Query command */
                xmitQueryCmd(macops,q,target,hstQueryCfg);

                for (i=1; i<=slots; i++)
                {

                    if (i<slots)
                    {
                        flags = FLAG_RXRN16_SENDACK | FLAG_RXRN16_SENDQREP;
                    }
                    else
                    {
                        flags = FLAG_RXRN16_SENDACK;
                    }

                    status = getRN16(macops,&rn16,flags,session);

                    if (status != 0)
                    {
                        continue;
                    }

                    epcLength = 512;
                    tidLength = 0;
                    status2 = getPcEpcCrcSerializedTid(macops,pcEpcCrcSerTid,&epcLength,FLAG_RXPCEPCCRC16_SENDREQUESTRN,session, &tidLength,rn16);

                    /* Check for any error */
                    if (status2)
                    {
                        /* Check the current time */
                        if (macops->cpu.diff_ms(timeStamp)>=ttr)
                        {
                            /* We have exceeded our allotted run time. Ensure Tx is complete,
                             * since CW will be ramped down after exiting from here.
                             */
                            waitTxDone(macops);
                            return 0;
                        }
                        else
                        {
                            if (status2 == PROTCRCERR)
                            {
                                /* NAK will have been sent */
                                xmitT4Delay(macops);  // refer to Bug 10727
                            }

                            if (i<slots)
                            {
                                /* Continue inventory round */
                                xmitQueryRep_FS(macops,session);
                            }
                            continue;
                        }
                    }


                    /* Got a good read */
                    tagFlag = 1;            /* We read a tag on this round */

                    /* About to open the good tag for access.... */

                    /* xmitReqRN was sent by getPcEpcCrc() */
                    status = xmitReqRN(macops,rn16,&handle, FLAG_SKIP_SENDREQUESTRN);

                    /* now check for an EPC match if it is enabled */
                    if (epcMatch(macops, &pcEpcCrcSerTid[2], epcLength) == 0)
                    {
                        /* Filter matched. Send good EPC regardless of access status */
                        if(xmitInvPkt(macops,pcEpcCrcSerTid,epcLength,1, tidLength))
                        {
                            /* Exceeded our allotted time while sending a packet to the host,
                             * or there was an error sending the packet to the host
                             */
                            return 0;
                        }

                        /* Check access status */
                        if (status)
                        {
                            /* Error opening tag */
                            if (printProtoDbg) {}

                            tagAccParams.finalAccResult = 1;
                            tagAccParams.flags          = RFID_18K6C_TAG_ACCESS_MAC_ERROR(0xff);
                            tagAccParams.tagErrCode     = 0;
                            tagAccParams.macErrCode     = status;

                            if (xmitTagAccPkt(macops, &tagAccParams))
                            {
                                /* Exceeded our allotted time while sending a packet to the host,
                                 * or there was an error sending the packet to the host */
                                return 0;
                            }

                            goto nextSlot;
                        }

                        /* In sending the inventory packet up, CW can be switched
                         * off if maximum channel dwell is reached. So...
                         */

                        /* Check the current time before proceeding with specific access command */
                        if (macops->cpu.diff_ms(timeStamp)>=ttr)
                        {
                            /* We have exceeded our allotted run time. No Tx is in progress,
                             * so just exit here, allowing CW to be ramped down.
                             */
                            return 0;
                        }

                        /* Callback for specific access routine (read, write, lock, kill, etc)*/
                        status = callback(macops,pcEpcCrcSerTid,epcLength,handle);

                        if (status)
                        {
                            /* Exceeded our allotted time during the callback operations,
                             * or there was an error sending a packet to the host */
                            return 0;
                        }
                    }

nextSlot:
                    if (--matchRep == 0)
                    {
                        return 0;
                    }

                    /* check the current time */
                    if (macops->cpu.diff_ms(timeStamp)>=ttr)
                    {
                        /* We have exceeded our allotted run time. No Tx is in progress,
                         * so just exit here, allowing CW to be ramped down.
                         */
                        return 0;
                    }

                    if (i<slots)
                    {
                        /* Continue inventory round */
                        xmitQueryRep_FS(macops,session);
                    }

                } /* slots */
            } while (runTillNone & tagFlag);
        } while (--retry > 0);

        target = target ^ 1;
    }
    /* Ensure CW doesn't get ramped down before completion of the last Tx */
    waitTxDone(macops);
    return 0;
}

