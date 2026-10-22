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

/* macops pointer for this module */
static struct macops* nvmemupd_macops;

/* nv memory write management struct - includes buffer and flags etc
   to write to nv */
static struct nvmemupd_wr_mgmt wr_mgmt;

/* Flag to indicated whether or not the boot sector is locked.
   The bootloader will always make sure the boot sector is locked
   on startup so boot_sector_locked is initialized to 1. */
static unsigned int boot_sector_locked = 1;

#ifdef BOOT_LOADER 
/* Bootloader ram buffer to temporarily hold a new bootloader so the
   crc can be validated before it is committed to flash. */
static unsigned char bl_ram_buf[BOARD_NV_BOOT_SECTOR_SIZE];
#endif

/* static for this module - accessed for the outside only via macops or not
   at all */
static void nvmemupd_nv_mem_update_mode(unsigned int entrykey);
static int  nvmemupd_bzero(void* zbuff, unsigned int len);
static int  nvmemupd_memcpy(void* to, void* from, unsigned int len);
static void nvmemupd_proc_nvmempkts(unsigned char* pktbuff, unsigned int bufflen, unsigned int nv_update_ctl);
static int  nvmemupd_flush_if(unsigned int rx_timer, unsigned char *rxbuff);
static int  nvmemupd_rd_pkt(unsigned char* pktbuff, unsigned int *bufflen);
static int  nvmemupd_wr_pkt(unsigned char* pktbuff, unsigned int txlen);
static int  nvmemupd_wr_nv(unsigned char* data, unsigned int abs_addr, unsigned int bytelen, unsigned int nv_update_ctl);
static int  nvmemupd_wr_flush(unsigned int nv_update_ctl);
static int  nvmemupd_snd_status(unsigned char* pktbuff, unsigned int re_cmd, unsigned int status);
static int  nvmemupd_chk_hdr(struct nvmempkt_common_hdr* hdr);
static int  nvmemupd_chk_ticks(unsigned int lltimer, unsigned int ticks);
#ifdef NVMEM_DBG_TESTMODE
#ifdef NVMEM_DBG_PKTS
static void nvmemupd_dmp_pkt(unsigned char* pktbuff);
#endif //NVMEM_DBG_PKTS
#endif //NVMEM_DBG_TESTMODE

/*
  nvmemupd_init
  main init function for the nvmemupd module

  Returns:
  0  - on success;
  -1 - on error, and macerrno set appropriately.
*/
int nvmemupd_init(struct macops* themacops)
{
  int retval = 0;

  /* setup this modules copy of macops pointer*/
  nvmemupd_macops = themacops;

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* now initialize this module ops functions */
  nvmemupd_macops->nvmemupd.nv_mem_update_mode = nvmemupd_nv_mem_update_mode;

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS
  return retval;
}


/*
  nvmemupd_send_cmd_end

  Send the command end packet to the host

  Returns:
  0 on success, -1 on failure.
*/
static int nvmemupd_send_cmd_end(struct hostpkt_cmd_end* cmdend)
{
    int retval = 0;
    unsigned int txlen = RFID_PACKET_FULL_BYTE_LEN(RFID_PACKET_LEN_COMMAND_END);

    if(nvmemupd_bzero(cmdend, txlen) != 0)
    {
        retval = -1;
        goto done_exit;
    }
    cmdend->cmn.pkt_ver     = RFID_PACKET_VER_COMMAND_END;
    cmdend->cmn.flags       = 0;
    cmdend->cmn.pkt_type    = RFID_PACKET_TYPE_COMMAND_END;
    cmdend->cmn.pkt_len     = RFID_PACKET_LEN_COMMAND_END;
    cmdend->cmn.res0        = 0;
    cmdend->status          = macerrno;
    nvmemupd_macops->cpu.get_msctr(&cmdend->ms_ctr);
    
    retval = nvmemupd_wr_pkt((unsigned char *)cmdend, txlen);

done_exit:
    return retval;
}


