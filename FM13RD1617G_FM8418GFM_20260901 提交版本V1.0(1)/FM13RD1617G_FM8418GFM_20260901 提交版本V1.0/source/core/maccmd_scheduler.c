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
#include <stdlib.h>

/* macops pointer for this module */
struct macops* maccmd_macops;

#ifdef ENABLECMD_ENGTEST
extern int handle_CMD_ENGTEST(struct macops* themacops);
#endif //ENABLECMD_ENGTEST

#ifdef CSM_DEBUGSHELL
extern int csm_do_csmshell(struct macops* themacops);
#endif

static int handle_CMD_MBPRDREG(void);
static int handle_CMD_MBPWRREG(void);
static int handle_CMD_CWON(void);
static int handle_CMD_LBT(void);
static int handle_CMD_Power_Calibration(void);
static int handle_CMD_DEPTH_TEST(void);
static int handle_CMD_SET_TX_FREQUENCY(void);
static int handle_CMD_KEY_GEN(void);
static int handle_CMD_FORMAT_OEM(void);

/*
  maccmd_scheduler

  Description:
  This function is the outer most scheduling function
  called from csm_exec_state() to schedule handling of
  non-rfid-protocol MAC commands

  There are no real-time constraints for these, so there
  is not "real" scheduling done in here

  This functions assumes bounds checking HAS been done on commands!

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
int maccmd_scheduler(struct macops* themacops, int init_flag)
{
    int retval = 1;
    int tmpret = 0;
    unsigned int loc_hst_cmd_reg = 0;
    maccmd_macops = themacops;

#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE

    tmpret = maccmd_macops->hostif.loc_rd_reg(HST_CMD, &loc_hst_cmd_reg);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to read HST_CMD register???\r\n",
                                  __FUNCTION__);
        retval = -1;
        goto done_exit;
    }

    /* now call appropriate handler function */
    switch(loc_hst_cmd_reg)
    {
#ifdef ENABLECMD_ENGTEST
    case CMD_ENGTEST:
        retval |= handle_CMD_ENGTEST(themacops);
        break;
#endif //ENABLECMD_ENGTEST

    case CMD_MBPRDREG:
        /* this doesn't go through an ops struct function pointer because this logic is
        is simple and special purpose enough to implement right here */
        retval |= handle_CMD_MBPRDREG();
        break;

    case CMD_MBPWRREG:
        /* this doesn't go through an ops struct function pointer because this logic is
           is simple and special purpose enough to implement right here */
        retval |= handle_CMD_MBPWRREG();
        break;

    case CMD_RDGPIO:
        /* call the gpio module handler*/
        retval = maccmd_macops->gpio.handle_read();
        break;

    case CMD_WRGPIO:
        /* call the gpio module handler*/
        retval = maccmd_macops->gpio.handle_write();
        break;

    case CMD_CFGGPIO:
        /* call the gpio module handler*/
        retval = maccmd_macops->gpio.handle_cfg();
        break;

    case CMD_WROEM:
        retval |= maccmd_macops->oemcfg.handle_write();
        break;

    case CMD_RDOEM:
        retval |= maccmd_macops->oemcfg.handle_read();
        break;

    case CMD_CLRERR:
        macerrno = MACERR_SUCCESS;
        retval |= 0;
        break;

    case CMD_CWON:
        retval |= handle_CMD_CWON();    
        break;
    case CMD_LBT:
        retval |= handle_CMD_LBT();
        break;
    case CMD_DEPTH_TEST:
        retval |= handle_CMD_DEPTH_TEST();
        break;
    case CMD_POWER_CAL:
        retval |= handle_CMD_Power_Calibration();
        break;
    case CMD_CWOFF:
        retval |= maccmd_macops->rftc.api.CarrierWave_Off(maccmd_macops);
        break;

    case CMD_UPDATELINKPROFILE:
        retval |= maccmd_macops->rftc.api.UpdateLinkProfile(maccmd_macops);
        break;

//    case CMD_CALIBRATE_GG:
//        retval |= maccmd_macops->rftc.api.CalibrateGrossPower(maccmd_macops);
//        break;

    case CMD_NV_MEM_UPDATE:
        TraceDeInit(maccmd_macops);
        /* nv_mem_update_mode never returns; it will force a reset on completion */
        maccmd_macops->nvmemupd.nv_mem_update_mode(NVMEMUPD_ENTRY_KEY);
        break;

    case CMD_LPROF_RDXCVRREG:
        retval |= maccmd_macops->rftc.api.ReadLinkProfXcvrReg(maccmd_macops);
        break;

    case CMD_LPROF_WRXCVRREG:
        retval |= maccmd_macops->rftc.api.WriteLinkProfXcvrReg(maccmd_macops);
        break;

    case CMD_POP_SPURWATABLE:
        macerrno |= CSM_ERR_CMDNOTAVAILABLE;
        retval = -1;
        break;

    case CMD_UPDATESENSORCOEFF:
        retval |= maccmd_macops->rftc.sens.UpdateSensorCoeff();
        break;

    case CMD_SETPWRMGMTCFG:
    {
        unsigned int tmpregval = 0;
        if(maccmd_macops->hostif.loc_rd_reg(HST_PWRMGMT, &tmpregval) != 0)
        {
            /* BAD */
            retval = -1;
            goto done_exit;
        }
        retval |= maccmd_macops->csm.setPwrMgmtMode(HST_PWRMGMT_GET_MODE(tmpregval));
    }
    break;

    case CMD_OEM_STRING_READ:
        retval |= maccmd_macops->oemcfg.handle_oemstring_read();
        break;

    case CMD_OEM_STRING_WRITE:
        retval |= maccmd_macops->oemcfg.handle_oemstring_write();
        break;

    case CMD_SET_FREQUENCY:
        retval |= handle_CMD_SET_TX_FREQUENCY();
        break;

    case CMD_FLUSH_OEM:
        retval |= maccmd_macops->oemcfg.flush();
        break;

    case CMD_KEY_GEN:
        retval |= handle_CMD_KEY_GEN();
        break;

    case CMD_FORMAT_OEM:
        retval |= handle_CMD_FORMAT_OEM();
        break;
//    case CMD_CALIBRATE_PA_BIAS:
//        retval = maccmd_macops->rftc.api.CalibratePABiasCurrent(maccmd_macops);
//        break;
    case CMD_FIRMWARE_UPDATE:
        EraseFlashSector(30);
        maccmd_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);
        break;

    default:
        /* command is not supported yet - BUT IS A VALID COMMAND!*/
        maccmd_macops->dbg.pr_ser("%s: command 0x%x IS valid, but has no handling code in this build\r\n",
                                  __FUNCTION__, loc_hst_cmd_reg);
        break;
    }

