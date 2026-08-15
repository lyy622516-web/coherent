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
#ifndef H_OEMCFGMAC_H
#define H_OEMCFGMAC_H

#include <mac.h>
/*
  oemcfg_page_info
  Non-volatile page info header

  Keeps some basic information about individual page data
  to improve stability - with magic and version number info) and
  add minimal diagnostics - with number of writes and valid byte count info

  Note that I've set all these up as 32 bit words to make it very obvious
  where each bit of data will be and how bit the header is
*/
struct oemcfg_page_hdr
{
  /* magic....... 31:16
     valid words. 15:8
     version..... 7:0 */
  unsigned int mag_valid_ver;

  /* reserved.... 31:16
     num wrutes.. 15:0 */
  unsigned int res_numwr;
};



/* macros for easy access of fields in oemcfg_page_hdr */
#define OEMCFG_MAGIC ((unsigned int)0xF112)
#define OEMCFG_VER   ((unsigned int)0x01)
#define OEMCFG_PAGE_HDR_SIZE   (sizeof(struct oemcfg_page_hdr))
/* macros to GET values from header */
#define OEMCFG_PAGE_GET_MAGIC(hdr) (hdr.mag_valid_ver >> 16)
#define OEMCFG_PAGE_GET_VER(hdr)   (hdr.mag_valid_ver & 0xFF)
#define OEMCFG_PAGE_GET_VALID(hdr) ((hdr.mag_valid_ver >> 8) & 0xFF)
#define OEMCFG_PAGE_GET_NUMWR(hdr) (hdr.res_numwr & 0xFFFF)

/* macros to SET values in a header */
#define OEMCFG_PAGE_SET_MAGIC(fld,val) (fld = ((fld & 0xFFFF) | (val << 16)))
#define OEMCFG_PAGE_SET_VALID(fld,val) (fld = ((fld & 0xFFFF00FF) | ((val & 0xFF) << 8)))
#define OEMCFG_PAGE_SET_VER(fld,val) (fld = ((fld & 0xFFFFFF00) | (val & 0xFF)))
#define OEMCFG_PAGE_SET_NUMWR(fld,val) (fld = (val & 0xFFFF))

/* size of one oem configuratoin word in bytes */
#define OEMCFG_WORD_SIZE       (sizeof(INT32U))

/* the number of actual configuration data in each page */
#define OEMCFG_WORDS_PER_PAGE  ((BOARD_NV_WR_SIZE_WORDS-(OEMCFG_PAGE_HDR_SIZE/sizeof(INT32U)) ))
#define OEMCFG_BYTES_PER_PAGE  (OEMCFG_WORDS_PER_PAGE*OEMCFG_WORD_SIZE)

/* ths is the magic value that must be passed into the format() function
   - this improves stability so that erroneous jumps to this function will
     not cause the OEM config area to be formatted */
#define OEMCFG_MAGIC_FORMAT_KEY 0xF14114EE

/*
  oemcfg_acc_mgmt
  This struct assists with managing accesses to the oem configuration
  area in non-volatile memory
*/
#define OEMCFG_ACCMGMT_PAGE_INVALID 0
#define OEMCFG_ACCMGMT_PAGE_VALID   1
struct oemcfg_acc_mgmt
{
  /* nv page this struct is referring to
     - just the page address - not the absolute nv memory address*/
  unsigned int page_addr;

  /* flag indicating that the page data in the buffer
     is actually valid data*/
  unsigned int page_data_valid;

  /* pointer to page_hdr information in buff
     - this must be initialized (duh)*/
  struct oemcfg_page_hdr* page_hdr;

  /* pointer to OEM data in buff */
  unsigned int* poemwords;

  /* complete raw write buffer
     - setup to the same size as a flash page (aka sector, aka block)*/
  unsigned char buff[BOARD_NV_WR_SIZE_BYTES];
};

/*
  oemcfgops
  Container for operations functions for the OEM Configuration struct
*/
struct oemcfgops
{
#ifndef BOOT_LOADER
  /* Command handler for the WROEM command
     - see maccmds.h, maccmd_scheduler.c, oemcfg.c
     - MAC EDS */
  int (*handle_write)(void);
#endif // BOOT_LOADER  

  /* Command handler for the RDOEM command
     - see maccmds.h, maccmd_scheduler.c, oemcfg.c
     - MAC EDS */
  int (*handle_read)(void);

#ifndef BOOT_LOADER
  /* write function for local code to write OEM config area*/
  int (*local_write)(unsigned int addr, unsigned int data);
#endif // BOOT_LOADER  

  /* read function for local code to write OEM config area*/
  int (*local_read)(unsigned int addr, unsigned int* data);

#ifndef BOOT_LOADER
  /* utility function to get a raw nv memory pointer to a particular
     oem configuration address - this is useful for things like
     usb string descriptors and other data for READ ONLY */
  int (*get_nv_ptr)(unsigned int oemcfgaddr, READONLYPTR* nvptr);

  /* flush any pending write buffers */
  int (*flush)(void);

  /* format the oem configuration area - BE CAREFUL!!
     you must pass in OEMCFG_MAGIC_FORMAT_KEY as the 'magickey' arg */
  int (*format)(unsigned int magickey);

  int (*initialization)(unsigned int magickey, oemInitializationConfiguration_t configuration);

  int (*wrusbstrdesc)(unsigned int oemcfgbase, const char* str, unsigned int len);
  
  /* Command handler for the CMD_OEM_STRING_WRITE */
  int (*handle_oemstring_write)(void);

  /* Command handler for the CMD_OEM_STRING_READ */
  int (*handle_oemstring_read)(void);
  
#endif // BOOT_LOADER  

  unsigned char mfg_name[OEM_STRING_MAX_BUFFER];
  unsigned char prod_name[OEM_STRING_MAX_BUFFER];
  unsigned char serial_num[OEM_STRING_MAX_BUFFER];
  unsigned int usb_vid;
  unsigned int usb_pid;
};

/* Initialization function - called by CSM at power up*/
int oemcfg_init(struct macops* themacops);

/* Initialization function - called by CSM at power up*/
extern int oemcfg_usbdesc_init(struct macops* themacops);

#endif //H_OEMCFG_H