/*
  nvmemupd_nv_mem_update_mode

  Entry point into NV MEM UPDATE MODE

  Returns:
  never returns.
*/
static void nvmemupd_nv_mem_update_mode(unsigned int entrykey)
{
    /* we only use this buffer in here, we are required to get up to a full buffer
       from the lower layer */
    static unsigned char pktbuff[NVMEMUPD_MAX_PKT_LEN_BYTES];
    struct hostpkt_nvmemupdcfg* nvmemuppdcfg;
    struct hostpkt_cmd_end* cmdend;
    unsigned int nv_update_ctl = 0;
    unsigned int update_mode;

    /* reuse pktbuff as storage for these structs */
    nvmemuppdcfg = (struct hostpkt_nvmemupdcfg*)pktbuff;
    cmdend = (struct hostpkt_cmd_end*)pktbuff;

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

    /* check the entry key first - this is just some added safety
       so that we don't enter nv mem update mode accidentally */
    if(entrykey != NVMEMUPD_ENTRY_KEY)
    {
        macerrno = CSM_ERR_NVMEMUPD_ENTRYKEY;
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }

     /* if macerrno is set we short circuit and abort */
    if(macerrno != MACERR_SUCCESS)
    {
        macerrno = CSM_ERR_NVMEMUPD_ABORT_MACERRNO;
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }

    /* find out what kind of update we are doing - flash or bootloader */
    if(nvmemupd_macops->hostif.loc_rd_reg(MAC_NV_UPDATE_CONTROL, &nv_update_ctl) != HOSTIF_IO_OK)
    {
        /* don't touch macerrno */
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }
    update_mode = MAC_NV_UPDATE_CONTROL_GET_UPDATE_MODE(nv_update_ctl);
    if(update_mode != MAC_NV_UPDATE_CONTROL_UPDATE_FLASH 
#ifdef BOOT_LOADER 
        && update_mode != MAC_NV_UPDATE_CONTROL_UPDATE_BOOT_LOADER
#endif
        )
    {
        macerrno = CSM_ERR_NVMEMUPD_INVALID_MODE;
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }

    /* we zero out the write management struct */
    if(nvmemupd_bzero(&wr_mgmt,sizeof(struct nvmemupd_wr_mgmt) != 0))
    {
        /* don't touch macerrno */
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }

    /* we need to send the NV mem update config packet - hostpkt_nvmemupdcfg */
    /* note : the CommandBegin packet has already been sent to the host*/
    if(nvmemupd_bzero(pktbuff,NVMEMUPD_MAX_PKT_LEN_BYTES) != 0)
    {
        /* don't touch macerrno */
        nvmemupd_send_cmd_end(cmdend);
        goto done_exit;
    }
    nvmemuppdcfg->cmn.pkt_ver  = RFID_PACKET_VER_NVMEMUPDCFG;
    nvmemuppdcfg->cmn.flags    = 0;
    nvmemuppdcfg->cmn.pkt_type = RFID_PACKET_TYPE_NVMEMUPDCFG;
    nvmemuppdcfg->cmn.pkt_len  = RFID_PACKET_LEN_NVMEMUPDCFG;
    nvmemuppdcfg->max_pkt_len  = NVMEMUPD_MAX_PKT_LEN_UNITS;
    nvmemuppdcfg->nv_upd_ver   = NVMEMUPD_VERSION;
    nvmemuppdcfg->res0         = 0;

    if (nvmemupd_wr_pkt((unsigned char *)nvmemuppdcfg, 
        RFID_PACKET_FULL_BYTE_LEN(nvmemuppdcfg->cmn.pkt_len)) != 0)
    {
        /* there was a tx error, no need to send cmdend */
        goto done_exit;
    }

    /* send the normal cmd end packet */
    if (nvmemupd_send_cmd_end(cmdend) != 0)
    {
        /* there was a tx error */
        goto done_exit;
    }

    /* flush the host interface */
    if (nvmemupd_macops->hostif.flush() != 0)
    {
        goto done_exit;
    }

    /* set the low level interface into "raw" mode */
    if(nvmemupd_macops->hostif.llif.setRawMode(RAW_MODE_RAW_NOCTLCMD) != 0)
    {
#ifdef NVMEM_FUNCS
        nvmemupd_macops->dbg.pr_ser("nvmemupd_nv_mem_update_mode fail to switch to raw mode: macerrno 0x%X\r\n",macerrno);
#endif //NVMEM_FUNCS
        goto done_exit;
    }

    /* now process packets coming in from the host. */
    nvmemupd_proc_nvmempkts(pktbuff, NVMEMUPD_MAX_PKT_LEN_BYTES, nv_update_ctl);

done_exit:
    /* always reset when done with this function */
    while(1)
    {
        nvmemupd_macops->cpu.delay_ms(NVMEMUPD_REBOOT_DELAY_MS);
        nvmemupd_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);
    }
}