done_exit:
#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
    return retval;
}

/*
  handle_CMD_MBPRDREG

  Description:

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_MBPRDREG(void)
{
    int retval, tmpret;
    unsigned int txlen;
    unsigned int mbp_addr_reg;
    unsigned short rddata;
    unsigned short rdaddr;
    struct hostpkt_mbp_read_reg mbprdpkt;
    struct hostif_txflags txflags;

    retval = 0;

#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE

    /* pull in the HST_MBP_ADDR register */
    tmpret = maccmd_macops->hostif.loc_rd_reg(HST_MBP_ADDR, &mbp_addr_reg);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to read HST_MBP_ADDR register???\r\n",
                                  __FUNCTION__);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit;
    }

    TRACE_SET_FLAGS(maccmd_macops, TRACE_FLAG_TILDEN | TRACE_FLAG_READ | TRACE_FLAG_HOST);

    /* setup the 12 bit address */
    rdaddr = mbp_addr_reg & 0x00000FFF;
    rddata = 0;

#ifdef MACBYPASS_READS
    /* dump the address the host is reading from*/
    maccmd_macops->dbg.pr_ser("+%s rd FM13RD addr = 0x%x\r\n",
                              __FUNCTION__, rdaddr);
#endif //MACBYPASS_READS

    /* sanity check FM13RD address */
    if((rdaddr < MBP_FIRST_ADDR) || (rdaddr > maccmd_macops->lastBypassAddress))
    {
        maccmd_macops->dbg.pr_ser("%s warning bogus mac bypass rd register address\r\n", __FUNCTION__);
        retval = -1;
        macerrno = CSM_ERR_MBPRDADDR;
        goto done_exit;
    }

    /* read from FM13RD */
    tmpret = maccmd_macops->FM13RDif.rd_reg(rdaddr, &rddata);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to read FM13RD reg addr = 0x%x\r\n",
                                  __FUNCTION__, rdaddr);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit_2;
    }

#ifdef MACBYPASS_READS
    /* dump the data we just read */
    maccmd_macops->dbg.pr_ser("+%s rd FM13RD data = 0x%x\r\n",
                              __FUNCTION__, rddata);
