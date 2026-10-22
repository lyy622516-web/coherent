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

#define WORST_CASE_SELECT_DURATION_MS   20

/* local function prototypes */
int prot18k6c_init(struct macops* themacops)
{
    int retval = 0;

    themacops->proto.inventory = INVENTORY_18k6c;
    themacops->proto.write = WRITE_18k6c;
	  themacops->proto.testwrite = TEST_WRITE_18k6c;
    themacops->proto.read = READ_18k6c;
	  themacops->proto.testread = TEST_READ_18k6c;
    themacops->proto.kill = KILL_18k6c;
    themacops->proto.lock = LOCK_18k6c;
    themacops->proto.blockErase = BLOCK_ERASE_18k6c;
    themacops->proto.blockWrite = BLOCK_WRITE_18k6c;
    themacops->proto.meas = MEAS_18k6c;
    themacops->proto.startMeas = START_TLOGGER_18k6c;
    themacops->proto.stopMeas = STOP_TLOGGER_18k6c;
    themacops->proto.readMemory = READ_MEM_18k6c;
    themacops->proto.writeMemory = WRITE_MEM_18k6c;
    themacops->proto.readReg = READ_REG_18k6c;
    themacops->proto.loadRegs = LOAD_REGS_18k6c;
    themacops->proto.ledCtrl = LED_CTRL_18k6c;
    themacops->proto.wakeUp = WAKEUP_18k6c;
    themacops->proto.deepSleep = DEEPSLEEP_18k6c;
    themacops->proto.stateCheck = STATE_CHECK_18k6c;
    themacops->proto.sched2proto_notify = sched2proto_notify;

    themacops->proto.invTtr=0;
    themacops->proto.readTtr=10;
		themacops->proto.testreadTtr=10;
    themacops->proto.writeTtr=30;
    themacops->proto.killTtr=30;
    themacops->proto.lockTtr=30;
    themacops->proto.blockEraseTtr=30;
    themacops->proto.blockWriteTtr=30;
    themacops->proto.measTtr=380;
    themacops->proto.startMeasTtr=50;
    themacops->proto.stopMeasTtr=130;
    themacops->proto.readMemTtr=30;
    themacops->proto.writeMemTtr=30;
    themacops->proto.readRegTtr=10;
    themacops->proto.loadRegsTtr=10;
    themacops->proto.ledCtrlTtr=10;
    themacops->proto.stateCheckTtr=10;

    return retval;
}

/*
 *  18k6c Select command handler
 *
 *  This routine processes any configured Select commands.
 *  NOTE: This function is used with Access commands. Inventory manages Select commands itself.
 */
int manageSelectCmd(struct macops* macops, int *ttr, unsigned int *protStatus)
{
    unsigned int hstInvCfg,selectTime;
    unsigned int hstQueryCfg,hstInvAlgParm2;
    int tmpret;

    tmpret = macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    tmpret |= macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    tmpret |= macops->hostif.loc_wr_reg(HST_INV_SEL, HST_INV_CFG_GET_ALGO(hstInvCfg));
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &hstInvAlgParm2);

    if (tmpret != 0)
    {
        return -1;
    }

    if(hstInvCfg & AUTOSELECT)
    {
        /* Check if there is enough time to send the select command */
        if((*ttr-WORST_CASE_SELECT_DURATION_MS) <= 0)
        {
            *protStatus=0;
            return -1;
        }

        if (xmitSelectCmd(macops, &selectTime))
        {
            return -1;
        }

        *ttr = *ttr - (selectTime/1000)-1; /* account for 2+ ms command delay */
    }

    /* Make sure we still have enough time to run */
    if (macops->proto.invTtr > *ttr)
    {
        *protStatus=0;
        return -1;
    }

    return 0;
}

/*
 *  18k6c Inventory command handler
 *
 *  This routine does the set up to run an inventory round.
 */