/*
  handle_upd_range

  Description:
  Handle the processing of an NVMEMUPD_CMD_UPD_RANGE packet. Check the crc,
  the address ranges, and write it to a ram buffer in the case of a bootloader
  update or to flash in the case of a mac fw update.

  Args:
  pktbuff - the buffer to be used for packets
    MUST BE AT LEAST NVMEMUPD_MAX_PKT_LEN_BYTES in length - can be more.
  pTestMode - a pointer to a test mode flag that we will fill in to notify the caller
  nv_update_ctl - A cached copy of the MAC_NV_UPDATE_CONTROL register

  Returns: an NVMEMUPD_STAT_xxxx code
*/
static int handle_upd_range(unsigned char* pktbuff, unsigned int *pTestMode, unsigned int nv_update_ctl)
{
    unsigned int ptr_type;
    struct nvmempkt_upd_range* updrange = (struct nvmempkt_upd_range*) pktbuff;
    int dataBytes = NVMEMPKT_LEN_UPD_RANGE_DATA(
        updrange->cmn.pkt_len, NVMEMPKT_UPD_RANGE_PADDING_BYTES(*updrange));
    unsigned char* nvstart   = (unsigned char*)updrange->abs_addr;
    unsigned char* nvend     = nvstart + dataBytes -1;
    unsigned long  packetCrc = 0;
    int            tmpret    = 0;
    unsigned int   update_mode = MAC_NV_UPDATE_CONTROL_GET_UPDATE_MODE(nv_update_ctl);


    /* validate packet crc */
    /* first get the crc up to but not including the crc field */
    packetCrc = fast_crc32(packetCrc, (unsigned char *)&updrange->cmn, 
        (sizeof(updrange->cmn) + sizeof(updrange->abs_addr)));

    /* now complete the CRC from the first byte after the crc, to the last byte of data (excluding pad) */
    packetCrc = fast_crc32(packetCrc, (unsigned char *)&updrange->flags, 
        (dataBytes + sizeof(updrange->flags)));

    /* now compare the stored value to the computed value */
    if (packetCrc != updrange->crc)
    {
        return NVMEMUPD_STAT_CRC_ERR;
    }

    /* update_mode was already verified to be either FLASH or BL */
    ptr_type =  (update_mode == MAC_NV_UPDATE_CONTROL_UPDATE_FLASH) ? 
                 CPUSPEC_PTRTYPE_NV : CPUSPEC_PTRTYPE_NV_BL;

    /* check bounds - base and base+len - be very careful not to derefernce
       until ready to do so!*/
    if ((nvmemupd_macops->cpu.is_val_ptr(nvstart, ptr_type) != 1) ||
        (nvmemupd_macops->cpu.is_val_ptr(nvend,   ptr_type) != 1))
    {
        macerrno = CSM_ERR_NVMEMUPD_UPD_BOUNDS;
        return NVMEMUPD_STAT_BNDS;
    }

    /* check for test mode bit in packet - write to nv if not set */
    if((updrange->flags & NVMEMPKT_UPD_RANGE_TESTMODE) == 0)
    {
#ifdef BOOT_LOADER 
        if (update_mode == MAC_NV_UPDATE_CONTROL_UPDATE_BOOT_LOADER)
        {
            /* copy the data to a temporary ram buffer -
            the address has already been verified to reside in the boot sector */
            tmpret = nvmemupd_memcpy(&bl_ram_buf[updrange->abs_addr - BOARD_NV_BOOT_BASEADDR],
                (unsigned char*)updrange->upd_data, dataBytes);
        }
        else
#endif              
        {
            /* actually write the data to nv memory! */
            tmpret = nvmemupd_wr_nv((unsigned char*)updrange->upd_data,
                updrange->abs_addr, dataBytes, nv_update_ctl);
        }

        if(tmpret != 0)
        {
           return NVMEMUPD_STAT_WR_FAIL;
        }
    }
    else
    {
        /* test mode - don't write*/
        *pTestMode = 1;

#ifdef NVMEM_DBG_UPDRNG_TESTMODE
        nvmemupd_macops->dbg.pr_ser("UPDRNG_TESTMODE,0x%X,0x%X\r\n",
            (unsigned int)nvstart,
            (unsigned int)nvend);
#endif //NVMEM_DBG_UPDRNG_TESTMODE
    }

    return NVMEMUPD_STAT_UPD_SUCCESS;
}

/*
  handle_upd_complete

  Description:
  Handle the processing of an NVMEMUPD_CMD_UPD_COMPLETE packet. There's nothing
  to do if we are in test mode. If we are updating the bootloader then we will
  crc the temporary ram buffer where the bootloader was stored, then commit it
  to flash. In both bootlaoder and mac fw update modes we need to do one final
  flush to flash to clear out the wr_mgmt buffer.

  Args:
  pktbuff - the buffer to be used for packets
    MUST BE AT LEAST NVMEMUPD_MAX_PKT_LEN_BYTES in length - can be more.
  test_mode - flag to indicate if the update was in test mode.
  nv_update_ctl - A cached copy of the MAC_NV_UPDATE_CONTROL register

  Returns: an NVMEMUPD_STAT_xxxx code
*/
static int handle_upd_complete(unsigned char* pktbuff, unsigned int test_mode, unsigned int nv_update_ctl)
{
#ifdef BOOT_LOADER 
    unsigned int update_mode = MAC_NV_UPDATE_CONTROL_GET_UPDATE_MODE(nv_update_ctl);
#endif
    
	if(test_mode)
    {
        return NVMEMUPD_STAT_EXIT_NOWRITES;
    }

#ifdef BOOT_LOADER 
    if (update_mode == MAC_NV_UPDATE_CONTROL_UPDATE_BOOT_LOADER)
    {
        unsigned int stored_crc;
        unsigned int crc_size = sizeof(stored_crc);

        /* stored crc is located in the last 4 bytes of the buffer */
        stored_crc = *(unsigned int *)&bl_ram_buf[sizeof(bl_ram_buf) - crc_size];

        /* Validate the bootloader. The stored_crc could be zero if there was an error 
           and the bl_ram_buf was never written to. Since bl_ram_buf is static and is all 
           zeros the fast_crc32 would be also zero. In this case we would have a false positive, 
           thereby writing out zeros to the boot sector. */
        if ((stored_crc == 0) || 
            (fast_crc32(0, bl_ram_buf, sizeof(bl_ram_buf) - crc_size) != stored_crc))
        {
            return NVMEMUPD_STAT_EXIT_ERR;
        }

        /* write the bootloader to nv memory */
        if(nvmemupd_wr_nv(bl_ram_buf, BOARD_NV_BOOT_BASEADDR, sizeof(bl_ram_buf), nv_update_ctl) != 0)
        {
            return NVMEMUPD_STAT_EXIT_ERR;
        }
    }
#endif
    /* if we were actually writing to nv, we must do a final flush */
    if(nvmemupd_wr_flush(nv_update_ctl) != 0)
    {
        return NVMEMUPD_STAT_EXIT_ERR;
    }

    return NVMEMUPD_STAT_EXIT_SUCCESS;
}