#endif //MACBYPASS_READS

    /* setup and transmit a packet to the host containing the data */
    mbprdpkt.cmn.pkt_ver  = RFID_PACKET_VER_MBP_READ_REG;
    mbprdpkt.cmn.flags    = 0;
    mbprdpkt.cmn.pkt_type = RFID_PACKET_TYPE_MBP_READ_REG;
    mbprdpkt.cmn.pkt_len  = RFID_PACKET_LEN_MBP_READ_REG;
    mbprdpkt.addr = rdaddr;
    mbprdpkt.data = rddata;
    txflags.flags = HOSTTX_NONE;
    txlen = RFID_PACKET_FULL_BYTE_LEN(mbprdpkt.cmn.pkt_len);
    tmpret = maccmd_macops->hostif.tx((unsigned char*)&mbprdpkt, &txlen, &txflags);
    if(tmpret != HOSTIF_IO_OK)
    {
        /* we consider this critical*/
        retval = -1;
        goto done_exit;
    }

done_exit:
    TRACE_ADD_FLAG_ERROR(maccmd_macops,retval);
    TraceAddPacket(maccmd_macops,rdaddr,rddata);

done_exit_2:

#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
    return retval;
}

/*
  handle_CMD_MBPWRREG

  Description:

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_MBPWRREG(void)
{
    int retval, tmpret;
    unsigned int mbp_addr_reg, mbp_data_reg;
    unsigned short wraddr, wrdata;
    retval = 0;

#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE

    /* pull in the MBP ADDRESS and DATA registers fron the host interface */
    tmpret = maccmd_macops->hostif.loc_rd_reg(HST_MBP_ADDR, &mbp_addr_reg);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to read HST_MBP_ADDR register???\r\n",
                                  __FUNCTION__);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit;
    }
    tmpret = maccmd_macops->hostif.loc_rd_reg(HST_MBP_DATA, &mbp_data_reg);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to read HST_MBP_DATA register???\r\n",
                                  __FUNCTION__);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit;
    }

    TRACE_SET_FLAGS(maccmd_macops, TRACE_FLAG_TILDEN | TRACE_FLAG_WRITE | TRACE_FLAG_HOST);

    /* setup the 12 bit address & 16bit data */
    wraddr = mbp_addr_reg & 0x00000FFF;
    wrdata = mbp_data_reg & 0x0000FFFF;

#ifdef MACBYPASS_WRITES
    /* dump the address and data that the host is trying to write */
    maccmd_macops->dbg.pr_ser("+%s wr FM13RD reg addr=0x%x data=0x%x\r\n",
                              __FUNCTION__, wraddr, wrdata);
#endif //MACBYPASS_WRITES


    /* sanity check address */
    if((wraddr < MBP_FIRST_ADDR) || (wraddr > maccmd_macops->lastBypassAddress))
    {
        maccmd_macops->dbg.pr_ser("%s warning bogus mac bypass wr register address\r\n", __FUNCTION__);
        retval = -1;
        macerrno = CSM_ERR_MBPWRADDR;
        goto done_exit;
    }

    /* now -  write to FM13RD */
    tmpret = maccmd_macops->FM13RDif.wr_reg(wraddr, wrdata);
    if(tmpret != 0)
    {
        /* this is BAD */
        maccmd_macops->dbg.pr_ser("%s BAD - failed to write FM13RD reg addr = 0x%x\r\n",
                                  __FUNCTION__, wraddr);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit_2;
    }

done_exit:
    TRACE_ADD_FLAG_ERROR(maccmd_macops,retval);
    TraceAddPacket(maccmd_macops,mbp_addr_reg,mbp_data_reg);

done_exit_2:
#ifdef CSMDBG_EXECSTATE
    maccmd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
    return retval;
}


/*
  handle_CMD_CW_ON

  Description:
    Transmit CW ON

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_CWON(void)
{
    int retval = 0;

    retval = maccmd_macops->rftc.api.SetAntenna(maccmd_macops,0,RFTC_SET_ANTENNA_TEST);

    if (retval != 0)
    {
        goto done_exit;
    }

    /* Turn on CW */
    retval = maccmd_macops->rftc.api.CarrierWave_On(maccmd_macops, RFTC_CWON_FLAG_LOCKPLL | RFTC_CWON_FLAG_USE_TEST_RFPOWER);//
