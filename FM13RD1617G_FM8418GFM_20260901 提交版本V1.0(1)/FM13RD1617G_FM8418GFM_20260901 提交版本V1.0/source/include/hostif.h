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
#ifndef __HOSTIF_H__
#define __HOSTIF_H__

#include "host_uart.h"

/* Macros for actual memory accesses - these are specific
   to the hostif block + register memory implementation */
#define REG_GETBLOCKADDR(regaddr) (((regaddr) >> 8) & 0xFF)
#define REG_GETREGADDR(regaddr)   ((regaddr) & 0xFF)

/* Macros for Register Info Feature */
#define REG_ADDR_INFOMASK(regaddr) (((regaddr) >> 12) & 0xF)
#define REG_ADDR_REMOVE_INFOMASK(regaddr) ((regaddr) & 0xFFF)
#define REG_ADDR_ADD_INFOMASK(regaddr) ((regaddr) | (1 << 12))

/* Host interface function return codes */
#define HOSTIF_IO_OK        0
#define HOSTIF_IO_CRITERR  -1
#define HOSTIF_IO_CONNERR   1
#define HOSTIF_IO_CANCEL    2
#define HOSTIF_IO_REGWR     3
#define HOSTIF_IO_NOTXBUFFS 4
#define HOSTIF_IO_REGERR    5
#define HOSTIF_IO_ABORT     6
#define HOSTIF_IO_TXTO      7

//#define HOST_USB   0
//#define HOST_UART  1

/*
  hostif IOCtl codes
  Values listed here describe general purpose IOCtls that
  apply to all transports.  IOCtl codes specific to a single 
  transport should be defined the header for that transport.
  
  HOSTIF_IOCTL_RX_RESYNC / arg == NULL
  Allow transport to resync/reset RX buffer pointers/counts to a sane state.
  Certain operations such as nvupdate may leave the rx logic unaligned to
  "cooked" (non-raw) input mode.  This call should only be made when the host is
  not transmitting, typically when the host is waiting for a status packet.

*/
#define HOSTIF_IOCTL_RX_RESYNC   0x7f

/*
  hostif_txflags struct
  container for flags and other parameters
  for TX operations
*/
#define HOSTTX_NONE  0x00000000
#define HOSTTX_BLOCK 0x00000001
struct hostif_txflags
{
    unsigned int flags;
    unsigned int timeout;
};

/*
  hostif_state
  Container struct for host interface state data
  - current state etc
*/
#define HOSTIFSTATE_NONE     0x00000000
#define HOSTIFSTATE_REGACC   0x00000001
#define HOSTIFSTATE_CMDRESP  0x00000002
struct hostif_state
{
  /* the current host interface state - see HOSTIFSTATE_xxxx values */
    unsigned int state;
};

enum ACCESS_LOC
{
    ACC_REMOTE,
    ACC_LOCAL
};

enum TX_SATURATE
{
    TX_SATURATE_CLEAR,
    TX_SATURATE_SET
};

enum REGTYPES
{
    REGTYPE_NORMAL,
    REGTYPE_BANKED,
    REGTYPE_SELECTOR,
    REGTYPE_RESERVED,
};

#define REGTYPE_MASK (0xF)
#define REG_RESERVED_TYPE_0 (1 << 4)
#define REG_RESERVED_TYPE_1 (1 << 5)
#define REG_WRITE_ONLY (1 << 6)
#define REG_READ_ONLY (1 << 7)

#define SELECTOR_SIZE_SHIFT 8
#define SELECTOR_ADDRESS_SHIFT 16


/* register data structure
   encapsulates a register and includes support
   for banked, nonbanked and selector register types */
struct macreg
{
    /* type, selector address, selector mask, data offset
       bits 31:24 = reserved for future use.
       bits 24:16 = a selector address in the current block
       bits 15:8  = a selector max (for bounds safety)
       bits 7:0   = a REGTYPE_xxx value - this defines how the data array is accessed
    */
    unsigned int sa_sm_type;

    /* pointer to data for specific register */
    unsigned int* data;
};