/*
  nvmemupd_proc_nvmempkts

  Description:
  Mac's NV MEM UPDATE MODE packet processing function

  In this code we try very hard to fail gracefully and send status to the host.

  Args:
  pktbuff - the buffer to be used for packets
    MUST BE AT LEAST NVMEMUPD_MAX_PKT_LEN_BYTES in length - can be more.
  bufflen - length in bytes of the packet buffer.

  Returns: none - as we do an unconditional reset after returning from this function
*/
static void nvmemupd_proc_nvmempkts(unsigned char* pktbuff, unsigned int bufflen, unsigned int nv_update_ctl)
{
    unsigned int    rxlen           = bufflen;
    unsigned int    curr_status     = NVMEMUPD_STAT_ENTRY_OK;
    unsigned int    get_more_pkts   = 1;
    unsigned int    test_mode       = 0;
    struct nvmempkt_common_hdr* hdr = (struct nvmempkt_common_hdr*) pktbuff;

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

	/* zero the packet buffer - for consistency / safety */
	if(nvmemupd_bzero(pktbuff,bufflen) != 0)
	{
		get_more_pkts = 0;
		curr_status = NVMEMUPD_STAT_INT_MEM_BNDS;
	}

    /* send the initial status */
    if(nvmemupd_snd_status(pktbuff, hdr->cmd, curr_status) != 0)
    {
        /* nvmemupd_snd_status fail */
        get_more_pkts = 0;
    }

    /* process update range packets until we get an update  
       complete or encounter errors */
    while(get_more_pkts)
    {
        /* clear macerrno at the beginning of each loop to avoid 
           stale values being reported in status reports */
        macerrno = MACERR_SUCCESS;

        /* default the status code to "success" */
        curr_status = NVMEMUPD_STAT_UPD_SUCCESS;

        /* zero the packet buffer - for consistency / safety */
        if(nvmemupd_bzero(pktbuff,bufflen) != 0)
        {
            curr_status = NVMEMUPD_STAT_INT_MEM_BNDS;
        }
        else
        {
            /* read a packet from the host */
            rxlen = bufflen;
            curr_status = nvmemupd_rd_pkt(pktbuff,&rxlen);
        }

#ifdef NVMEM_DBG_TESTMODE
#ifdef NVMEM_DBG_PKTS
        nvmemupd_dmp_pkt(pktbuff);
#endif //NVMEM_DBG_PKTS
#endif //NVMEM_DBG_TESTMODE

        /* process the command if there weren't any earlier errors */
        if (curr_status == NVMEMUPD_STAT_UPD_SUCCESS)
        {
            switch(hdr->cmd)
            {
            case NVMEMUPD_CMD_UPD_RANGE:
                curr_status = handle_upd_range(pktbuff, &test_mode, nv_update_ctl);
                break;

            case NVMEMUPD_CMD_UPD_COMPLETE:
                curr_status = handle_upd_complete(pktbuff, test_mode, nv_update_ctl);
				/* normal exit path */
                get_more_pkts = 0;
                break;

            default:
                /* got a command we don't handle in nvmemupd mode -
                   indicate that we're ignoring the command*/
                curr_status = NVMEMUPD_STAT_CMD_IGN;
                break;
            }
        }

        /* process the NVMEMUPD_STAT_xxxx */
        switch(curr_status)
        {
        case NVMEMUPD_STAT_GEN_RXPKT_ERR:
        case NVMEMUPD_STAT_RX_TO:
        case NVMEMUPD_STAT_INT_MEM_BNDS:
        case NVMEMUPD_STAT_WR_FAIL:
            /* These are critical errors, so terminate nvmemupd mode early */
            get_more_pkts = 0;
            break;

        default:
            /* all other status codes are non-fatal, and depending on host 
               behavior, will either result in a subsequent RX_TO status 
               (which is critical and will terminate) or allow the host 
               the opportunity to resend/retry packets
            */
            break;
        }

        /* send the NVMEMPKT_STATUS to the host*/
        if(nvmemupd_snd_status(pktbuff, hdr->cmd, curr_status) != 0)
        {
            /* nvmemupd_snd_status fail */
            get_more_pkts = 0;
        }
    } // while(get_more_pkts)

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

    /* all status and macerrno has been reported to the host.
       return to caller so device can reset */
    return;
}

/*
  nvmemupd_snd_status

  Description
  send a status packet to the host

  Caller must pass a pktbuff that can actually hold a status packet!

  Returns
  0 - success
  -1 - critical error, macerrno set
*/
static int nvmemupd_snd_status(unsigned char* pktbuff,
    unsigned int re_cmd, unsigned int status)
{
    int retval = 0;
    struct nvmempkt_status* statpkt;
    statpkt = (struct nvmempkt_status*)pktbuff;

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

    nvmemupd_macops->hostif.llif.ioctl(HOSTIF_IOCTL_RX_RESYNC, 0);

    /* respond with an ack, with correct status code */
    statpkt->cmn.magic      = NVMEMUPD_PKT_MAGIC;
    statpkt->re_cmd         = re_cmd;
    statpkt->cmn.cmd        = NVMEMUPD_CMD_STATUS;
    statpkt->cmn.pkt_len    = NVMEMPKT_LEN_STATUS;
    statpkt->cmn.res0       = 0;
    statpkt->status         = ((macerrno << NVMEMPKT_STATUS_MACERRNO_SHIFT) & 0xFFFF0000) | (status & 0xFFFF);

    retval = nvmemupd_wr_pkt(pktbuff, NVMEMPKT_FULL_BYTE_LEN(statpkt->cmn.pkt_len));

    //nvmemupd_macops->dbg.pr_ser("sending status 0x%x\r\n", statpkt->status);

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("-%s (retval = 0x%X)\r\n", __FUNCTION__, retval);
#endif //NVMEM_FUNCS
    return retval;
}