int INVENTORY_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus, int init_flag)
{
    int retval = 0;
    int tmpret;

    /* MAC register copies */
    unsigned int hstCmnDiags;
    unsigned int antInvCnt;
    unsigned int hstInvCfg,hstQueryCfg,hstInvAlgParm2;
    unsigned short algo;
    char restart;
    static unsigned int selectTime = 0;
    static int inventory_18k6c_step = 0;

    if (init_flag == 1) {
        inventory_18k6c_step = 0;
    }

    /* read MAC registers */
    tmpret = macops->hostif.loc_rd_reg(HST_CMNDIAGS, &hstCmnDiags);
    tmpret |= macops->hostif.loc_rd_reg(HST_ANT_DESC_INV_CNT, &antInvCnt);
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_CFG, &hstInvCfg);
    tmpret |= macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    tmpret |= macops->hostif.loc_wr_reg(HST_INV_SEL, HST_INV_CFG_GET_ALGO(hstInvCfg));
    tmpret |= macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &hstInvAlgParm2);

    if (tmpret != 0)
    {
        retval = -1;
        goto done_exit;
    }

    switch (inventory_18k6c_step) {
    case 0:
        //printf("inventory_18k6c_step 0\r\n");
        if(macops->rftc.api.SelectIsOn == 0)
        {
            if (xmitSelectCmd_S2_inventoriedA(macops, &selectTime))
//            if (xmitSelectCmd(macops, &selectTime))
            {
                return -1;
            }
            macops->rftc.api.SelectIsOn = 1;
        }
        //hstInvCfg = 0x4001;
        /* Build and send the select command if enabled. */
        if (hstInvCfg & AUTOSELECT)
        {
            /* Check if there is enough time to send the select command */
            if((ttr-WORST_CASE_SELECT_DURATION_MS) <= 0)
            {
                *protStatus=0;
                return 0;
            }

            if (xmitSelectCmd(macops, &selectTime))
            {
                return -1;
            }

            /* This allows multiple select sequences to be run without running an inventory. */
            if (hstInvCfg & DISABLEINVENTORY)
            {
                *protStatus = INVENTORY_CMD_END;
                return 0;
            }
        }
        inventory_18k6c_step = 1;
    //break;
    case 1:
        //printf("inventory_18k6c_step 1\r\n");
        if (hstInvCfg & AUTOSELECT)
        {
            ttr = ttr - (selectTime/1000)-1;  /* account for 2+ ms command delay */
        }

        /*
         * Subtract the minimum time in ms needed to run so that the scheduler does not turn off CW
         * during a USB packet access when TTR just runs down to zero.
         */
        ttr-=macops->proto.invTtr;

        /*
         * The protocol scheduler does not make a determination as to whether any remaining time to
         * run is sufficient to do anything useful. It's possible for a previous cycle to end with
         * minimal time still to run, and the protocol scheduler can request inventory again with
         * time to run that's impractical to use. Check for a minimal amount of ttr here. Note this
         * can result in some back and forth activity between protocol scheduler and protocol until
         * ttr = 0 as observed by protocol sceduler, but prevents otherwise problematic short
         * bursts/termination of transceiver activity.
         */
        if (ttr<=1)
        {
            *protStatus=0;
            inventory_18k6c_step = 0;
            return 0;
        }

        algo = hstInvCfg&0x3f;

        restart = algFlags & PROTO_ALG_RESET;
        retval = inventoryAlgs[algo](macops,xmitInvPkt,ttr,restart);

        /* Make sure the status LED's are off  - if available for use at board level*/
        if((hw_ver_flag&0xFF0000) != 0x100000)//非16通道
            macops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1);

        macops->cpu.wr_gpio(CPUPORT_LED3, CPUIO_LED3, 1);

        /* Make sure the status LED's are off  - if available for use at board level*/
        if( (hw_ver_flag&0xFF0000) != 0x100000 && (hw_ver_flag&0x0000FF) != 0x00000C)//非16通道和G01
            macops->cpu.wr_gpio(CPUPORT_LED0, CPUIO_LED0, 1);

        if (retval == TIME_EXPIRED)        /* running out of time is not an error */
        {
            //printf("inventoryAlgs TIME_EXPIRED\r\n");
            inventory_18k6c_step = 0;
            return 0;
        }

        if (retval == TAG_READ_COUNT_MET)  /* tell the scheduler to end the command cycle */
        {
            //printf("inventoryAlgs TAG_READ_COUNT_MET\r\n");
            inventory_18k6c_step = 0;
            *protStatus |= INVENTORY_CMD_END;
        }

        if (retval != 0)                   /* any other error code terminates the inventory cycle */
        {
            //printf("inventoryAlgs %d\r\n", retval);
            inventory_18k6c_step = 0;
            *protStatus |= INVENTORY_CYCLE_END;
        }
        break;
    default:
        inventory_18k6c_step = 0;
        break;
    }

    if (retval < 0)
    {
        return retval;
    }