#define BLOCK_ADDRESS_SHIFT 16
#define RESERVED_BLOCK 0x00000000

/*
  reg_block
  Defines the contents of a single register block
  and includes a pointer to the register info and data structs.
  See hostif.c and hostifregs.c for host this is used in accessing
  and defining MAC registers.
*/
struct reg_block
{
    /* the blocks address and length
       bits 31:24  - reserved for future expansion
       bits 23:16  - address (max is 0xFF)
       bits 15:8   - reserved for future expansion
       bits 7:0    - length (max is 0xFF */
    unsigned int block_addr_len;

    /* Array of macreg arrays - one array for register in the block*/
    struct macreg **regs;
};

enum RAW_MODES
{
    RAW_MODE_DISABLED = 0,
    RAW_MODE_RAW_NOCTLCMD,
};
#define DEFAULT_RAW_MODE RAW_MODE_DISABLED

/*
  low level interface abstraction struct
  This allows the higher level host interface module to be loosly coupled
  with underlying physical interface (USB, UART or whatever)
*/
struct llhifops
{
    /* low level interface link management function
        See LLLNKSTAT_xxx values*/
    int (*linkmgr)(void);

    /* low level interface recieve function */
    int (*rx)(unsigned char* buff, unsigned int* bufflen);

    /* low level interface transmit function*/
    int (*tx)(unsigned char* buff, unsigned int* bufflen);

    /* low level interface flush routine*/
    int (*flush)(void);

    /* low level io control routine */
    int (*ioctl)(unsigned int code, unsigned int arg);

    /* check to see if current operations are to be CANCEL
       ..because of receipt of a CANCEL control command (see maccmds.h)*/
    int (*isCANCEL)(void);

    /* clear cancel state */
    void (*clrCANCEL)(void);

    /* assert a CANCEL condition via local software - BE CAREFUL with
       this */
    void (*setCANCEL)(void);

    /* check to see if current operations are to be ABORTed
       ..because of receipt of a ABORT control command (see maccmds.h)*/
    int (*isABORT)(void);

    /* clear ABORT state */
    void (*clrABORT)(void);

    /* assert a ABORT condition via local software - BE CAREFUL with
       this */
    void (*setABORT)(void);

    /* tell the low level interface to go into raw tx/rx mode
       see RAW_MODES enum*/
    int (*setRawMode)(unsigned int mode);

    /* max RX and TX size values used at runtime - these are used between
       the hostif.c and hostxxx.c low level interface modules */
    unsigned int rxmax;
    unsigned int txmax;
    unsigned int total_tx;
};

/* register operations struct
   contains function pointers setup at runtime to access
   the MACs virtual register set */

struct hostif_ops
{
    /* write host interface register - local code*/
    int (*loc_wr_reg)(unsigned short addr, unsigned int data);

    /* read host interface register - local code*/
    int (*loc_rd_reg)(unsigned short addr, unsigned int* data);

#ifndef BOOT_LOADER
    /* read host interface register info - local code*/
    int (*loc_rd_reginfo)(unsigned short addr, unsigned int* data);

    /* write host interface register - remote code*/
    int (*rem_wr_reg)(unsigned short addr, unsigned int data);

    /* read host interface register - remote code*/
    int (*rem_rd_reg)(unsigned short addr, unsigned int* data);

    /* process registers accesses from the HOST*/
    int (*proc_host_reg_req)(void);

    /* used to set/clear the host interface tx saturate detection monitor.  Values passed
       in should be either TX_SATURATE_CLEAR or TX_SATURATE_SET 
    */
    int (*setTxSaturate) (unsigned int flagValue);

    /* used to retrieve the current value of the tx saturate detection */
    int (*getTxSaturate)(void);
    
    /* callback routine called by the tx() routine while transmitting to
       the physical interface. This call back can be set by any layer prior
       to calling tx(). The callback itself should work as fast as possible
       in order to avoid slowing down host interface throughput.
       One use of this in this firmware implementation is by the protocol
       scheduler to turn off radio CW when the the frequency on timer has
       expired in order to maintain regulatory compliance
       This function MUST return 0 in order for TXs to continue, non-zero
       will cause the tx to exit - and return this code.*/
    int (*pre_cmdresp_tx_task)(void);

