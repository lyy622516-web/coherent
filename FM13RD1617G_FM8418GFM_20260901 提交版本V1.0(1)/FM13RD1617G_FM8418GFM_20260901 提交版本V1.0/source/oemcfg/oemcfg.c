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
#include "flash.h"

/* special externs defined by the linker to tell this code
   where the OEM configuration area resides in the address space
   See also the link script - at91SAM7S256_NoRemap.xcl */
//unsigned int OEMCFGSTART;
//unsigned int OEMCFGLEN;

/* base address - page aligned */
static unsigned int oemcfg_baseaddr = OEMCFGSTART;
/* length in bytes of the area */
static unsigned int oemcfg_len      = OEMCFGLEN;

/* our access management struct (includes the raw buffer and other pointers)
   - this module uses a single management struct w/buffer for writes to
     non volatile memory - see oemcfg_local_write*/
#ifndef BOOT_LOADER
static struct oemcfg_acc_mgmt wr_mgmt;
#endif

/* this is used for page header sanity checks */
static struct oemcfg_page_hdr pghdr_sanity;

/* local pointer to mac ops */
static struct macops* oemcfg_macops;

/* LOCAL function prototypes */
#ifndef BOOT_LOADER
static int oemcfg_handle_write(void);
#endif
static int oemcfg_handle_read(void);
#ifndef BOOT_LOADER
static int oemcfg_local_write(unsigned int addr, unsigned int data);
#endif
static int oemcfg_local_read(unsigned int addr, unsigned int* data);
#ifndef BOOT_LOADER
static int oemcfg_flush(void);
static int oemcfg_format(unsigned int magickey);
static int oemcfg_get_nv_ptr(unsigned int oemcfgaddr,READONLYPTR* nvptr);
static int oemcfg_initialization(unsigned int magickey, oemInitializationConfiguration_t configuration);
static int oemcfg_wrusbstrdesc(unsigned int oemcfgbase, const char* str, unsigned int len);
static int oemcfg_handle_oemstring_read(void);
static int oemcfg_handle_oemstring_write(void);
#endif

/* Null Serial Number String for invalid formatted string or invalid length strings */
static char nullString[12] = { 12, 3, '_', 0, 'n', 0, 'u', 0, 'l', 0, 'l', 0 };

/*
  oemaddr_to_nvoff
  Utility fucntion to convert from an "OEM" word address to a
  physical byte offset using various OEM configuration page / offset / size
  defines - this essentially maps a contiguous "oem address range" to a
  discontiguous nv memory address rage. ...Discontiguous because each nv mem
  page contains a header that we add..that is not actual oem config data.

  Note bounds checking or error detection is NOT done in here - this is just basic
  address math

  Returns:  nv memory address offset in bytes - aligned to OEMCFG_WORD_SIZE
*/
static inline
unsigned int oemaddr_to_nvoff(unsigned int oemaddr)
{
    unsigned int page = 0, physoff = 0, wordoff = 0;

    /* convert to bytes */
    oemaddr*=OEMCFG_WORD_SIZE;

    /* calc word offset within a page */
    wordoff = oemaddr % OEMCFG_BYTES_PER_PAGE;

    /* calc page */
    page = oemaddr / OEMCFG_BYTES_PER_PAGE;

    /* calc phys offset */
    physoff = (page * OEMCFG_BYTES_PER_PAGE) +
              OEMCFG_PAGE_HDR_SIZE +
              (OEMCFG_PAGE_HDR_SIZE * page) +
              wordoff;

    return physoff;
}

/*
  sanity_chk_pagehdr
  reads the page header and checks that it is valid

  Returns on success:
  0 - good page header

  Returns on failure:
  -1 - bad header
*/
static inline
int sanity_chk_pagehdr(unsigned int pageaddr)
{
    int retval = 0;

    /* read in the page header */
    if(oemcfg_macops->cpu.rd_nv((oemcfg_baseaddr + pageaddr),
                                (unsigned char*)&pghdr_sanity,
                                sizeof(struct oemcfg_page_hdr)) != 0)
    {
        /* don't override macerrno */
        retval = -1;
        goto done_exit;
    }

    /* now check the values */
    if((OEMCFG_PAGE_GET_MAGIC(pghdr_sanity) != OEMCFG_MAGIC) ||
            (OEMCFG_PAGE_GET_VER(pghdr_sanity)    < OEMCFG_VER) )
    {
#ifdef OEMCFG_HDRSANITY
        oemcfg_macops->dbg.pr_ser("page header sanity check failed for oem cfg page %d (formatted?)\r\n",
                                  pageaddr);
#endif //OEMCFG_HDRSANITY
        retval = -1;
        macerrno = IO_OEMCFG_FORMAT;
	     //oemcfg_macops->oemcfg.format(OEMCFG_MAGIC_FORMAT_KEY);//重新格式化
        //retval |= handle_CMD_FORMAT_OEM();
        goto done_exit;
    }

done_exit:
    return retval;
}


/*
  oemcfg_init

  Description:
  Initializes the oem configuration module

  Returns on Success:
  0

  Returns on Error:
  -1
*/