done_exit:
    return 0;

}

//#define FLAG_RXPCEPCCRC16_SENDQUERYREP  0x0001
//#define FLAG_RXPCEPCCRC16_SENDREQUESTRN 0x0002
//#define FLAG_RXPCEPCCRC16_SENDNAK       0x0004

///*
// *  18k6c Inventory command handler
// *
// *  This routine does the set up to run an inventory round.
// */
//int INVENTORY_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus, int init_flag)
//{
//    int retval = 0;
//    int tmpret;
//    int status;
//    unsigned short rn16;
//    unsigned char pcEpcCrcSerTid[68]; /* maximum size for an PC + EPC + CRC + SerTid*/
//    short epcLength;
//    unsigned short tidLength;

//    /* MAC register copies */
//    unsigned int hstQueryCfg;

//    /* read MAC registers */
//    tmpret = macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
//    if (tmpret != 0)
//    {
//        retval = -1;
//        goto done_exit;
//    }

//    xmitQueryCmd(macops,0,0,hstQueryCfg);
//    status = getRN16(macops,&rn16,FLAG_RXRN16_SENDACK,0);
//    if(status) {
//        retval = -1;
//        goto done_exit;
//    }
//    
//    epcLength = 512;
//    tidLength = 0;
//    status = getPcEpcCrcSerializedTid(macops,pcEpcCrcSerTid,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDNAK,0,&tidLength,rn16);

//    if(status) {
//        retval = status;
//        xmitNak(macops);
//        goto done_exit;
//    }
//    
//    //xmitNak(macops);
//    
//    for(int i = 0; i < epcLength/8; i++)
//    {
//        //uarttxbuff[i+4] = pcEpcCrcSerTid[i];
//			  macops->dbg.pr_ser("pcEpcCrcSerTid = %d\r\n",pcEpcCrcSerTid[i]);
//    }
//    
//    /* Make sure the status LED's are off  - if available for use at board level*/
////    macops->cpu.wr_gpio(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, 1);

//done_exit:
//    return retval;
//}



int WRITE_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagWrite(macops,ttr);

    return status;
}

int TEST_WRITE_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagTestWrite(macops,ttr);

    return status;
}

int READ_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagRead(macops,ttr);

    return status;
}

int TEST_READ_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagTestRead(macops,ttr);

    return status;
}


int KILL_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagKill(macops,ttr);

    return status;
}

int LOCK_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagLock(macops,ttr);

    return status;
}


int BLOCK_ERASE_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagBlockErase(macops,ttr);

    return status;
}

int BLOCK_WRITE_18k6c(struct macops* macops,int ttr,unsigned int algFlags,unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagBlockWrite(macops,ttr);

    return status;
}

int MEAS_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagMeas(macops,ttr);

    return status;
}

int START_TLOGGER_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagStartTlogger(macops,ttr);

    return 0;
}

int STOP_TLOGGER_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagStopTlogger(macops,ttr);

    return 0;
}

int READ_MEM_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagReadMemory(macops,ttr);

    return 0;
}

int WRITE_MEM_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagWriteMemory(macops,ttr);

    return 0;
}

int READ_REG_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagReadReg(macops,ttr);

    return 0;
}

int LOAD_REGS_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagLoadRegs(macops,ttr);

    return 0;
}

int LED_CTRL_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagLedCtrl(macops,ttr);

    return 0;
}

int STATE_CHECK_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagStateCheck(macops,ttr);

    return 0;
}

int WAKEUP_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagWakeUp(macops,ttr);

    return 0;
}

int DEEPSLEEP_18k6c(struct macops* macops, int ttr, unsigned int algFlags, unsigned int *protStatus)
{
    int status;

    status = manageSelectCmd(macops, &ttr, protStatus);

    if (status)
    {
        return 0;
    }

    status = tagDeepSleep(macops,ttr);

    return 0;
}