/*
  nvmemupd_chk_hdr

  Description
  Utility function to check the validity of a header (in pktbuff)
  Caller must ensure pktbuff is at least as long as a header

  Returns on success
  0 - everything ok.

  Returns on error
  one of the NVMEMUPD_STAT_ values
*/
static int nvmemupd_chk_hdr(struct nvmempkt_common_hdr* hdr)
{
  int retval = 0;
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* check the magic! */
  if(hdr->magic != NVMEMUPD_PKT_MAGIC)
  {
    retval = NVMEMUPD_STAT_MAGIC;
    goto done_exit;
  }

  /* bounds check the cmd value */
  if(hdr->cmd > NVMEMUPD_CMD_LAST)
  {
    retval = NVMEMUPD_STAT_UNK_CMD;
    goto done_exit;
  }

  /* check max length */
  if(NVMEMPKT_FULL_BYTE_LEN(hdr->pkt_len) > NVMEMUPD_MAX_PKT_LEN_BYTES)
  {
    retval = NVMEMUPD_STAT_PKTLEN;
    goto done_exit;
  }

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s (retval = 0x%X)\r\n", __FUNCTION__, retval);
#endif //NVMEM_FUNCS
  return retval;
}


/*
  nvmemupd_flush_if

  Description:
  Flush the interface by reading in all the data until there is
  none left or we timeout. 
  
  Note that this is only strictly necessary for the UART interface. 
  The USB interface will always return a full packet when 
  hostif.llif.rx() is called from nvmemupd_rd_pkt(). UART however
  could return a partial packet in the case where hostif.llif.rx()
  was called while the packet was in flight and had not completely
  arrived. 
  
  If that packet has an error in the header nvmemupd_rd_pkt 
  will bail before reading the rest of the data, with the remaining
  garbage data left in the fifo. In order to remain in sync with the
  host the data needs to be flushed, otherwise it will be interpreted
  as another malformed packet and the firmware will send an unexpected 
  status packet to the host.

  Returns on Success: 0
  
  Returns on Failure: NVMEMUPD_STAT_ error
  
*/
static int nvmemupd_flush_if(unsigned int rx_timer, unsigned char *rxbuff)
{
    unsigned int rxlen;
    int rxret;

    do
    {
        /* Wait a second to make sure the current packet has been
           completely received */
        nvmemupd_macops->cpu.delay_ms(1000);

        /* Force an exit if the timeout duration has passed */
        if(nvmemupd_chk_ticks(rx_timer, NVMEMUPD_MAC_RX_TIMEOUT_TICKS))
        {
            macerrno = CSM_ERR_NVMEMUPD_RXTO;
            return NVMEMUPD_STAT_RX_TO;
        }

        rxlen = nvmemupd_macops->hostif.llif.rxmax;
        rxret = nvmemupd_macops->hostif.llif.rx(rxbuff, &rxlen);
        
        if (rxret != HOSTIF_IO_OK)
        {
            /* everything else is unexpected */
            return NVMEMUPD_STAT_GEN_RXPKT_ERR;
        }

    } while(rxlen != 0);

    return 0;
}


/*
  nvmemupd_rd_pkt

  Description:

  Returns on Success:
  0 - all ok, pktbuff contains a buffer <= callers original bufflen, bufflen
      updated..

  Returns on Failure:
  one of the NVMEMUPD_STAT_ values
*/
static int nvmemupd_rd_pkt(unsigned char* pktbuff, unsigned int* bufflen)
{
  /* we have two buffers because the lower level requires us to pass a
     buffer size equal to they max size */
  static unsigned char rxbuff[NVMEMUPD_LOC_RX_BUFF_SIZE];
  int retval = 0, tmpret = 0, rxret = 0, gothdr = 0;
  unsigned int rx_valid = 0, num_needed = NVMEMPKT_BYTE_LEN_MIN, rxlen = 0;
  struct nvmempkt_common_hdr* pkthdr = (struct nvmempkt_common_hdr*)pktbuff;
  unsigned int rx_timer = 0;

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* setup an rx timer - so we can timeout and become responsive again
     in the event that the host stops sending us stuff
     - this really allows us to exit out of nvmemupdate mode so that
       control commands like softreset can come in.*/
  nvmemupd_macops->cpu.get_lltimer(&rx_timer);

  /* this rx loop reads in the number of bytes for the header
     then updates num_needed to include the number of bytes
     for the full packet */
  while(rx_valid < num_needed)
  {
    /* buffering is setup so that we always get a full packet in a single
       transaction */
    rxlen = nvmemupd_macops->hostif.llif.rxmax;
    rxret = nvmemupd_macops->hostif.llif.rx(rxbuff, &rxlen);
    if(rxret == HOSTIF_IO_OK)
    {
      if(rxlen > 0)
      {

        /* sanity check that we haven't gotten too many bytes from either
           the lower later or the host*/
        if(rxlen > NVMEMUPD_LOC_RX_BUFF_SIZE ||
           ((rxlen + rx_valid) > *bufflen))
        {
          /* BAD - we're getting too many bytes
            - host shouldn't be sending this many before we send a status.*/
          tmpret = nvmemupd_flush_if(rx_timer, rxbuff);          
          retval = (tmpret == 0) ? NVMEMUPD_STAT_RXPKT_MAX : tmpret;      
          goto done_exit;
        }
        /* good - copy into callers buffer */
        tmpret = nvmemupd_memcpy((pktbuff + rx_valid), rxbuff, rxlen);
        if(tmpret != 0)
        {
          retval = tmpret;
          goto done_exit;
        }
        rx_valid += rxlen;

        /* reset rx timer since we got something*/
        nvmemupd_macops->cpu.get_lltimer(&rx_timer);
      }
      else
      {
        if(nvmemupd_chk_ticks(rx_timer, NVMEMUPD_MAC_RX_TIMEOUT_TICKS))
        {
          macerrno = CSM_ERR_NVMEMUPD_RXTO;
          retval = NVMEMUPD_STAT_RX_TO;
          goto done_exit;
        }
      }

      if(rx_valid >= NVMEMPKT_BYTE_LEN_MIN && gothdr == 0)
      {
        gothdr = 1;
        /*sanity check header */
        tmpret = nvmemupd_chk_hdr(pkthdr);
        if(tmpret != 0)
        {
          int flushret = nvmemupd_flush_if(rx_timer, rxbuff);
          retval = (flushret == 0) ? tmpret : flushret;      
          goto done_exit;
        }
        /* update the number of bytes needed for this rx loop */
        num_needed = NVMEMPKT_FULL_BYTE_LEN(pkthdr->pkt_len);
      }
    }
    else
    {
      /* everything else is unexpected */
      retval = NVMEMUPD_STAT_GEN_RXPKT_ERR;
      goto done_exit;
    }
  } /* RX while loop */

  /* all ok - update caller's buffer length */
  *bufflen = rx_valid;

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s (retval=0x%X)\r\n", __FUNCTION__,retval);
#endif //NVMEM_FUNCS
  return retval;
}