done_exit:
    return retval;
}


static int handle_CMD_LBT(void)
{
    int retval = 0;
	
    lbt_result_t  lbt_result;
	
    retval = maccmd_macops->rftc.api.SetAntenna(maccmd_macops,0,RFTC_SET_ANTENNA_TEST);

    if (retval != 0)
    {
        goto done_exit;
    }

    /* Turn on CW */
    retval = maccmd_macops->rftc.api.CarrierWave_On(maccmd_macops, RFTC_CWON_FLAG_LOCKPLL | RFTC_CWON_FLAG_USE_TEST_RFPOWER);//


    /* Check if there is an interferer on the current channel */
    retval = maccmd_macops->rftc.api.lbtopts.IsIntfPresent(maccmd_macops,
             &lbt_result);
		
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_LBT_RESULT_RSSI, lbt_result.rssi);	
		
		maccmd_macops->dbg.pr_ser("lbt_result.rssi:%d\r\n",lbt_result.rssi);
		
		retval = maccmd_macops->rftc.api.CarrierWave_Off(maccmd_macops);
done_exit:
    return retval;
}


static int handle_CMD_Power_Calibration(void)
{
    int retval = 0;
    retval = maccmd_macops->rftc.api.SetAntenna(maccmd_macops,0,RFTC_SET_ANTENNA_TEST);
    if (retval != 0)
    {
        goto done_exit;
    }
    for(uint8_t i = 10; i < 30; i++)
    {
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_TEST_RFPOWER,10*i);
        retval = maccmd_macops->rftc.api.CarrierWave_On(maccmd_macops, RFTC_CWON_FLAG_LOCKPLL | RFTC_CWON_FLAG_SKIPRFPWRCHK | RFTC_CWON_FLAG_USE_TEST_RFPOWER);//
        retval = maccmd_macops->rftc.api.CarrierWave_Off(maccmd_macops);
    }
done_exit:
    return retval;
}
static int handle_CMD_DEPTH_TEST(void)
{
    int retval = 0;
    retval = maccmd_macops->rftc.api.SetAntenna(maccmd_macops,0,RFTC_SET_ANTENNA_TEST);
    if (retval != 0)
    {
        goto done_exit;
    }
    retval = maccmd_macops->rftc.api.CarrierWave_On(maccmd_macops, RFTC_CWON_FLAG_LOCKPLL | RFTC_CWON_FLAG_SKIPRFPWRCHK | RFTC_CWON_FLAG_USE_TEST_RFPOWER | RFTC_CWON_FLAG_Depth_MODE);
done_exit:
    return retval;
}