    /* tx_pump - function to pump existing buffered packets
       to the host - by any layer when time is available */
    int (*tx_pump)(void);

#endif // BOOT_LOADER

    /* transmit data to the host - modules call this function to transmit
       well known packet types to the host - host interface code will handle
       buffering under the hood
       LIMITATION - the caller should ensure that at least 1 (or more) FULL packets
       are being sent - this ensures that in the event of a CANCEL being recieved
       from the host subsequent TXs in order to flush packets will not send any partial
       packets.*/
    int (*tx)(unsigned char* buff, unsigned int* len, struct hostif_txflags* txflags);

    /* host interface flush function - flushes any remaining buffers */
    int (*flush)(void);

    /* high level host interface link management routine */
    int (*linkmgr)(void);

    /* pointer to low level interface IO support routines - these should not generally
       be used by modules other than the Host interface*/
    struct llhifops llif;
};

/* some of these defined in hostusb.h and hostuart.h */
/* The values are used to statically allocate buffer space require for either
   low level interface*/
#define RXBUFFMAX UARTRXMAX

#define TXBUFFMAX UARTTXMAX

/* hostif_rx_buff
  container for the raw rx buffer data and
  various access pointers / values*/
struct hostif_rx_buff
{
    /* the raw buffer */
    unsigned char rawbuff[RXBUFFMAX];

    /* pointer to current request*/
    struct host_reg_req* pcurr;

    /* total entries in list */
    unsigned int maxents; // = llif_ops.rxmax/HOST_REG_REQ_SIZE;

    /* the head index - index of first valid item*/
    unsigned int head_idx;

    /* total number of valid requests in the buffer - starting from head_idx*/
    unsigned int numvalid;

};


/* Initialization functions - called by CSM at power up */
int hostif_init(struct macops* themacops, unsigned int * hostif, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);
unsigned int auto_hostif_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity);

/* hostif_macreg_default_value_init_tuple_t
 * typedef used for initializing OEM dependent MAC registers.
 */
typedef struct hostif_macreg_default_value_init_tuple_s
{
    /* The target MAC register address to initialize */
    unsigned short        macreg_addr;

    /* The OEM config register address to check.
     * If this register is empty, then the value to load the MAC register above
     * will come from the fw_default_value_table below.
     */
    unsigned int          oemreg_addr;

    /* The firmware default value table containing firmware defaults.
     * This is an array, that has values indexed by platform, region, etc.
     */
    const unsigned int*   fw_default_value_table;

} hostif_macreg_default_value_init_tuple_t;

/* hostif_macreg_default_value_init_table_t
 * typedef for a list of hostif_macreg_default_value_init_tuple_t elements.
 */
typedef struct hostif_macreg_default_value_init_table_s
{
    const hostif_macreg_default_value_init_tuple_t *p_tuple_list;
    unsigned int num_entries;
    unsigned int fw_default_source_bit_shift;

} hostif_macreg_default_value_init_table_t;


/* Host IF Register Structs */

typedef union rssiFilterConfig_s
{
    unsigned int raw;
    struct {
      unsigned int type: 4,
                   option: 4,
                   reserved: 24;
    } fld;
}rssiFilterConfig_t;

typedef union rssiFilterThreshold_s
{
    unsigned int raw;
    struct {
      signed short threshold_1 : 16;
      signed short threshold_2 : 16;
    } fld;
}rssiFilterThreshold_t;


typedef union oemMacRegInitCtrl_s {
    unsigned int  raw;
    struct {
      unsigned int  address : 12,
                    type     : 3,
                    shift    : 5,
                    bank     : 8,
                    rfu      : 4;
    } fld;
} oemMacRegInitCtrl_t;

typedef union oemMacRegInitData_s {
    unsigned int  raw;
    struct {
      unsigned int  data : 16,
                    mask : 16;
    } fld;
} oemMacRegInitData_t;






#endif