int oemcfg_init(struct macops* themacops)
{
    int retval = 0;   
#ifndef BOOT_LOADER
    unsigned int oemdata;
#endif

    oemcfg_macops = themacops;
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    /* setup the oem config ops functions */
#ifndef BOOT_LOADER
    oemcfg_macops->oemcfg.handle_write = oemcfg_handle_write;
#endif
    oemcfg_macops->oemcfg.handle_read = oemcfg_handle_read;
#ifndef BOOT_LOADER
    oemcfg_macops->oemcfg.local_write = oemcfg_local_write;
#endif
    oemcfg_macops->oemcfg.local_read = oemcfg_local_read;
#ifndef BOOT_LOADER
    oemcfg_macops->oemcfg.flush = oemcfg_flush;
    oemcfg_macops->oemcfg.format = oemcfg_format;
    oemcfg_macops->oemcfg.get_nv_ptr = oemcfg_get_nv_ptr;
    oemcfg_macops->oemcfg.initialization = oemcfg_initialization;
    oemcfg_macops->oemcfg.wrusbstrdesc = oemcfg_wrusbstrdesc;
    oemcfg_macops->oemcfg.handle_oemstring_write = oemcfg_handle_oemstring_write;
    oemcfg_macops->oemcfg.handle_oemstring_read = oemcfg_handle_oemstring_read;

    /* setup write management data struct */
    wr_mgmt.page_addr = 0;
    wr_mgmt.page_data_valid = OEMCFG_ACCMGMT_PAGE_INVALID;
    wr_mgmt.page_hdr = (struct oemcfg_page_hdr*)wr_mgmt.buff;
    wr_mgmt.poemwords = (unsigned int*)wr_mgmt.buff;
    memset(wr_mgmt.buff, 0x0, BOARD_NV_WR_SIZE_BYTES);

#ifdef OEMCFG_ADDRS
    /* for now, output some information about OEM configuration area location*/
    /* FYI - this data aborts - these symbols are not being accessed correctly */
    oemcfg_macops->dbg.pr_ser("oemcfg_baseaddr = 0x%x\r\n",oemcfg_baseaddr);
    oemcfg_macops->dbg.pr_ser("oemcfg_len   = 0x%x\r\n",oemcfg_len);
#endif //OEMCFG_ADDRS

    //0xee,0xfe,0xfe,0xff,0x11,0x01,0x01,0x00 ETSI
    //0xee,0xff,0xfe,0xff,0x11,0x01,0x01,0x00 FCC
//    uint8_t buff_temp[8] = {0xee,0xff,0xff,0xff,0x11,0x00,0x00,0x00};
	uint8_t buff_temp[8] = {0xde,0xff,0xff,0xff,0x21,0x00,0x00,0x00};	//hostif->2
    uint32_t temp_word = FLASH_ReadWord(OEMCFG_AUTO_INIT_1);
    oemcfg_macops->dbg.pr_ser("temp_word = %x\r\n", temp_word);
	if(temp_word == 0 || temp_word == 0xFFFFFFFF)
    {
        FLASH_Write(OEMCFG_AUTO_INIT_1, (uint32_t *)buff_temp, 2);
	    oemcfg_macops->oemcfg.local_write(OEMCFGADDR_LED_BEEP_AVAIL,led_beep_flag);
        oemcfg_macops->oemcfg.flush();
    }
    oemcfg_macops->oemcfg.local_read(OEMCFGADDR_LED_BEEP_AVAIL,&led_beep_flag);
    oemcfg_macops->oemcfg.local_read(OEMCFGADDR_OEM_VERSION,&hw_ver_flag);
    oemcfg_macops->oemcfg.local_read(OEMCFGADDR_WATCH_DOG,&watch_dog_flag);	
    oemcfg_macops->oemcfg.local_read(OEMCFGADDR_RIP_CFG,&rip_cfg);
    oemcfg_macops->oemcfg.local_read(OEMCFGADDR_RUN_MODE,&run_mode_cfg);
    
    if(rip_cfg == 0)//默认是RIP_DIS_7383
    {
       rip_cfg = (1<<4);//RIP_DIS_7383
       oemcfg_macops->oemcfg.local_write(OEMCFGADDR_RIP_CFG,rip_cfg);
       oemcfg_macops->oemcfg.flush(); 
    }
#ifdef WATCH_DOG_EN
    if(watch_dog_flag)
        IWDG_Configuration();
#endif
    oemcfg_macops->cpu.beep_ctrl(OFF, 3, 0);
    oemcfg_macops->cpu.beep_ctrl(ON, 3, 10);
    /* Check if OEM is formatted */
    if(oemcfg_macops->oemcfg.local_read(0,&oemdata) != 0)
    {
        /* If OEM is not formatted, auto attempt auto init sequence */
        if (macerrno == IO_OEMCFG_FORMAT)
        {
            unsigned int *nvptr1;
            unsigned int *nvptr2;
            int initRetval = 0;
            oemInitializationConfiguration_t oemInitConfig;

            nvptr1 = (unsigned int*)OEMCFG_AUTO_INIT_1;
            nvptr2 = (unsigned int*)OEMCFG_AUTO_INIT_2;

            /* Check if the two values are complements of each other */
            if ( *nvptr1 == ~(*nvptr2) )
            {
                oemcfg_macops->dbg.pr_ser("Attempt Auto OEM Configuration [%X,%X]\r\n", *nvptr1,*nvptr2);

                oemInitConfig.raw = *nvptr2;
                if ( oemInitConfig.fld.enable )
                {
                    initRetval = oemcfg_macops->oemcfg.initialization(OEMCFG_MAGIC_FORMAT_KEY,oemInitConfig);

                    if ( initRetval == 0 )
                    {
                        macerrno = MACERR_SUCCESS;
                        retval = 0;
                    }
                    else
                    {
                        retval = initRetval;
                    }
                }

                if ( retval != 0 )
                {
                    oemcfg_macops->dbg.pr_ser("Auto OEM Configuration Failed\r\n");
                }
            }
        }
    }
#endif

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

/*
  oemcfg_usbdesc_init

  Description:
  Initializes the oem usb descriptor data

  Returns on Success:
  0

  Returns on Error:
  -1
*/
int oemcfg_usbdesc_init(struct macops* themacops)
{
    int retval = 0;
    unsigned int oemdata;
#ifndef BOOT_LOADER
    unsigned int oemaddress_mfg;
    unsigned int oemaddress_prod;
#endif
    unsigned int oemaddress_serial;
    unsigned char* stringPtr;

    oemcfg_macops = themacops;
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    /* Get OEM USB data */
#ifndef BOOT_LOADER
    oemaddress_mfg = OEMCFGADDR_MFG_NAME_HEADER;
    oemaddress_prod = OEMCFGADDR_PROD_NAME_HEADER;
#endif
    oemaddress_serial = OEMCFGADDR_SERIAL_NUM_HEADER;

    for ( int index = 0; index < OEM_STRING_MAX_OEM_WORDS; index++ )
    {
#ifndef BOOT_LOADER
        retval |= oemcfg_macops->oemcfg.local_read(oemaddress_mfg++,&oemdata);
        oemcfg_macops->cpu.memcpy( &oemcfg_macops->oemcfg.mfg_name[index*4], &oemdata, 4, CPU_MEMCPY_NOCHECK );

        retval |= oemcfg_macops->oemcfg.local_read(oemaddress_prod++,&oemdata);
        oemcfg_macops->cpu.memcpy( &oemcfg_macops->oemcfg.prod_name[index*4], &oemdata, 4, CPU_MEMCPY_NOCHECK );
#endif

        retval |= oemcfg_macops->oemcfg.local_read(oemaddress_serial++,&oemdata);
        oemcfg_macops->cpu.memcpy( &oemcfg_macops->oemcfg.serial_num[index*4], &oemdata, 4, CPU_MEMCPY_NOCHECK );
    }

#ifndef BOOT_LOADER
    stringPtr = &oemcfg_macops->oemcfg.mfg_name[0];
    if ( stringPtr[0] == 0 || stringPtr[0] > OEM_STRING_MAX_BUFFER || stringPtr[1] != 3 )
    {
        oemcfg_macops->dbg.pr_ser("ERROR: Invalid MFG_NAME OEM String [%d,%d]\r\n", stringPtr[0], stringPtr[1]);
        oemcfg_macops->cpu.memcpy( stringPtr, &nullString[0], nullString[0], CPU_MEMCPY_NOCHECK );
        retval |= -1;
    }

    stringPtr = &oemcfg_macops->oemcfg.prod_name[0];
    if ( stringPtr[0] == 0 || stringPtr[0] > OEM_STRING_MAX_BUFFER || stringPtr[1] != 3 )
    {
        oemcfg_macops->dbg.pr_ser("ERROR: Invalid PROD_NAME OEM String [%d,%d]\r\n", stringPtr[0], stringPtr[1]);
        oemcfg_macops->cpu.memcpy( stringPtr, &nullString[0], nullString[0], CPU_MEMCPY_NOCHECK );
        retval |= -1;
    }
#endif

    stringPtr = &oemcfg_macops->oemcfg.serial_num[0];
    if ( stringPtr[0] == 0 || stringPtr[0] > OEM_STRING_MAX_BUFFER || stringPtr[1] != 3 )
    {
#ifndef BOOT_LOADER
        oemcfg_macops->dbg.pr_ser("ERROR: Invalid SERIAL_NUM OEM String [%d,%d]\r\n", stringPtr[0], stringPtr[1]);
#endif
        oemcfg_macops->cpu.memcpy( stringPtr, &nullString[0], nullString[0], CPU_MEMCPY_NOCHECK );
        retval |= -1;
    }

#ifndef BOOT_LOADER
    retval |= oemcfg_macops->oemcfg.local_read(OEMCFGADDR_USB_VID, &oemcfg_macops->oemcfg.usb_vid);

    retval |= oemcfg_macops->oemcfg.local_read(OEMCFGADDR_USB_PID, &oemcfg_macops->oemcfg.usb_pid);
#endif

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

#ifndef BOOT_LOADER
/*
  oemcfg_get_nv_ptr

  Description:
  Returns a real NV memory pointer to the specific oemcfgaddr.

  NOTE - this pointer should only
  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_get_nv_ptr(unsigned int oemcfgaddr,
                             READONLYPTR* nvptr)
{
    int retval = 0;
    unsigned int nvoffset;

    /* bounds checking the addr */
    if(oemcfgaddr > OEMCFGADDR_LAST)
    {
        retval = -1;
        macerrno = IO_OEMCFG_ADDR_BOUNDS;
        goto done_exit;
    }

    /* get the NV memory offset for the callers oem cfg word addr */
    nvoffset = oemaddr_to_nvoff(oemcfgaddr);

    /* sanity check to make sure we don't go outside
       our OEM area limitations */
    if((oemcfg_baseaddr + nvoffset) > (oemcfg_baseaddr + oemcfg_len))
    {
        retval = -1;
        macerrno = IO_OEMCFG_NV_BOUNDS;
        goto done_exit;
    }

    /* sanity check the page header */
//	if(sanity_chk_pagehdr((nvoffset & BOARD_NV_PAGE_MASK))
    if(sanity_chk_pagehdr((nvoffset / BOARD_NV_WR_SIZE_BYTES)* BOARD_NV_WR_SIZE_BYTES)
            != 0)
    {
        retval = -1;
        /* no need to override macerrno */
        goto done_exit;
    }

    /* ok - all seems good - setup caller's pointer */
    *nvptr = (READONLYPTR)(oemcfg_baseaddr + nvoffset);

done_exit:
    return retval;
}

/*
  oemcfg_handle_write

  Description:
  WROEM command handler

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_handle_write(void)
{
    int retval = 0, tmpret = 0;
    unsigned int hst_oem_addr = 0, hst_oem_data = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    /* pull in the HST_OEM_ADDR reg */
    tmpret = oemcfg_macops->hostif.loc_rd_reg(HST_OEM_ADDR, &hst_oem_addr);
    if(tmpret != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

    /* pull in the HST_OEM_DATA reg */
    tmpret = oemcfg_macops->hostif.loc_rd_reg(HST_OEM_DATA, &hst_oem_data);
    if(tmpret != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

#ifdef OEMCFG_WRITES
    oemcfg_macops->dbg.pr_ser("WROEM handler addr=0x%x data=0x%x\r\n",
                              hst_oem_addr,
                              hst_oem_data);
#endif //OEMCFG_WRITES

    /* now call the local write function*/
    tmpret = oemcfg_local_write(hst_oem_addr, hst_oem_data);
    if(tmpret != 0)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}
#endif

/*
  oemcfg_handle_read

  Description:
  RDOEM command handler

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_handle_read(void)
{
    int retval = 0, tmpret = 0;
    unsigned int hst_oem_addr = 0, txlen = 0;
    struct hostpkt_oemcfg_read rdpkt;
    struct hostif_txflags txflags;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    /* pull in the HST_OEM_ADDR reg */
    tmpret = oemcfg_macops->hostif.loc_rd_reg(HST_OEM_ADDR, &hst_oem_addr);
    if(tmpret != HOSTIF_IO_OK)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }

#ifdef OEMCFG_READS
    oemcfg_macops->dbg.pr_ser("RDOEM handler addr=0x%x\r\n", hst_oem_addr);
#endif //OEMCFG_READS

    /* now setup the oem config read packet */
    rdpkt.cmn.pkt_ver  = RFID_PACKET_VER_OEMCFG_READ;
    rdpkt.cmn.flags    = 0;
    rdpkt.cmn.pkt_type = RFID_PACKET_TYPE_OEMCFG_READ;
    rdpkt.cmn.pkt_len  = RFID_PACKET_LEN_OEMCFG_READ;
    rdpkt.addr = hst_oem_addr;
    rdpkt.data = 0;

    /* now read the data */
    tmpret = oemcfg_local_read(rdpkt.addr, &rdpkt.data);
    if(tmpret != 0)
    {
        retval = -1;
        /* don't overide macerrno */
        goto done_exit;
    }

    /* now transmit the packet */
    txlen = RFID_PACKET_FULL_BYTE_LEN(rdpkt.cmn.pkt_len);
    txflags.flags = HOSTTX_NONE;
    if(oemcfg_macops->hostif.tx((unsigned char*)&rdpkt, &txlen, &txflags) !=
            HOSTIF_IO_OK)
    {
        /* critical error - don't override macerrno*/
        retval = -1;
        goto done_exit;
    }

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

#ifndef BOOT_LOADER
/*
  oemcfg_local_write

  Description:
  Write the specified OEM configuration word.
  This function actually implements write buffering and then
  makes appropriate calls to the underlying cpuspec.c functions

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_local_write(unsigned int addr, unsigned int data)
{
    int retval = 0, tmpret = 0;
    unsigned int nvoffset = 0, nvpage = 0, wordoff = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s addr=0x%x data=0x%x\r\n",
                              __FUNCTION__, addr, data);
#endif //OEMCFG_FUNCS

    /* bounds checking the addr */
    if(addr > OEMCFGADDR_LAST)
    {
        retval = -1;
        macerrno = IO_OEMCFG_ADDR_BOUNDS;
        goto done_exit;
    }

    /* get the NV memory offset for the callers oem cfg word addr */
    nvoffset = oemaddr_to_nvoff(addr);

    /* sanity check to make sure we don't go outside
       our OEM area limitations */
    if((oemcfg_baseaddr + nvoffset) > (oemcfg_baseaddr + oemcfg_len))
    {
        retval = -1;
        macerrno = IO_OEMCFG_NV_BOUNDS;
        goto done_exit;
    }

    /* setup page and word offset values */
//  nvpage  = (nvoffset & BOARD_NV_PAGE_MASK);
//  wordoff = (nvoffset & BOARD_NV_BYTE_MASK)/OEMCFG_WORD_SIZE;
    nvpage  = (nvoffset / BOARD_NV_WR_SIZE_BYTES) * BOARD_NV_WR_SIZE_BYTES;
    wordoff = (nvoffset % BOARD_NV_WR_SIZE_BYTES) / OEMCFG_WORD_SIZE;

#ifdef OEMCFG_WRITES
    oemcfg_macops->dbg.pr_ser("nvaddr=0x%x nvpage=0x%x wordoff=0x%x\r\n",
                              (oemcfg_baseaddr+nvoffset), nvpage, wordoff);
#endif //OEMCFG_WRITES

    /* sanity check the page header - detects corruption*/
    if(sanity_chk_pagehdr(nvpage) != 0)
    {
        retval = -1;
        /* not need to override macerrno */
        goto done_exit;
    }

    if(wr_mgmt.page_data_valid == OEMCFG_ACCMGMT_PAGE_INVALID)
    {
        wr_mgmt.page_addr = nvpage;
        /* page data not valid - pull in the required page data */
        tmpret = oemcfg_macops->cpu.rd_nv((oemcfg_baseaddr + wr_mgmt.page_addr),
                                          wr_mgmt.buff,
                                          BOARD_NV_WR_SIZE_BYTES);
        if(tmpret != 0)
        {
            retval = -1;
            /* don't override macerrno*/
            goto done_exit;
        }
        wr_mgmt.page_data_valid = OEMCFG_ACCMGMT_PAGE_VALID;
    }

    /* at this point we know that the page data in wr_mgmt IS valid
       if its not our page - flush and get the right one */
    if(wr_mgmt.page_addr != nvpage)
    {
        tmpret = oemcfg_flush();
        if(tmpret != 0)
        {
            retval = -1;
            /* don't override macerrno */
            goto done_exit;
        }

        /* --yes I know this is a repeat of the block above
           ..I'll put it in a function some day*/
        wr_mgmt.page_addr = nvpage;
        /* page data not valid - pull in the required page data */
        tmpret = oemcfg_macops->cpu.rd_nv((oemcfg_baseaddr + wr_mgmt.page_addr),
                                          wr_mgmt.buff,
                                          BOARD_NV_WR_SIZE_BYTES);
        if(tmpret != 0)
        {
            retval = -1;
            /* don't override macerrno*/
            goto done_exit;
        }
        wr_mgmt.page_data_valid = OEMCFG_ACCMGMT_PAGE_VALID;
    }

    /* now we can write caller's data to the page buffer
       - note that oemcfg_flush() is also called from the EXEC state handler
         function in pre_exec_proc() in order to maintain data integrity*/
    wr_mgmt.poemwords[wordoff] = data;

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}
#endif