/*
  nvmemupd_wr_pkt

  Description:

  Returns on Success: 0

  Returns on Failure: -1
*/
static int nvmemupd_wr_pkt(unsigned char* pktbuff, unsigned int txlen)
{
    int retval = 0;
    int txret;
    unsigned int lltxlen = txlen;
    unsigned int txdone = 0;
    unsigned int tx_timer = 0;

#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

    /* initialize the timer */
    nvmemupd_macops->cpu.get_lltimer(&tx_timer);

    /* tx loop */
    while(txdone < txlen)
    {
        lltxlen = (txlen - txdone);
        txret = nvmemupd_macops->hostif.llif.tx((pktbuff + txdone), &lltxlen);

        if( txret == HOSTIF_IO_OK &&
           !nvmemupd_chk_ticks(tx_timer, NVMEMUPD_MAC_TX_TIMEOUT_TICKS))
        {
            if(lltxlen > 0 )
            {
                txdone += lltxlen;

                /* reset tx timer since we got something */
                nvmemupd_macops->cpu.get_lltimer(&tx_timer);
            }
        }
        else /* the tx failed or we timed out */
        {
            macerrno = CSM_ERR_NVMEMUPD_TXFAIL;
            retval = -1;
            goto done_exit;
        }
    }

done_exit:
#ifdef NVMEM_FUNCS
    nvmemupd_macops->dbg.pr_ser("-%s (retval=0x%X)\r\n", __FUNCTION__,retval);
#endif //NVMEM_FUNCS
    return retval;
}

/*
  nvmemupd_wr_nv

  Decription
  local function that handles writing nv memory
  Note that this function performs buffering with proper page sizes to avoid
  thrashing nv memory

  NOTES:
  1) this function does not bounds check - that must be done prior to calling!
  2) nvmemupd_wr_flush() mush be called at the very end to flush the write
     buffer.

  Historical note
  This function is derived from the oemcfg_local_write in oemcfg.c

  Returns on success
  0 - successful write

  Returns on failure
  -1 - failed to write nv memory
*/
static int nvmemupd_wr_nv(unsigned char* data, unsigned int abs_addr,
                                    unsigned int bytelen, unsigned int nv_update_ctl)
{
  int retval = 0, tmpret = 0;
  unsigned int data_byte_idx = 0, x = 0;
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s abs_addr=0x%x data=0x%x\r\n",
                               __FUNCTION__, abs_addr, data);