/*
  handle_CMD_SET_TX_FREQUENCY

  Description:
    Set Tx Frequency

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_SET_TX_FREQUENCY(void)
{
    int retval = 0;
    unsigned int value = 0;
    unsigned int action = 0;
    unsigned int type = 0;
    unsigned int selector = 0;
    unsigned int region = 0;
    unsigned int channelIndex = 0;
    unsigned int frequencyKhz = 0;
    unsigned int frequencyResolution = 0;
    unsigned int useEntry = 1;
    unsigned int cfg = 0;
    unsigned int plldivmult = 0;
    unsigned int plldacctl = 0;

    // Set Result Registers to invalid values
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_SET_FREQUENCY_PLLDIVMULT, PLLDIVMULT_INVALID);
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_SET_FREQUENCY_PLLDACCTL, PLLDIVMULT_INVALID);

    // Set Test Registers to invalid values when action == 1
    if ( action == 1 )
    {
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_TEST_FREQUENCY_PLLDIVMULT, PLLDIVMULT_INVALID);
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_TEST_FREQUENCY_PLLDACCTL,  PLLDIVMULT_INVALID);
    }

    retval |= maccmd_macops->hostif.loc_rd_reg(HST_SET_FREQUENCY_CFG, &value);
    action = (value >> 0) & 0xFF;
    type = (value >> 8) & 0xFF;
    selector = (value >> 16) & 0xFF;

    // Validate Configuration
    if ( (action > 3) ||
            (type > 3) ||
            (selector > (MAX_AVAILABLE_CHANNELS-1)) )
    {
        maccmd_macops->dbg.pr_ser("SET FREQUENCY ERROR: Invalid Configuration\r\n");
        macerrno = HOSTIF_ERR_INVALIDSETFREQARG;
        retval = -1;
        goto done_exit;
    }

    // Type 0 - Region + Channel combo
    if ( type == 0 )
    {
        retval |= maccmd_macops->hostif.loc_rd_reg(HST_SET_FREQUENCY_CHANNEL, &value);
        region = value & 0xFFFF;
        channelIndex = (value >> 16) & 0xFFFF;

        // Validate Channel and Region
        if ( (region >= NUM_REGIONS) ||
                (channelIndex > host_region_defaults_hst_rftc_frqch_cfg[region]) ||
                (channelIndex == 0)  )
        {
            maccmd_macops->dbg.pr_ser("ERROR B\r\n");
            macerrno = HOSTIF_ERR_INVALIDSETFREQARG;
            retval = -1;
            goto done_exit;
        }

        // Adjust Channel index to 0 based.
        channelIndex--;

        if ( region == 0 )
        {
            plldivmult = PLLDIVMULT_FCC_CHANNEL(channelIndex);
            plldacctl = PLLDACCTL_FCC;
        }
        else if ( region == 1 )
        {
            plldivmult = PLLDIVMULT_ETSI_CHANNEL(channelIndex);
            plldacctl = PLLDACCTL_ETSI;
        }
        else if ( region == 2 )
        {
            plldivmult = PLLDIVMULT_CHINA_CHANNEL_840(channelIndex);
            //plldacctl = PLLDACCTL_JAPAN;
        }
        else if ( region == 3 )
        {
            plldivmult = PLLDIVMULT_CHINA_CHANNEL_920(channelIndex);
            //plldacctl = PLLDACCTL_JAPAN;
        }
        else if ( region == 4 )
        {
            plldivmult = PLLDIVMULT_JAPAN_CHANNEL(channelIndex);
            //plldacctl = PLLDACCTL_JAPAN;
        }
        else if ( region == 5 )
        {
            plldivmult = PLLDIVMULT_FCC_CHANNEL_EXPAND0(channelIndex);
            //plldacctl = PLLDACCTL_JAPAN;
        }
        else
        {
            maccmd_macops->dbg.pr_ser("SET FREQUENCY ERROR: Invalid Region\r\n");
            macerrno = HOSTIF_ERR_INVALIDSETFREQARG;
            retval = -1;
            goto done_exit;
        }

        cfg = 1;
    }
    // Type 1 - Exact Frequency
    else if ( type == 1 )
    {
        unsigned int divider = 1;
        unsigned int multiplier = 1;

        retval |= maccmd_macops->hostif.loc_rd_reg(HST_SET_FREQUENCY_KHZ, &value);
        frequencyKhz = value & 0xFFFFF;//915250
        frequencyResolution = (value >> 20) & 0xFFF;//0

        if ( frequencyResolution == 0 )//FCC
        {
            //divider = 24;
            divider = 48;
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
        }
        else if ( frequencyResolution == 1 )//ETSI
        {
            divider = 120; //100Khz步进
            //divider = 480;//25Khz 步进
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
        }
        else if ( frequencyResolution == 2 )//CHINA0
        {
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
            divider = 96;
        }
        else if ( frequencyResolution == 3 )//CHINA1
        {
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
            divider = 96;
        }
        else if ( frequencyResolution == 4 )//Japan
        {
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
            divider = 120;
        }
        else if ( frequencyResolution == 5 )//FCC
        {
            if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
            divider = 48;
        }
        else
        {
            maccmd_macops->dbg.pr_ser("SET FREQUENCY ERROR: Invalid Rrequency esolution\r\n");
            macerrno = HOSTIF_ERR_INVALIDSETFREQARG;
            retval = -1;
            goto done_exit;
        }
        if((retval = maccmd_macops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL2, 0x0D08)) != 0) {
            return retval;
        }
        //frequencyKhz= 915250 = 0xDF732; 
        //divider = 120 = 0x78;
        //multiplier=freqkHz/分频间隔 = 915250/25 
        multiplier = frequencyKhz * divider * 4 / 48 / 1000;//3661

        cfg = 1;

        plldivmult = (divider << 16) | multiplier;//0x00180E4D

        plldacctl = HST_RFTC_FRQCH_DESC_PLLDACCTL_MINBAND(0) |
                    HST_RFTC_FRQCH_DESC_PLLDACCTL_PREFERBAND(0) |
                    HST_RFTC_FRQCH_DESC_PLLDACCTL_MAXBAND(7) |
                    HST_RFTC_FRQCH_DESC_PLLDACCTL_GUARDBAND(20);//0x14070000
    }
    // Type 2 - Disable Channel
    else if ( type == 2 )
    {
        useEntry = 0;
        cfg = 0;
        plldivmult = 0;
        plldacctl = 0;
    }
    // Type 3 - Disable Channel and Enable Entry
    else if ( type == 3 )
    {
        useEntry = 1;
        cfg = 0;
        plldivmult = 0;
        plldacctl = 0;
    }
    else
    {
        maccmd_macops->dbg.pr_ser("SET FREQUENCY ERROR: Invalid Type\r\n");
        macerrno = HOSTIF_ERR_INVALIDSETFREQARG;
        retval = -1;
        goto done_exit;
    }

    // Save result to MAC Registers
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_SET_FREQUENCY_PLLDIVMULT, plldivmult);
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_SET_FREQUENCY_PLLDACCTL, plldacctl);

    // If action = 1, copy results to test frequency registers
    if ( action == 1 && retval == 0 )
    {
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_TEST_FREQUENCY_PLLDIVMULT, plldivmult);
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_TEST_FREQUENCY_PLLDACCTL, plldacctl);
    }
    // If action = 2, copy results to specified MAC FRQCH selector
    else if ( action == 2 && retval == 0 )
    {
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, selector);
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_CFG, cfg);
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_DESC_PLLDIVMULT, plldivmult);
        retval |= maccmd_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_DESC_PLLDACCTL, plldacctl);
    }
    // If action = 3, copy results to specified OEM FRQCH selector
    else if ( action == 3 && retval == 0 )
    {
        retval |= maccmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_CHAN_INFO + (selector * 3), (cfg << 1)| useEntry);
        retval |= maccmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_PLLDIVMULT + (selector * 3), plldivmult);
        retval |= maccmd_macops->oemcfg.local_write(OEMCFGADDR_FREQCFG_PLLDACCTL + (selector * 3), plldacctl);
        retval |= maccmd_macops->oemcfg.flush();
    }

    maccmd_macops->dbg.pr_ser("Set Frequency [Action:%d, Type:%d, Selector:%d] [CFG:%d-%d PDM:%X PDC:%X] (%d)\r\n",
                              action, type, selector, cfg, useEntry, plldivmult, plldacctl, retval);

done_exit:
    return retval;
}


/*
  handle_CMD_KEY_GEN

  Description:
    Generate Key

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_KEY_GEN(void)
{
    int retval = 0;
    int randomNumber = 0;
    unsigned int seed = 0;

    maccmd_macops->cpu.get_lltimer(&seed);
    srand(seed);
    randomNumber = rand();
    retval |= maccmd_macops->hostif.loc_wr_reg(MAC_KEY, randomNumber);

    return retval;
}

/*
  handle_CMD_FORMAT_OEM

  Description:
    Format OEM

  Returns on success:
  0

  Returns on Failure:
  -1 on critical failure
*/
static int handle_CMD_FORMAT_OEM(void)
{
    int retval = 0;
    unsigned int key;
    unsigned int key_check;
    oemInitializationConfiguration_t oemInitConfig;

    // Get Configuration value and keys
    retval |= maccmd_macops->hostif.loc_rd_reg(MAC_KEY, &key);
    retval |= maccmd_macops->hostif.loc_rd_reg(HST_FORMAT_OEM_KEY_CHECK, &key_check);
    retval |= maccmd_macops->hostif.loc_rd_reg(HST_FORMAT_OEM_CONFIGURATION, &oemInitConfig.raw);

    // Clear keys
    retval |= maccmd_macops->hostif.loc_wr_reg(MAC_KEY, 0);
    retval |= maccmd_macops->hostif.loc_wr_reg(HST_FORMAT_OEM_KEY_CHECK, 0);

    // Validate Keys
    if ( (retval != 0) || (key == 0) || (key_check == 0) || (key != key_check) )
    {
        macerrno = IO_OEMCFG_FORMAT_KEY_INVALID;
        retval = -1;
        return retval;
    }

    // Perform Initialization
    retval |= maccmd_macops->oemcfg.initialization(OEMCFG_MAGIC_FORMAT_KEY,oemInitConfig);

    // If error occured and mac error is not set, then config value is invalid
    if (retval != 0)
    {
        if ( macerrno == 0 )
        {
            macerrno = IO_OEMCFG_FORMAT_CONFIGURATION_INVALID;
        }
        retval = -1;
    }

    return retval;
}


