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
#ifndef H_NVMEMUPDMAC_H
#define H_NVMEMUPDMAC_H

/* size we use locally for packet buffering - based on host interface size */
#define NVMEMUPD_LOC_RX_BUFF_SIZE RXBUFFMAX

/* max size indicated to host for packets*/
#define NVMEMUPD_MAX_PKT_LEN_BYTES 64
#define NVMEMUPD_MAX_PKT_LEN_UNITS (NVMEMUPD_MAX_PKT_LEN_BYTES/NVMEMPKT_BYTES_PER_UNIT)
#define NVMEMUPD_VERSION 0x0001

/* used as the art to nv_mem_update_mode - for additional call safety */
#define NVMEMUPD_ENTRY_KEY 0x32731200

/* used for checking rx/tx timeouts */
#define NVMEMUPD_MAC_RX_TIMEOUT_TICKS (NVMEMUPD_MAC_RX_TIMEOUT * ONE_LLTIMER_MS)
#define NVMEMUPD_MAC_TX_TIMEOUT_TICKS (NVMEMUPD_MAC_TX_TIMEOUT * ONE_LLTIMER_MS)

/*
  nvmemupd_wr_mgmt
  This structure used for nv memory write management (buffering etc)
*/
#define NVMEMUPD_PAGE_INVALID 0
#define NVMEMUPD_PAGE_VALID   1
struct nvmemupd_wr_mgmt
{
  /* nv page this struct is referring to
     - just the page address - not the absolute nv memory address*/
  unsigned int page_addr;

  /* flag indicating that the page data in the buffer
     is actually valid data*/
  unsigned int page_data_valid;

  /* complete raw write buffer
     - setup to the same size as a flash page (aka sector, aka block)*/
  unsigned char buff[BOARD_NV_WR_SIZE_BYTES];
};

/*
  oemcfgops
  Container for operations functions for the OEM Configuration struct
*/
struct nvmemupdops
{
  /* Entry point for NV MEM UPDATE MODE*/
  void (*nv_mem_update_mode)(unsigned int entrykey);
};

/* Initialization function - called by CSM at power up*/
extern int nvmemupd_init(struct macops* themacops);

#endif //H_NVMEMUPDMAC_H