/*
  oemcfg_local_read

  Description:
  Read the specified OEM configuration word

  All reads are currently unbuffered, direct
  flash accesses - this could change in the future.

  Also note that 'addr' is not an absolute flash address, but
  must be one of the OEMCFGADDR_xxx values defined in oemcfg.h

  Reads will cause any pending write data to be flushed.

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_local_read(unsigned int addr, unsigned int* data)
{
    int retval = 0;
#ifndef BOOT_LOADER
    int tmpret = 0;
#endif
    unsigned int nvoffset = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

#ifndef BOOT_LOADER
    /* first - flush pending writes (don't worry its a smart function) */
    tmpret = oemcfg_flush();
    if(tmpret != 0)
    {
        retval = -1;
        /* don't override macerrno */
        goto done_exit;
    }
#endif

    /* bounds checking the addr */
    if(addr > OEMCFGADDR_LAST)
    {
        retval = -1;
        macerrno = IO_OEMCFG_ADDR_BOUNDS;
        goto done_exit;
    }

    /* convert oem address to nv offset */
    nvoffset = oemaddr_to_nvoff(addr);

    /* now - one last sanity check to make sure we don't go outside
       our OEM area limitations */
    if((oemcfg_baseaddr + nvoffset) > (oemcfg_baseaddr + oemcfg_len))
    {
        retval = -1;
        macerrno = IO_OEMCFG_NV_BOUNDS;
        goto done_exit;
    }