#endif //NVMEM_FUNCS

  for(data_byte_idx = 0; data_byte_idx < bytelen; )
  {
    unsigned int nvpage = 0, pagebyteoff = 0, page_wr_bytes = 0;

    /*setup current nv page */
//    nvpage  = (abs_addr & BOARD_NV_PAGE_MASK);
    nvpage  = (abs_addr / BOARD_NV_WR_SIZE_BYTES) * BOARD_NV_WR_SIZE_BYTES;
    /* offset to write, within the curent page */
//    pagebyteoff = (abs_addr & BOARD_NV_BYTE_MASK);	  
    pagebyteoff = (abs_addr % BOARD_NV_WR_SIZE_BYTES);

    /* setup the number of bytes we need to write to the current page */
    page_wr_bytes = BOARD_NV_WR_SIZE_BYTES - pagebyteoff;
    if((bytelen - data_byte_idx) < page_wr_bytes)
    {
      /* need to adjust down from max */
      page_wr_bytes = (bytelen - data_byte_idx);
    }

    /* do we need valid page data in the write buffer? */
    if(wr_mgmt.page_data_valid == NVMEMUPD_PAGE_INVALID)
    {
      wr_mgmt.page_addr = nvpage;
      /* page data not valid - pull page data into buffer */
      tmpret = nvmemupd_macops->cpu.rd_nv(wr_mgmt.page_addr,
                                          wr_mgmt.buff,
                                          BOARD_NV_WR_SIZE_BYTES);
      if(tmpret != 0)
      {
        retval = -1;
        /* don't override macerrno*/
        goto done_exit;
      }
      wr_mgmt.page_data_valid = NVMEMUPD_PAGE_VALID;
    }

    /* at this point we know that the page data in wr_mgmt IS valid
       but we need to check if its the right page*/
    if(wr_mgmt.page_addr != nvpage)
    {
      /* a different page is in the buffer - it must be flushed */
      tmpret = nvmemupd_wr_flush(nv_update_ctl);
      if(tmpret != 0)
      {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
      }

      /* set to desired page and pull in */
      wr_mgmt.page_addr = nvpage;
      tmpret = nvmemupd_macops->cpu.rd_nv(wr_mgmt.page_addr,
                                          wr_mgmt.buff,
                                          BOARD_NV_WR_SIZE_BYTES);
      if(tmpret != 0)
      {
        retval = -1;
        /* don't override macerrno*/
        goto done_exit;
      }
      wr_mgmt.page_data_valid = NVMEMUPD_PAGE_VALID;
    }

    /* now write the caller bytes to the current page *buffer* */
    for(x = 0; x < page_wr_bytes; x++)
    {
      wr_mgmt.buff[pagebyteoff + x] = *(data + data_byte_idx + x);
    }

    /* update the main address and counter values */
    abs_addr+=page_wr_bytes;
    data_byte_idx += page_wr_bytes;

  } /* while(wr_bytes > 0)*/

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS
  return retval;
}

/*
  nvmemupd_wr_flush
  Flush function - flushes current wr_mgmt buffer to nv memory

  Returns
  0 on success
  -1 on critical error, macerrno set appropriately
*/
static int nvmemupd_wr_flush(unsigned int nv_update_ctl)
{
  int retval = 0, tmpret = 0;
  unsigned int x;

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS


  if(wr_mgmt.page_data_valid == NVMEMUPD_PAGE_INVALID)
  {
    /* nothing to flush - no error, exit now */
    retval = 0;
    goto done_exit;
  }

#ifdef NVMEM_DBG_TESTMODE
  /* test mode is forced - don't actually write to nv mem */

  /* just output a message to serial beucase this is a test mode build! */
  nvmemupd_macops->dbg.pr_ser("%s, TEST MODE ONLY BUILD : FLUSH NV\r\n",
                              __FUNCTION__);
  nvmemupd_macops->dbg.pr_ser(" page_addr,0x%X,len,0x%X,data follows:\r\n",
                              wr_mgmt.page_addr, BOARD_NV_WR_SIZE_BYTES);
  nvmemupd_macops->dbg.dmphex((const char*)wr_mgmt.buff,
                              BOARD_NV_WR_SIZE_BYTES);
  retval = 0;
  goto done_exit;
#endif //NVMEM_DBG_TESTMODE

  /* unlock the boot sector at the last moment if:
     1) The address is a bootloader address &&
	 2) The boot sector is currently locked &&
	 3) The NV Update Control register unlock-pattern matches*/
  if((nvmemupd_macops->cpu.is_val_ptr((unsigned char *)wr_mgmt.page_addr, CPUSPEC_PTRTYPE_NV_BL) == 1) &&
	  boot_sector_locked &&
	  (MAC_NV_UPDATE_CONTROL_GET_UNLOCK_SECTOR_0(nv_update_ctl) == 
	  MAC_NV_UPDATE_CONTROL_UNLOCK_SECT0_PATTERN))
  {
	  nvmemupd_macops->cpu.unlock_sector(BOARD_NV_BOOT_SECTOR);
	  boot_sector_locked = 0;
  }

  /* need to write the data wholesale via the lower level nv routines */
  tmpret = nvmemupd_macops->cpu.wr_nv(wr_mgmt.page_addr,
                                      wr_mgmt.buff,
                                      BOARD_NV_WR_SIZE_BYTES);
  if(tmpret != 0)
  {
      /* set macerrno if it is not set already */
      if(macerrno == MACERR_SUCCESS)
      {
          macerrno = CSM_ERR_NVMEMUPD_NVFLUSH;
      }
      retval = -1;
      goto done_exit;
  }

  /* now verify the write - by checking everybyte in the buffer with what
     in in nv */
  for(x = 0; x < BOARD_NV_WR_SIZE_BYTES; x++)
  {
    if ( (*(unsigned char*)(wr_mgmt.page_addr + x)) != wr_mgmt.buff[x] )
    {
      /* BAD - write verification failed! */
      macerrno = CSM_ERR_NVMEMUPD_WRVERFAIL;
      retval = -1;
      goto done_exit;
    }
  }

  /* now - indicate that our write management page data is invalid */
  wr_mgmt.page_data_valid = NVMEMUPD_PAGE_INVALID;
  wr_mgmt.page_addr = 0;

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS
  return retval;
}


/*
  nvmemupd_bzero

  Decription
  local utility function to zero a buffer

  Returns on success
  0 - the memory range has been zeroed

  Returns on failure
  -1 - the memory range is invalid!
*/
static int nvmemupd_bzero(void* zbuff, unsigned int len)
{
  int retval = 0;
  unsigned int x;
  unsigned char* zaddr = (unsigned char*)zbuff;
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* first - check memory range */
  for (x = 0; x < len; x++)
  {
    if(nvmemupd_macops->cpu.is_val_ptr((zaddr + x),CPUSPEC_PTRTYPE_RAM) != 1)
    {
      retval = -1;
      macerrno = CSM_ERR_NVMEMUPD_INT_MEMBNDS;
      goto done_exit;
    }
  }

  /* if we get here we are good to zero the memory */
  for (x = 0; x < len; x++)
  {
    *(zaddr + x) = 0x0;
  }

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s (retval=0x%X)\r\n", __FUNCTION__,retval);
#endif //NVMEM_FUNCS
  return retval;
}