//  if(sanity_chk_pagehdr((nvoffset & BOARD_NV_PAGE_MASK))
    if(sanity_chk_pagehdr((nvoffset / BOARD_NV_WR_SIZE_BYTES)* BOARD_NV_WR_SIZE_BYTES)
            != 0)
    {
        retval = -1;
        /* no need to override macerrno */
        goto done_exit;
    }

    /* we just pass it right down to the cpu non-volatile access function*/
    retval = oemcfg_macops->cpu.rd_nv((oemcfg_baseaddr + nvoffset),
                                      (unsigned char*)data,
                                      OEMCFG_WORD_SIZE);

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

#ifndef BOOT_LOADER
/*
  oemcfg_flush

  Description:
  Flush pending write buffers to flash

  Returns on Success:
  0
  Returns on Error:
  -1 and macerrno set appropriately
*/
static int oemcfg_flush(void)
{
    int retval = 0, tmpret = 0;
    unsigned short numwr = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    if(wr_mgmt.page_data_valid == OEMCFG_ACCMGMT_PAGE_INVALID)
    {
        /* nothing to flush - no error, exit now */
        retval = 0;
        goto done_exit;
    }

#ifdef OEMCFG_FLUSHES
    oemcfg_macops->dbg.pr_ser("%s flushing page 0x%x\r\n",
                              __FUNCTION__, (oemcfg_baseaddr + wr_mgmt.page_addr));
#endif //OEMCFG_FLUSHES

    /* increment the page header's num_wr field */
    numwr = wr_mgmt.page_hdr->res_numwr;
    numwr++;
    OEMCFG_PAGE_SET_NUMWR(wr_mgmt.page_hdr->res_numwr, numwr);

    /* need to write the data wholesale via the lower level nv routines */
    tmpret = oemcfg_macops->cpu.wr_nv((oemcfg_baseaddr + wr_mgmt.page_addr),
                                      wr_mgmt.buff,
                                      BOARD_NV_WR_SIZE_BYTES);
    if(tmpret != 0)
    {
        retval = -1;
        macerrno = IO_OEMCFG_FLUSH;
        goto done_exit;
    }

    /* now - indicate that our write management page data is invalid */
    wr_mgmt.page_data_valid = OEMCFG_ACCMGMT_PAGE_INVALID;
    wr_mgmt.page_addr = 0;

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

/*
  oemcfg_format

  Description:
  Formats the OEM configuration area of flash - destroying
  all contents and writing new page headers to the start
  of each nv mem page.

  Caller must pass in OEMCFG_MAGIC_FORMAT_KEY as the 'magickey'
  arg - otherwise -1 is returned and macerrno is set.

  Returns on Success:
  0
  Returns on Error:
  -1 and macerrno set appropriately
*/
static int oemcfg_format(unsigned int magickey)
{
    int retval = 0;
    unsigned int maxpgs = 0;
    int x;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    if(OEMCFG_MAGIC_FORMAT_KEY != magickey)
    {
        retval = -1;
        macerrno = IO_OEMCFG_FMT_KEY;
        goto done_exit;
    }

    /* zero the write buffer */
    for(x = 0; x < BOARD_NV_WR_SIZE_BYTES; x++)
    {
        wr_mgmt.buff[x] = 0x0;
    }
    /* default all the header values */
    wr_mgmt.page_hdr->mag_valid_ver = 0;
    wr_mgmt.page_hdr->res_numwr = 0;

    OEMCFG_PAGE_SET_MAGIC(wr_mgmt.page_hdr->mag_valid_ver, OEMCFG_MAGIC);
    OEMCFG_PAGE_SET_VALID(wr_mgmt.page_hdr->mag_valid_ver, 0);
    OEMCFG_PAGE_SET_VER(wr_mgmt.page_hdr->mag_valid_ver, OEMCFG_VER);
    OEMCFG_PAGE_SET_NUMWR(wr_mgmt.page_hdr->res_numwr, 1);

    /* write an oem configuration header to each page */
    maxpgs = oemcfg_len/BOARD_NV_WR_SIZE_BYTES;
    for ( x = 0 ; x < maxpgs; x++)
    {
        oemcfg_macops->cpu.wr_nv((oemcfg_baseaddr + (x*BOARD_NV_WR_SIZE_BYTES)),
                                 wr_mgmt.buff, BOARD_NV_WR_SIZE_BYTES);
    }

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}




/*
  oemcfg_initialization

  Description:
  Formats the OEM configuration area of flash and sets up the
  initial configuration.

  Caller must pass in OEMCFG_MAGIC_FORMAT_KEY as the 'magickey'
  arg - otherwise -1 is returned and macerrno is set.

  Returns on Success:
  0
  Returns on Error:
  -1 and macerrno set appropriately
*/

static int oemcfg_initialization(unsigned int magickey, oemInitializationConfiguration_t configuration)
{
    int retval = 0;
    char *pUsbStrDescr = NULL;

    if ( (configuration.fld.enable == 0) ||
            (configuration.fld.reserved1 != 0) ||
            (configuration.fld.reserved2 != 0) )
    {
        retval = -1;
        goto done_exit;
    }

    oemcfg_macops->dbg.pr_ser("\r\nBegin OEM Initialization\r\n");

    oemcfg_macops->dbg.pr_ser("Host IF: ");
    switch (configuration.fld.hostif)
    {
    case OEMCFG_PHYS_HOST_IF_USB:
        oemcfg_macops->dbg.pr_ser("USB\r\n");
        break;
    case OEMCFG_PHYS_HOST_IF_UART:
        oemcfg_macops->dbg.pr_ser("UART\r\n");
        break;
	case OEMCFG_PHYS_HOST_IF_AUTO:
		oemcfg_macops->dbg.pr_ser("AUTO\r\n");
        break;
    default:
        oemcfg_macops->dbg.pr_ser("UNKNOWN\r\n");
        retval = -1;
        goto done_exit;
    }

    oemcfg_macops->dbg.pr_ser("Region: ");
    switch (configuration.fld.region)
    {
    case REGION_FCC:
        oemcfg_macops->dbg.pr_ser("FCC\r\n");
        break;
    case REGION_ETSI:
        oemcfg_macops->dbg.pr_ser("ETSI\r\n");
        break;
    case REGION_CHINA_840:
        oemcfg_macops->dbg.pr_ser("REGION_CHINA_840\r\n");
        break;
    case REGION_CHINA_920:
        oemcfg_macops->dbg.pr_ser("REGION_CHINA_920\r\n");
        break;
    case REGION_JAPAN:
        oemcfg_macops->dbg.pr_ser("REGION_FCC_Expand\r\n");
        break;
    case REGION_FCC_EXPAND0:
        oemcfg_macops->dbg.pr_ser("REGION_FCC_Expand\r\n");
        break;
    default:
        oemcfg_macops->dbg.pr_ser("UNKNOWN\r\n");
        retval = -1;
        goto done_exit;
    }

    if (REGION_JAPAN == configuration.fld.region)
    {
        /* LBT option only applies to Japan region */
        oemcfg_macops->dbg.pr_ser("LBT: ");
        switch (configuration.fld.lbt_enable)
        {
        case 1:
            oemcfg_macops->dbg.pr_ser("Enabled\r\n");
            break;
        case 0:
            oemcfg_macops->dbg.pr_ser("Disabled\r\n");
            break;
        default:
            oemcfg_macops->dbg.pr_ser("UNKNOWN\r\n");
            retval = -1;
            goto done_exit;
        }
    }

    oemcfg_macops->dbg.pr_ser("Platform: ");
    switch (configuration.fld.platform)
    {
    case PLATFORM_FM15F366:
        oemcfg_macops->dbg.pr_ser("FMSH FM15F366\r\n");
        break;
    case PLATFORM_FM15F366_A:
        oemcfg_macops->dbg.pr_ser("FMSH FM15F366\r\n");
        break;
    default:
        oemcfg_macops->dbg.pr_ser("UNKNOWN\r\n");
        retval = -1;
        goto done_exit;
    }

    if(oemcfg_macops->oemcfg.format(magickey) != 0)
    {
        oemcfg_macops->dbg.pr_ser("ERROR: format failed, macerrno = 0x%X\r\n",
                                  macerrno);
        retval = -1;
        goto done_exit;
    }

    /* Set Regulatory Region */
    oemcfg_macops->dbg.pr_ser("Regulatory Region Parameter\r\n");
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_REGULATORY_REGION, configuration.fld.region);

    /* Set HostIf */
    oemcfg_macops->dbg.pr_ser("Host IF Parameter\r\n");
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS1,configuration.fld.hostif);

    /* Set Target Platform */
    oemcfg_macops->dbg.pr_ser("Target Platform\r\n");
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS4, configuration.fld.platform);

    // OEMCFGADDR_HW_OPTIONS5
    //    set uart baud_rate
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS5, (DEFAULT_PARITY<<28)|(DEFAULT_STOPBIT<<24)|DEFAULT_BAUD_RATE );

    /* Set Low Power Standby Mode on Boot */
    oemcfg_macops->dbg.pr_ser("Low Power Standby Mode on Boot\r\n");
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_AUTO_LOW_POWER_CONFIG, 0x000000001);

    /* Set USB Parameters */
    oemcfg_macops->dbg.pr_ser("USB Parameters\r\n");
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_USB_VID, 0x00001EF5);

    /* Set PID */
    retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_USB_PID, 0x00000200);

    /* Set String */
    pUsbStrDescr = "FmshSerialNum01";
    retval |= oemcfg_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_SERIAL_NUM, pUsbStrDescr, strlen(pUsbStrDescr));

    pUsbStrDescr = "fmsh RFID";
    retval |= oemcfg_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_MFG_NAME, pUsbStrDescr, strlen(pUsbStrDescr));

    pUsbStrDescr = "HARVEMAC";
    retval |= oemcfg_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_PROD_NAME,  pUsbStrDescr, strlen(pUsbStrDescr));

    /* Populate SIR parameters */