/*
  nvmemupd_memcpy
  memcpy like routine - ram based and performs sanity checks prior to copy

  Returns on success
  0 - the memory was copied

  Returns on failure
  -1 - the memory range failed sanity check
*/
static int nvmemupd_memcpy(void* to, void* from, unsigned int len)
{
  int retval = 0;
  unsigned int x;
  unsigned char* toaddr = (unsigned char*)to;
  unsigned char* fromaddr = (unsigned char*)from;
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* check "to" range */
  for (x = 0; x < len; x++)
  {
    if(nvmemupd_macops->cpu.is_val_ptr((toaddr + x),CPUSPEC_PTRTYPE_RAM) != 1)
    {
      retval = -1;
      macerrno = CSM_ERR_NVMEMUPD_INT_MEMBNDS;
      goto done_exit;
    }
  }

  /* check "from" range */
  for (x = 0; x < len; x++)
  {
    if(nvmemupd_macops->cpu.is_val_ptr((fromaddr + x),CPUSPEC_PTRTYPE_RAM) != 1)
    {
      retval = -1;
      macerrno = CSM_ERR_NVMEMUPD_INT_MEMBNDS;
      goto done_exit;
    }
  }

  /* if we get here we are good to copy */
  for (x = 0; x < len; x++)
  {
    *(toaddr + x) = *(fromaddr + x);
  }

done_exit:
#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s (retval=0x%X)\r\n", __FUNCTION__,retval);
#endif //NVMEM_FUNCS
  return retval;
}

/*
  nvmemupd_chk_ticks
  Checks to see if the specified number of ticks has passed since the specified
  low level timer value

  Note that <= 0xFFFFFFFF ticks should have passed between each call.

  Returns
  0 - ticks has not passed.
  1 - ticks has passed

*/
static int nvmemupd_chk_ticks(unsigned int lltimer, unsigned int ticks)
{
  int retval = 0;
  unsigned int llcurr = 0;
  unsigned int numticks = 0;

  /* get current ticks */
  nvmemupd_macops->cpu.get_lltimer(&llcurr);

  if(llcurr >= lltimer)
  {
    /* no wrap */
    numticks = llcurr - lltimer;
  }
  else
  {
    numticks = (0 - lltimer) + llcurr;
  }

  /* now check */
  if(numticks >= ticks)
  {
    retval = 1;
  }
  else
  {
    retval = 0;
  }

  return retval;
}

#ifdef NVMEM_DBG_TESTMODE
#ifdef NVMEM_DBG_PKTS
/*
  nvmemupd_dmp_pkt

  utility functoin to dump mnvmem packets to debug serial.
*/
static void nvmemupd_dmp_pkt(unsigned char* pktbuff)
{
  struct nvmempkt_common_hdr* hdr;
  struct nvmempkt_upd_range*    updrange;

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS

  /* setup the pointers - all point to start of pktbuff...*/
  hdr      = (struct nvmempkt_common_hdr*)   pktbuff;
  updrange = (struct nvmempkt_upd_range*)    pktbuff;

  /* dump header */
  nvmemupd_macops->dbg.pr_ser("dmp_hdr,magic,0x%X,cmd,0x%X,pkt_len,0x%X,res0,0x%X\r\n",
                              (unsigned int)hdr->magic,(unsigned int)hdr->cmd,
                              (unsigned int)hdr->pkt_len,(unsigned int)hdr->res0);

  /* dump packet specific portion*/
  switch(hdr->cmd)
  {
  case NVMEMUPD_CMD_UPD_RANGE:
    nvmemupd_macops->dbg.pr_ser("dmp_upd_range,abs_addr,0x%X,crc,0x%X,flags,0x%X\r\n",
                                updrange->abs_addr,updrange->crc,updrange->flags);
    nvmemupd_macops->dbg.pr_ser("dmp_upd_range_hex_dump_start\r\n");
    nvmemupd_macops->dbg.dmphex((const char*)updrange->upd_data,
                                NVMEMPKT_LEN_UPD_RANGE_DATA(updrange->cmn.pkt_len,
                                                            ((updrange->flags >> 1) & 0x3)));
    nvmemupd_macops->dbg.pr_ser("dmp_upd_range_hex_dump_end\r\n");
    break;

  case NVMEMUPD_CMD_UPD_COMPLETE:
    nvmemupd_macops->dbg.pr_ser("dmp_upd_complete,received,no_fields\r\n");
    break;

  default:
    nvmemupd_macops->dbg.pr_ser("pkt_dump,unknown_type,hex_dump_start\r\n");
    nvmemupd_macops->dbg.dmphex((const char*)pktbuff, NVMEMPKT_FULL_BYTE_LEN(hdr->pkt_len));
    nvmemupd_macops->dbg.pr_ser("pkt_dump,unknown_type,hex_dump_end\r\n");
    break;
  }

#ifdef NVMEM_FUNCS
  nvmemupd_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //NVMEM_FUNCS
}
#endif //NVMEM_DBG_PKTS
#endif //NVMEM_DBG_TESTMODE