//    oemcfg_macops->dbg.pr_ser("SIR Parameters\r\n");
//    for (unsigned char i = 0; i < NUM_OEMCFG_SIR_ENTRIES; i++)
//    {
//        retval |= oemcfg_macops->oemcfg.local_write(host_platform_formatoem_sjc_defaults[i].address,
//                  host_platform_formatoem_sjc_defaults[i].data     );
//    }

    /* Hardware Platform Options */
    oemcfg_macops->dbg.pr_ser("Hardware Options\r\n");
    if ( configuration.fld.platform == PLATFORM_FM15F366 )
    {
        retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS0, 0x12);//关闭功率检测
        // No hardware options
    }
    else if ( configuration.fld.platform == PLATFORM_FM15F366_A )
    {
        oemcfg_hwopt0_t oem_hwoptions0 = {0};
        oemcfg_hwopt2_t oem_hwoptions2 = {0};
        oemcfg_antavail_t oem_antavail = {0};

        // OEMCFGADDR_HW_OPTIONS0
        //    No Transceiver temperature Sensor
        oem_hwoptions0.format0.xcvr_temp_sense_option = 1;
        //    No Antenna Sense Sensor
        oem_hwoptions0.format0.antenna_res_sense_option = 1;

        //    Enable External DRM filter switching (2)
        oem_hwoptions0.format0.drm_filter_option = 2;

        retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS0, oem_hwoptions0.raw );

        // OEMCFGADDR_HW_OPTIONS2
        //    Enable PA Bias DAC Control
        oem_hwoptions2.format0.pa_current_dac_control = 1;
        retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_HW_OPTIONS2, oem_hwoptions2.raw );

        // OEMCFGADDR_ANT_AVAIL
        //    Only antenna 2 and 3 are not avaiable
        oem_antavail.format0.ant2 = 1;
        oem_antavail.format0.ant3 = 1;
        retval |= oemcfg_macops->oemcfg.local_write(OEMCFGADDR_ANT_AVAIL, oem_antavail.raw );
    }

    /* Populate default LBT parameters */
    if ( (configuration.fld.lbt_enable) && (REGION_JAPAN == configuration.fld.region) )
    {
        const lbt_formatoemdata_t *rftc_lbt_formatoem_defaults;

        oemcfg_macops->dbg.pr_ser("LBT Parameters\r\n");

        rftc_lbt_formatoem_defaults = &rftc_lbt_profile_FM13RD[0];

        for (unsigned char i = 0; 0xFFFFFFFF != rftc_lbt_formatoem_defaults[i].address; i++)
        {
            retval |= oemcfg_macops->oemcfg.local_write(rftc_lbt_formatoem_defaults[i].address,
                      rftc_lbt_formatoem_defaults[i].data);
        }
    }

    /* Flush OEM */
    retval |= oemcfg_macops->oemcfg.flush();

done_exit:

    if ( retval == 0 )
    {
        oemcfg_macops->dbg.pr_ser("OEM Config Initialization Successful\r\n");
    }
    else
    {
        oemcfg_macops->dbg.pr_ser("OEM Config Initialization Failed\r\n");
    }

    return retval;
}


/*
  oemcfg_wrusbstrdesc

  Generic function to write a usb string descriptor to the
  oem configuration area

  Returns on Success:
  0
  Returns on Success:
  -1
*/
static int oemcfg_wrusbstrdesc(unsigned int oemcfgbase,
                               const char* str,
                               unsigned int len)
{
    int retval = 0, tmpret = 0;
    unsigned int cfgword = 0, tmpword = 0, shift = 0, writeit = 0, x = 0, y = 0;

    /* bounds check len - max usb str descriptor length we accept is 0xFF */
    if(len > 0xFF)
    {
        oemcfg_macops->dbg.pr_ser("string length must not exceed 0xFF\r\n");
        retval = -1;
        goto done_exit;
    }

    /* setup the string descriptor length and type - these go
       at the start of any USB string descriptor*/
    cfgword = (0x0300 | (((len*2)+2) & 0xFF));

    /* now encode the caller's 'str' into
       unicode chars and 32bit oem cfg words */
    shift = 16;
    y = 0;
    for ( x = 0 ; x < len; x++)
    {
        tmpword = str[x];
        /* create the configuration word */
        if(shift == 0)
        {
            cfgword = 0;
            shift = 16;
            //if((len%2)==1 && x == (len-1))
            if((len%2)==0 && x == (len-1))
            {
                writeit = 1;
            }
        }
        else if(shift == 16)
        {
            tmpword <<= shift;
            shift = 0;
            writeit = 1;
        }
        else
        {
            oemcfg_macops->dbg.pr_ser("ERROR: %s write shift state error\r\n", __FUNCTION__);
            retval = -1;
            goto done_exit;
        }
        cfgword |= tmpword;
        if(writeit)
        {
            /* now write the oem config word*/
            tmpret = oemcfg_macops->oemcfg.local_write((oemcfgbase + y), cfgword);
            if(tmpret != 0)
            {
                oemcfg_macops->dbg.pr_ser("ERROR: failed to write oemcfg addr 0x%X, macerrno = 0x%X\r\n",
                                          (oemcfgbase + y), macerrno);
                goto done_exit;
            }
            writeit = 0;
            y++;
        }
    }

    /* finally - flush */
    tmpret = oemcfg_macops->oemcfg.flush();
    if(tmpret != 0)
    {
        oemcfg_macops->dbg.pr_ser("ERROR: failed to flush oemcfg\r\n"
                                  " macerrno = 0x%X\r\n", macerrno);
        goto done_exit;
    }

done_exit:
    return retval;
}


/*
  oemcfg_handle_oemstring_read

  Description:
  CMD_OEM_STRING_READ command handler

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_handle_oemstring_read(void)
{
    int retval = 0;
    unsigned int string_type = 0;
    unsigned int string_oem_address = 0;
    unsigned int string_length = 0;
    unsigned int string_bytes = 0;

    unsigned int oemValue = 0;
    unsigned int characterN1 = 0;
    unsigned int characterN2 = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_TYPE, &string_type);

    oemcfg_macops->dbg.pr_ser("Read OEM String [%d]\r\n", string_type);

    /* Clear current string contents */
    retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_LENGTH, 0);

    for ( int index = 0; index < OEM_STRING_MAX_NUM_CHAR; index++)
    {
        retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, index);
        retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR, 0);
    }

    if ( string_type == 0 )
    {
        // Return after clearing register contents
        goto done_exit;
    }
    else if ( string_type == 1 )
    {
        string_oem_address = OEMCFGADDR_MFG_NAME_HEADER;
    }
    else if ( string_type == 2 )
    {
        string_oem_address = OEMCFGADDR_PROD_NAME_HEADER;
    }
    else if ( string_type == 3 )
    {
        string_oem_address = OEMCFGADDR_SERIAL_NUM_HEADER;
    }
    else
    {
        macerrno = IO_OEMCFG_STRING_TYPE;
        retval = -1;
        goto done_exit;
    }

    /* Read OEM Header */
    retval |= oemcfg_local_read(string_oem_address,&oemValue);
    string_oem_address++;

    string_bytes = oemValue & 0xFF;
    string_length = (string_bytes/2) - 1;
    characterN1 = oemValue >> 16;

    /* Verify Header
       Bytes count must be greater than 2
       Bytes must be even
       String length must be less than max
       Header must be 0x03 */

    if ( (string_bytes <= 2) ||
            (string_bytes % 2) == 1 ||
            (string_length > OEM_STRING_MAX_NUM_CHAR) ||
            ( (oemValue & 0xFF00) != 0x0300 ) )
    {
        macerrno = IO_OEMCFG_STRING_CURRENT_INVALID;
        retval = -1;
        goto done_exit;
    }

    /* Copy length to host register */
    retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_LENGTH, string_length);

    if ( string_length > 0 )
    {
        /* Copy first character to character bank */
        retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, 0);
        retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR, characterN1);

        /* Copy remaining characters to character bank */
        for ( int index = 0; index < (string_length-1); index++ )
        {
            retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, index+1);

            /* On even characters, read value from OEM and write character */
            if ( index % 2 == 0 )
            {
                retval |= oemcfg_local_read(string_oem_address,&oemValue);
                string_oem_address++;
                characterN1 = oemValue & 0xFFFF;
                characterN2 = oemValue >> 16;
                retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR, characterN1);
            }
            /* On odd characters, write character */
            else
            {
                retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR, characterN2);
            }
        }
    }

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;
}

/*
  oemcfg_handle_oemstring_write

  Description:
  CMD_OEM_STRING_WRITE command handler

  Returns on Success:
  0

  Returns on Error:
  -1 on critical error and macerrno set appropriately
*/
static int oemcfg_handle_oemstring_write(void)
{
    int retval = 0;
    unsigned int string_type = 0;
    unsigned int string_oem_address = 0;
    unsigned int string_length = 0;

    unsigned int oemValue = 0;
    unsigned int character = 0;

#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS

    retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_TYPE, &string_type);

    oemcfg_macops->dbg.pr_ser("Write OEM String [%d]\r\n", string_type);

    if ( string_type == 0 )
    {
        oemcfg_macops->dbg.pr_ser("Write not executed\r\n");
        goto done_exit;
    }
    else if ( string_type == 1 )
    {
        string_oem_address = OEMCFGADDR_MFG_NAME_HEADER;
    }
    else if ( string_type == 2 )
    {
        string_oem_address = OEMCFGADDR_PROD_NAME_HEADER;
    }
    else if ( string_type == 3 )
    {
        string_oem_address = OEMCFGADDR_SERIAL_NUM_HEADER;
    }
    else
    {
        macerrno = IO_OEMCFG_STRING_TYPE;
        retval = -1;
        goto done_exit;
    }

    retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_LENGTH, &string_length);

    if ( string_length > OEM_STRING_MAX_NUM_CHAR || string_length == 0 )
    {
        macerrno = IO_OEMCFG_STRING_LENGTH;
        retval = -1;
        goto done_exit;
    }

    if ( string_length > 0 )
    {
        /* Check for null characters */
        for ( int index = 0; index < string_length; index++ )
        {
            retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, index);
            retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_CHAR, &character);
            if ( character == 0 )
            {
                macerrno = IO_OEMCFG_STRING_CHARACTER;
                retval = -1;
                goto done_exit;
            }
        }

        /* Clear current OEM String values to 0 */
        for ( int index = 0; index < OEM_STRING_MAX_OEM_WORDS; index++ )
        {
            retval |= oemcfg_local_write(string_oem_address + index,0);
        }

        /* Write Header with first character to OEM */
        retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, 0);
        retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_CHAR, &character);
        character = OEM_STRING_UNICODE_CHARACTER(character);

        oemValue = character << 16 | 0x0300 | ((string_length+1) * 2) ;
        retval |= oemcfg_local_write(string_oem_address,oemValue);
        string_oem_address++;
        oemValue = 0;

        /* Write remaining characters to OEM */
        for ( int index = 0; index < (string_length-1); index++ )
        {
            /* Read character from Host regsiter */
            retval |= oemcfg_macops->hostif.loc_wr_reg(HST_OEM_STRING_CHAR_SEL, index+1);
            retval |= oemcfg_macops->hostif.loc_rd_reg(HST_OEM_STRING_CHAR, &character);
            character = OEM_STRING_UNICODE_CHARACTER(character);

            /* Build OEM value based on two characters */
            if ( index % 2 == 0 )
            {
                oemValue = character;
            }
            else
            {
                oemValue |= character << 16;
            }

            /* On odd character or last character, write OEM value */
            if ( (index % 2 == 1) || (index == string_length-2) )
            {
                retval |= oemcfg_local_write(string_oem_address,oemValue);
                string_oem_address++;
            }
        }

    }

    /* Flush OEM Writes */
    retval |= oemcfg_macops->oemcfg.flush();

done_exit:
#ifdef OEMCFG_FUNCS
    oemcfg_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //OEMCFG_FUNCS
    return retval;

}
#endif
