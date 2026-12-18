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

#ifdef BOOT_LOADER
#include <boothostif_cmdproc.h>
#endif // BOOT_LOADER

#ifndef BOOT_LOADER
/* register access wrappers for local and remote code*/
static int hostif_loc_wr_reg(unsigned short addr, unsigned int data);
static int hostif_loc_rd_reg(unsigned short addr, unsigned int* data);
static int hostif_loc_rd_reginfo(unsigned short addr, unsigned int* data);
static int hostif_rem_wr_reg(unsigned short addr, unsigned int data);
static int hostif_rem_rd_reg(unsigned short addr, unsigned int* data);

/* internal functions that actually perform access checks */
static int hostif_wr_reg(unsigned short addr, unsigned int data, int local);
static int hostif_rd_reg(unsigned short addr, unsigned int* data, int local);

/* high level host register access support*/
static int hostif_proc_host_reg_req(void);
static int hostif_buff_acc_regs(struct hostif_rx_buff* list);
static int handle_HOST_WR_REQ(struct host_reg_req* wrreq);
static int handle_HOST_RD_REQ(struct host_reg_req* rdreq);

/* interface functions - see hostif.h*/
static int hostif_tx_host(unsigned char* buff, unsigned int* len,
                          struct hostif_txflags* txflags);

static int hostif_tx_regacc(unsigned char* buff, unsigned int* len,
                            struct hostif_txflags* txflags);
static int hostif_tx_cmdresp(unsigned char* buff, unsigned int* len,
                             struct hostif_txflags* txflags);

static int hostif_setTxSaturate(unsigned int flagValue);
static int hostif_getTxSaturate(void);
#endif // BOOT_LOADER

static int hostif_linkmgr(void);
static int hostif_flush(void);


/* local pointer to mac operations struct - initialized in hostif_init*/
static struct macops* hostif_macops;

#ifdef BOOT_LOADER
/* hostifstate - holds host interface state data */
/* non-static for bootloader */
struct hostif_state hostifstate;
#else
/* the recieved buffer struct*/
static struct hostif_rx_buff rx_buff;

/* hostifstate - holds host interface state data */
static struct hostif_state hostifstate;

/* hostif tx saturate indicator, 0=no saturation, 1=saturation occurred */
static  int hostif_tx_saturate;

/* pointer to the reg blocks array used for fast register access
   - see hostifregs.c */
extern struct reg_block* reg_blocks[];

/*
  llisvalreg

  Description:
  low level function to validate the register address is valid

  Returns on success:
  1 - valid register address

  Returns on failure:
  0 - invalid register address
  -1 - valid register address but reserved
*/
int llisvalreg(unsigned short addr)
{
    unsigned int sa_sm_type;

    /* first, check that it's a valid block */
    if(reg_blocks[REG_GETBLOCKADDR(addr)] == 0)
    {
        /* block invalid*/
        return 0;
    }
    else
    {
        /* block valid, now bounds check the address */
        if(REG_GETREGADDR(addr) < (reg_blocks[REG_GETBLOCKADDR(addr)]->block_addr_len & 0xFF))
        {
            sa_sm_type = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[REG_GETREGADDR(addr)]->sa_sm_type & REGTYPE_MASK;

            if (sa_sm_type == REGTYPE_RESERVED)
            {
                /* address is reserved */
                return -1;
            }
            else
            {
                /* address within range */
                return 1;
            }
        }
        else
        {
            /* address out of range*/
            return 0;
        }
    }
}

/*
  llwrreg

  Description:
  low level function to write register value to actual
  register memory

  NOTE - THIS FUNCTION ASSUMES address is GOOD!!!

  Current implementation is just local memory

  Returns on Success/Failure
  Nothing - must always succeed.
*/
static inline
int llwrreg(unsigned short addr, unsigned int data, unsigned int local)
{
    int retval = 0;
    unsigned int sa_sm_type;
    struct macreg* thereg = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[REG_GETREGADDR(addr)];
    sa_sm_type = thereg->sa_sm_type;

    //if (addr == HST_CMD)
    //    printf("###############HST_CMD %X##############\r\n", data);
    //printf("%s0x%X, 0x%X);\r\n",
    //    (local == ACC_REMOTE) ? "hostif_macops->hostif.rem_wr_reg(" : "hostif_macops->hostif.loc_wr_reg(",
    //    addr, data);


    if (sa_sm_type & REG_READ_ONLY)
    {
        if ( local == ACC_REMOTE )
        {
            retval = HOSTIF_IO_REGERR;
            macerrno = HOSTIF_ERR_REGREADONLY;
            goto done_exit;
        }
    }

    switch((sa_sm_type & REGTYPE_MASK))
    {
    case REGTYPE_NORMAL:
        /* normal regs have a single element array - one data value*/
        thereg->data[0] = data;
        break;

    case REGTYPE_BANKED:
    {
        /* banked regs have N data elements - and are accessed by using the
           selector value as an index */
        struct macreg* selreg = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[(sa_sm_type>>16)];
        unsigned int banksel = selreg->data[local];
        thereg->data[banksel] = data;
    }
    break;

    case REGTYPE_SELECTOR:
        /* on writing the selector we need to make sure that the value
           that is being written does not exceed the maximum number
           of banks the particular selector register controls! */
        if(data >= ((sa_sm_type >> 8) & 0xFF))
        {
            retval = HOSTIF_IO_REGERR; /* non critical at this level */
            macerrno = HOSTIF_ERR_SELECTORBNDS;
            goto done_exit;
        }
        /* selector registers have two different values - one
           used by the host, and one used by the local firmware */
        thereg->data[local] = data;
        break;

    case REGTYPE_RESERVED:
        /* Reserved Register type */
        retval = HOSTIF_IO_REGERR; /* non critical at this level */
        macerrno = HOSTIF_ERR_REGADDR;
        goto done_exit;

    }

done_exit:
    if(addr == HST_CMNDIAGS)
    {
        hostif_macops->hst_cmndiags = data;
    }
    else if (addr == HST_DBG1)
    {
        hostif_macops->hst_dbg1 = data;
    }
    return retval;
}

/*
  llrdreg

  Description:
  low level function to read register value from actual
  register memory

  NOTE - THIS FUNCTION ASSUMES address is GOOD!!!

  Current implementation is just local memory

  Returns on Success/Failure
  Nothing - must always succeed.
*/
static inline
unsigned int llrdreg(unsigned short addr, unsigned int* data, int local)
{
    unsigned int retval = 0;
    unsigned int sa_sm_type;
    struct macreg* thereg = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[REG_GETREGADDR(addr)];
    sa_sm_type = thereg->sa_sm_type;

    if (sa_sm_type & REG_WRITE_ONLY)
    {
        if ( local == ACC_REMOTE )
        {
            retval = HOSTIF_IO_REGERR;
            macerrno = HOSTIF_ERR_REGWRITEONLY;
            *data = 0xFFFFFFFF;
            goto done_exit;
        }
    }

    switch((sa_sm_type & REGTYPE_MASK))
    {
    case REGTYPE_NORMAL:
        /* normal regs have a single element array - one data value*/
        *data = thereg->data[0];
        break;

    case REGTYPE_BANKED:
    {
        /* banked regs have N data elements - and are accessed by using the
           selector value as an index */
        struct macreg* selreg = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[(sa_sm_type>>16)];
        unsigned int banksel = selreg->data[local];
        *data = thereg->data[banksel];
    }
    break;

    case REGTYPE_SELECTOR:
        /* selector registers have two different values - one
           used by the host, and one used by the local firmware */
        *data = thereg->data[local];
        break;
    }
done_exit:
    return retval;
}

/*
  llrdreginfo

  Description:
  low level function to read register info from actual
  register memory

  NOTE - THIS FUNCTION ASSUMES address is GOOD!!!

  Current implementation is just local memory

  Returns on Success/Failure
  Nothing - must always succeed.
*/
static inline
unsigned int llrdreginfo(unsigned short addr, unsigned int* info, int local)
{
    int retval = 0;

    struct macreg* thereg = reg_blocks[REG_GETBLOCKADDR(addr)]->regs[REG_GETREGADDR(addr)];

    *info = thereg->sa_sm_type;

    return retval;
}
#endif // BOOT_LOADER

/*
  auto_hostif_init

  Description:
  Performs auto host interface init.
  Will not return until valid interface is detected,
  either uart or usb.

  Returns:
  Detected interface type

*/

unsigned int auto_hostif_init(struct macops* themacops, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    struct macops macops_uart;
    int hostInterfaceDetected = 0;
    unsigned int hostInterface = 0;
    unsigned int localHostInterfaceType;

    localHostInterfaceType = HOST_UART;
    hostif_init(themacops, &localHostInterfaceType, baud_rate, stopbit, parity);

    // Store a copy of the UART g_macops because we're going to overwrite it below
    macops_uart = *themacops;

    // Init for USB, overwriting the UART llif
    localHostInterfaceType = HOST_USB;
    hostif_init(themacops, &localHostInterfaceType, 0, 0, 0);

    while (!hostInterfaceDetected)
    {
        macops_uart.hostif.llif.linkmgr();

        // only call the state handler for usb since the linkmgr could block in a while loop
        //hostusb_state_handler();

        if (hostuart_comm_detected())
        {
            // restore uart llif
            *themacops = macops_uart;

//            hostusb_cleanup();
            hostInterface = HOST_UART;
            hostInterfaceDetected = 1;
        }
        else if (hostusb_comm_detected())
        {
//            hostuart_cleanup();
            hostInterface = HOST_USB;
            hostInterfaceDetected = 1;
        }
    }

    return hostInterface;
}


/*
  hostif_init

  Description:
  Performs host interface initializtion - this
  includes setting up default states for host interface
  registers.
  Register setup includes overiding compiled-in register defaults
  with configuration values available in the oem configuration area. This
  is the best place to do this so that the host interface is completely
  setup at device boot time - as this function is called very early in the
  boot process.

  On successful return the host interface is ready to
  be used by the MAC firmware. Note, this function has
  no affect on mac firmware execution state, that is
  handled in other code!

  Returns on success:
  0

  Returns on failure:
  -1
*/
int hostif_init(struct macops* themacops, unsigned int * hostiftype, unsigned int baud_rate, unsigned int stopbit, unsigned int parity)
{
    int retval;
    int tmp;

    /* do this first*/
    hostif_macops = themacops;

    retval = 0;

    /* initialzie host interface state
       - initial state is "register access" state */
    memset(&hostifstate, 0x0, sizeof(struct hostif_state));

    hostifstate.state = HOSTIFSTATE_REGACC;

    /* initialize the rx buffer data struct(s)*/
    rx_buff.head_idx = 0;
    rx_buff.pcurr = (struct host_reg_req*)rx_buff.rawbuff;
    rx_buff.maxents = hostif_macops->hostif.llif.rxmax/HOST_REG_REQ_SIZE;
    rx_buff.numvalid = 0;

    /*now, setup host interface access functions */
    hostif_macops->hostif.loc_wr_reg = hostif_loc_wr_reg;
    hostif_macops->hostif.loc_rd_reg = hostif_loc_rd_reg;
    hostif_macops->hostif.loc_rd_reginfo = hostif_loc_rd_reginfo;
    hostif_macops->hostif.rem_wr_reg = hostif_rem_wr_reg;
    hostif_macops->hostif.rem_rd_reg = hostif_rem_rd_reg;
    hostif_macops->hostif.tx = hostif_tx_host;
    hostif_macops->hostif.setTxSaturate = hostif_setTxSaturate;
    hostif_macops->hostif.getTxSaturate = hostif_getTxSaturate;
    hostif_macops->hostif.proc_host_reg_req = hostif_proc_host_reg_req;
    hostif_macops->hostif.pre_cmdresp_tx_task = 0x00000000;

    /* clear tx saturation indicator */
    hostif_macops->hostif.setTxSaturate(TX_SATURATE_CLEAR);

    /* The following are needed unconditionally */
    hostif_macops->hostif.linkmgr = hostif_linkmgr;
    hostif_macops->hostif.flush = hostif_flush;

    if(*hostiftype == HOST_UART)
    {
        tmp = hostuart_init(hostif_macops,baud_rate,stopbit,parity);
        if(tmp != 0)
        {
            /* return error to caller, don't modify macerrno */
            retval = -1;
            goto done_exit;
        }
    }
    else if(*hostiftype == HOST_USB)
    {
        tmp = hostusb_init(hostif_macops);
        if(tmp != 0)
        {
            /* return error to caller, don't modify macerrno */
            retval = -1;
            goto done_exit;
        }
    }
    else if(*hostiftype == HOST_AUTO)
    {
        tmp = hostusb_init(hostif_macops);
        if(tmp != 0)
        {
            /* return error to caller, don't modify macerrno */
            retval = -1;
            goto done_exit;
        }		
		
        tmp = hostuart_init(hostif_macops,baud_rate,stopbit,parity);
        if(tmp != 0)
        {
            /* return error to caller, don't modify macerrno */
            retval = -1;
            goto done_exit;
        }
    }
    else if(*hostiftype == HOST_NONE)
    {
        *hostiftype = auto_hostif_init(themacops,baud_rate,stopbit,parity);
    }
    else
    {
        /* BAD - we don't know what host interface to use!! */
        macerrno = HOSTIF_ERR_UNKHOSTIF;
        retval = -1;
        goto done_exit;
    }

    rx_buff.maxents = hostif_macops->hostif.llif.rxmax/HOST_REG_REQ_SIZE;//多包处理需要赋值

done_exit:
    return retval;
}

#ifndef BOOT_LOADER
/*
  hostif_loc_wr_reg
  Wrapper - calls the function that checks access
 */
static int hostif_loc_wr_reg(unsigned short addr, unsigned int data)
{
    return hostif_wr_reg(addr, data, ACC_LOCAL);
}

/*
  hostif_loc_rd_reg
  Wrapper - calls the function that checks access
 */
static int hostif_loc_rd_reg(unsigned short addr, unsigned int* data)
{
    return hostif_rd_reg(addr, data, ACC_LOCAL);
}

/*
  hostif_loc_rd_reginfo
  Wrapper - calls the function that checks access
 */
static int hostif_loc_rd_reginfo(unsigned short addr, unsigned int* data)
{
    return hostif_rd_reg(REG_ADDR_ADD_INFOMASK(addr), data, ACC_LOCAL);
}

/*
  hostif_rem_wr_reg
  Wrapper - calls the function that checks access
 */
static int hostif_rem_wr_reg(unsigned short addr, unsigned int data)
{
    return hostif_wr_reg(addr, data, ACC_REMOTE);
}

/*
  hostif_rem_rd_reg
  Wrapper - calls the function that checks access
 */
static int hostif_rem_rd_reg(unsigned short addr, unsigned int* data)
{
    return hostif_rd_reg(addr, data, ACC_REMOTE);
}

/*
  hostif_wr_reg

  Description:
  actually processes the register read/write - and checks access

  These functions should only be called by the host_xxx_xx_reg wrappers

  Returns on Success:
  HOSTIF_IO_OK

  Returns on Error:
  HOSTIF_IO_CRITERR on critical error and macerrno set appropriately
  HOSTIF_IO_REGERR if addr or access is bogus - not critical to this function
 */
static int hostif_wr_reg(unsigned short addr, unsigned int data, int local)
{
    int retval = HOSTIF_IO_OK;

    /* validate register access */
    if(llisvalreg(addr) != 1)
    {
        retval = HOSTIF_IO_REGERR; /* non critical at this level */
        macerrno = HOSTIF_ERR_REGADDR;
        goto done_exit;
    }

    /* its a valid reg - write the data to the register -
       don't override macerrno here*/
    retval = llwrreg(addr, data, local);

done_exit:
    return retval;
}

/*
  hostif_rd_reg

  Description:
  actually processes the register read/write - and checks access

  These functions should only be called by the host_xxx_xx_reg wrappers

  Returns on Success:
  HOSTIF_IO_OK

  Returns on Error:
  HOSTIF_IO_CRITERR on critical error and macerrno set appropriately
  HOSTIF_IO_REGERR if addr is bogus - not critical to this function
 */
static int hostif_rd_reg(unsigned short addr, unsigned int* data, int local)
{
    int retval = HOSTIF_IO_OK;
    int addressValid;
    int infoMask = 0;

    if ( REG_ADDR_INFOMASK(addr) == 1 )
    {
        infoMask = 1;
        addr = REG_ADDR_REMOVE_INFOMASK(addr);
    }

    addressValid = llisvalreg(addr);

    /* validate register address */
    if(addressValid != 1)
    {
        // If address is invalid OR if address is reserved and register info was not requested, then error
        if ( (addressValid == 0) || (addressValid == -1 && infoMask == 0) )
        {
            retval = HOSTIF_IO_REGERR;
            macerrno = HOSTIF_ERR_REGADDR;
            *data = 0xFFFFFFFF;
            goto done_exit;
        }
    }

    // If register info was requested send register info, else send regsiter value
    if ( infoMask )
    {
        retval = llrdreginfo(addr, data, local);
        return retval;
    }
    else
    {
        /* its a valid reg - read the data to the register */
        retval = llrdreg(addr, data, local);
    }

done_exit:
    return retval;
}

/*
  hostif_proc_host_reg_req

  Description:
  Processes register access requests from the host, possibly buffering
  several requests to be handled by a future call to this function.

  Returns on Success:
  HOSTIF_IO_OK - all is ok, nothing really happened, still connected etc
  HOSTIF_IO_REGWR - all is ok, the register set was written to by the host

  Returns on Error:
  HOSTIF_IO_CRITERR - critical error occurred, macerrno set appropriately
  HOSTIF_IO_CONNERR - connection error occurred, not connected
  HOSTIF_IO_CANCEL  - a CANCEL control command was recieved from the host
 */
static int hostif_proc_host_reg_req(void)
{
    int retval = HOSTIF_IO_OK;
    unsigned int rxlen = hostif_macops->hostif.llif.rxmax;
    int rxret = 0;

    if(hostifstate.state != HOSTIFSTATE_REGACC)
    {
        /* this is very bad */
        retval = HOSTIF_IO_CRITERR;
        macerrno = HOSTIF_ERR_BADIFSTATE;
        goto done_exit;
    }

    /* if there are requets already buffered from the host
       we need to handle them FIRST before accepting any more*/
    if(rx_buff.numvalid > 0)
    {
        /* OK to pass on the return value from this function to caller */
        retval = hostif_buff_acc_regs(&rx_buff);

        /* done for now - return to allow caller to process*/
        goto done_exit;
    }

    /* no locally buffred requests - attempt to recieved some more from the host*/
//    rxret = hostif_macops->hostif.llif.rx(rx_buff.rawbuff, &rxlen);
    rxret = HOSTIF_IO_OK;
    rxlen = 0;

    switch(rxret)
    {
    case HOSTIF_IO_OK: /* succes */
        /* did we actually get something - if so - decode*/
        if(rxlen > 0 && rxlen < HOST_REG_REQ_SIZE)
        {
            /* drop it on the floor - mal-formed - not a critical error*/
            /* Bug 10420 - Malformed Receive Drop Counter Support for Single Requests */
        }
        else if(rxlen == 0)
        {
            /* didn't get anything - and no error occurred - nothig to do*/
            /* nothing to do */
        }
        else if(rxlen % HOST_REG_REQ_SIZE)
        {
            /* Bug 10420 - Malformed Receive Drop Counter Support for Multi Requests */
        }
        else
        {
            /* FINALLY
              - we appear to have recieved am even multiple of HOST_REG_REQ_SIZE bytes */
            rx_buff.numvalid = rxlen/HOST_REG_REQ_SIZE;

            /* now that we've got something - handle them */
            retval = hostif_buff_acc_regs(&rx_buff);
        }
        break; /* case 0: success */

    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_CANCEL:
    case HOSTIF_IO_ABORT:
    case HOSTIF_IO_CRITERR:
        /* these just get passed up to caller IMMEDIATLY*/
        retval = rxret;
        goto done_exit;

    default:
        /* bad - unknown! */
        retval = -1;
        /* update macerrno */
        macerrno = HOSTIF_ERR_RXUNKNOWN;
        goto done_exit;
    } /* switch(rxret) */


done_exit:
    return retval;
}

/*
  hostif_buff_acc_regs

  Description:
  Handles currently buffered host register access requests
  On Host Write - performs the write to the MAC register
  On Host Read  - Reads the mac register and sends the Register Response
                  to the host.

  Returns on Success:
  HOSTIF_IO_OK - all is ok, nothing really happened, still connected etc
  HOSTIF_IO_REGWR - all is ok, the register set was written to by the host

  Returns on Error:
  HOSTIF_IO_CRITERR - critical error occurred, macerrno set appropriately
  HOSTIF_IO_CONNERR - connection error occurred, not connected
  HOSTIF_IO_CANCEL  - a CANCEL control command was recieved from the host
 */
static int hostif_buff_acc_regs(struct hostif_rx_buff* list)
{
    int retval = HOSTIF_IO_OK;
    int accret = 0;

    /* buffered requet processing loop*/
    while(list->numvalid > 0)
    {
        /* setup current request pointer*/
        list->pcurr = ((struct host_reg_req*)list->rawbuff) + list->head_idx;

        /* decrement numvalid and update the head index*/
        list->numvalid -= 1;
        list->head_idx++;
        if(list->head_idx >= list->maxents)
        {
            list->head_idx = 0;
        }

        /* DMS Bug 10692.  Prior to clearing macerrno, if macerrno is non-zero, update
           the MAC_LAST_ERROR register to maintain a cached value of macerrno.
           Bug 11257.  Add Mac Error Diagnostic Code Feature
        */
        if (MACERR_SUCCESS != macerrno)
        {
            unsigned int size;
            unsigned int reginfo;
            unsigned int tempRetVal = 0;

            tempRetVal |= hostif_macops->hostif.loc_wr_reg(MAC_LAST_ERROR, macerrno);

            tempRetVal |= hostif_macops->hostif.loc_rd_reginfo(MAC_ERROR_DIAGNOSTIC_SEL, &reginfo);

            size = (reginfo >> SELECTOR_SIZE_SHIFT) & 0xFF;

            if ( size != MACERRDIAG_SIZE )
            {
                macerrno = CSM_ERR_DIAGNOSTICS;
                return (-1);
            }

            for ( int index = 0; index < size; index++)
            {
                // Copy Diagnostic Code to Mac Register
                tempRetVal |= hostif_macops->hostif.loc_wr_reg(MAC_ERROR_DIAGNOSTIC_SEL, index);
                tempRetVal |= hostif_macops->hostif.loc_wr_reg(MAC_ERROR_DIAGNOSTIC, macerrdiag[index]);
            }

            if ( tempRetVal != 0 )
            {
                macerrno = CSM_ERR_DIAGNOSTICS;
                return tempRetVal;
            }
        }

        /* DMS Bug 10688. Clear the macerrno on any register access, with the exception of
           any MAC_ERROR related register accesses.  This prevents stale data  from
           sticking around in the macerrno, in case the external app does not explicitly
           clear it.  Also, for backward compatibility, only clear the error if we are
           not in the fail state.  Oherwise legacy host side applications would never see
           fail state errors if they execute subsequent register access commands.  This is ok
           since the only way out of fail state is to issue a clear error host command.
        */
        if (!((MAC_ERROR                == REG_ADDR_REMOVE_INFOMASK(list->pcurr->reg_addr)) ||
                (MAC_LAST_ERROR           == REG_ADDR_REMOVE_INFOMASK(list->pcurr->reg_addr)) ||
                (MAC_ERROR_DIAGNOSTIC_SEL == REG_ADDR_REMOVE_INFOMASK(list->pcurr->reg_addr)) ||
                (MAC_ERROR_DIAGNOSTIC     == REG_ADDR_REMOVE_INFOMASK(list->pcurr->reg_addr)) ||
                (MACSTATE_FAIL            == hostif_macops->csm.state)))

        {
            macerrno = MACERR_SUCCESS;
            for ( int index = 0; index < MACERRDIAG_SIZE; index++)
            {
                // Clear Diagnostic Code
                macerrdiag[index] = 0;
            }
        }


        /* now decode the request */
        if(list->pcurr->access_flg & 0x1)
        {
            /* this is a WRITE REGISTER request */
            accret = handle_HOST_WR_REQ(list->pcurr);
            if(accret == HOSTIF_IO_OK)
            {

                /* if the host wrote a valid value to the HST_CMD register we transition to
                   Command Reponse state
                   Note - in the future if we have more than one register that causes
                   a transition to command response state (or some other state) we
                   should implement a table lookup logic here */
                if(list->pcurr->reg_addr == HST_CMD)
                {
                    /* ok the register was successfully written
                       now we need to exit request the buffered processing loop and
                       indicate to the caller that a register write occurred
                       the point here is that the caller may which to detect which register
                       was written to and do some processing BEFORE any other register accesses
                       are processed!*/
                    retval = HOSTIF_IO_REGWR;
                    hostifstate.state = HOSTIFSTATE_CMDRESP;
                }
                /* exit buffered command process processing loop*/
                break;
            }
            else if(accret == HOSTIF_IO_CRITERR)
            {
                retval = accret;
                goto done_exit;
            }
        }
        else
        {
            /* this is a READ REGISTER request pass it to the handler */
            accret = handle_HOST_RD_REQ(list->pcurr);
            if(accret == HOSTIF_IO_CRITERR)
            {
                retval = accret;
                goto done_exit;
            }
        }

    } // while(list->numvalid > 0)

    /* now, if no more valid request - reset the head index? */
    if (list->numvalid == 0)
    {
        list->head_idx = 0;
    }

done_exit:
    return retval;
}

/*
  handle_HOST_WR_REQ

  Description:
  Handles a single register write request from the host

  Returns on Success:
  HOSTIF_IO_OK - success
  HOSTIF_IO_REGERR - not critical, but register was not written

  Returns on Error:
  HOSTIF_IO_CRITERR - critical error, macerrno set appropriately
 */
static int handle_HOST_WR_REQ(struct host_reg_req* wrreq)
{
    int retval = HOSTIF_IO_OK;

    /* write reg request - write the register and return to caller */
    retval = hostif_rem_wr_reg(wrreq->reg_addr, wrreq->reg_data);

    return retval;
}

/*
  handle_HOST_RD_REQ

  Description:
  Handles a single register read request from the host

  Returns on Success:
  HOSTIF_IO_OK - success
  HOSTIF_IO_REGERR - not critical, but register was not written

  Returns on Error:
  HOSTIF_IO_CRITERR - critical error, macerrno set appropriately
 */
static int handle_HOST_RD_REQ(struct host_reg_req* rdreq)
{
    int retval = HOSTIF_IO_OK;
    int accret = 0;
    int txret = 0;
    unsigned int txlen = 0;
    //unsigned int hst_dbg1_reg = hostif_macops->hst_dbg1;;
    static struct host_reg_resp rdregresp;
    static struct hostif_txflags txflags;

    /* now, tx the register to the host */
    rdregresp.reg_addr = rdreq->reg_addr;
    if(MAC_ERROR == rdreq->reg_addr)
    {
        /* special case - when the host reads MAC_ERROR - we return
           the macerrno global */
        rdregresp.reg_data = macerrno;
    }
    else if (MAC_STATE == rdreq->reg_addr)
    {
        /* special case - when the host reads MAC_STATE - we return
           the current csm.state value */
        rdregresp.reg_data = hostif_macops->csm.state;
    }
    else
    {
        accret = hostif_rem_rd_reg(rdregresp.reg_addr,
                                   &rdregresp.reg_data);
        if (accret == HOSTIF_IO_REGERR)
        {
            /* this means the read failed because there was either access issues
               or the register address was bogus - for this we return the HST_INVALRD register
               in the address and data= 0xFFFFFFFF */

            /* setup response packet appropriately for invalid register read */
            rdregresp.reg_addr = HST_INVALRD;
            rdregresp.reg_data = 0xFFFFFFFF;

            /* not local error generated when this happens */
        }
        else if(accret == HOSTIF_IO_OK)
        {
            /* nothing to do on this one */
        }
        else
        {
            /* unhandled error at this level */
            retval = HOSTIF_IO_CRITERR;
            /* don't override macerrno */
            /* just to exit */
            goto done_exit;
        }
    }

    /* setup TX length and flags - that are common for all register reads
       at this level */
    txlen = HOST_REG_RESP_SIZE;
    txflags.flags = HOSTTX_BLOCK;
    /* Now tx to host */
    txret = hostif_tx_host((unsigned char*)&rdregresp, &txlen, &txflags);
    switch(txret)
    {
    case HOSTIF_IO_OK:
        /* nothing to do here - loop can continue processing */
        break;

    case HOSTIF_IO_CONNERR:
    case HOSTIF_IO_CANCEL:
    case HOSTIF_IO_ABORT:
    case HOSTIF_IO_CRITERR:
        /* pass these all on to caller - don't touch macerrno */
        retval = txret;
        goto done_exit;

    default:
        /* this is BAD! */
        retval = HOSTIF_IO_CRITERR;
        macerrno = HOSTIF_ERR_TXUNKNOWN;
        goto done_exit;
    }

done_exit:
    return retval;
}

/*
  hostif_tx_host

  Description:
  Transmit 'len' number of bytes from caller supplied 'buff' to the host.

  If non-blocking mode is selected the caller's buffer will be copied to
  an internal ring buffer and transmitted when possible without blocking.

  If blocking mode is selected, the function will operate until all existing
  buffers, including the caller's are sent.

  Returns on Success:
  HOSTIF_IO_OK and callers 'len' argument is updated to indicate how many of the
               caller's bytes were sent *or* buffered

  Returns on Error:
  HOSTIF_IO_CONNERR TX aborted due to connection problem
  HOSTIF_IO_CANCEL - TX aborted due to cancel recieved from host
  HOSTIF_IO_CRITERR - critical error, macerrno set appropriately
  HOSTIF_IO_NOTXBUFFS - there were not tranmit buffers available
 */
static int hostif_tx_host(unsigned char* buff,
                          unsigned int* len,
                          struct hostif_txflags* txflags)
{
    int retval = HOSTIF_IO_OK;

    /* we transmit different stuff in different states
       - this block simply sets of the the pointer to the TX buffer that the
         tx loop below will then transmit*/
    switch(hostifstate.state)
    {
    case HOSTIFSTATE_REGACC:
        /* in this state we're simply TX'ing the callers buffer with no additional buffering*/
        retval = hostif_tx_regacc(buff, len, txflags);
        break;

    case HOSTIFSTATE_CMDRESP:
        retval = hostif_tx_cmdresp(buff, len, txflags);
        break;

    default:
        /* VERY BAD! */
        retval = HOSTIF_IO_CRITERR;
        macerrno = HOSTIF_ERR_BADIFSTATE;
        goto done_exit;
    }

done_exit:
    return retval;
}

/*
  hostif_tx_regacc

  Description:
  Transmits buffer to host in register access state

  Returns on Success:
  HOSTIF_IO_OK and callers 'len' argument is updated to indicate how many of the
               caller's bytes were sent *or* buffered

  Returns on Error:
  HOSTIF_IO_CONNERR TX aborted due to connection problem
  HOSTIF_IO_CANCEL - TX aborted due to cancel recieved from host
  HOSTIF_IO_CRITERR - critical error, macerrno set appropriately
  HOSTIF_IO_NOTXBUFFS - there were not tranmit buffers available
 */
static int hostif_tx_regacc(unsigned char* buff, unsigned int* len,
                            struct hostif_txflags* txflags)
{
    int retval = HOSTIF_IO_OK;
    int txret = 0;
    unsigned int txcont = 0;
    unsigned int tottx = 0;
    unsigned int lltxlen = 0;

    /* tx attempt loop */
    do
    {
        /* FIRST - if we decide to implement timeouts for regster
           state TX's this is where we should check the timing
           ..this will be similar to that implemented in hostif_tx_cmdresp*/

        lltxlen = (*len - tottx);
        txret = hostif_macops->hostif.llif.tx((buff+tottx), &lltxlen);
        tottx += lltxlen;

        /* anything other than OK or CANCEL cauases us to break out to caller*/
        if(txret != HOSTIF_IO_OK && txret != HOSTIF_IO_CANCEL)
        {
            retval = txret;
            /* don't touch macerrno */
            goto done_exit;
        }

        /* how much was TX'd */
        if(tottx == *len)
        {
            /* a complete buffer was sent */
            /* we can exit the loop */
            txcont = 0;
        }
        else
        {
            /* buffer was not completely sent yet */
            if(txflags->flags & HOSTTX_BLOCK)
            {
                txcont = 1;
            }
            else
            {
                txcont = 0; /* txcont == 0 causes tx attempt loop to stop*/
            }
        }
    } while(txcont == 1);

    /* now - determine what kind of return value */
    if(tottx == 0)
    {
        /* nothing at all was sent at lower layer - no buffs available */
        retval = HOSTIF_IO_NOTXBUFFS;
    }
    else if(hostif_macops->hostif.llif.isCANCEL())
    {
        /* higher level software will clear cancel condition */
        retval = HOSTIF_IO_CANCEL;
    }
    else
    {
        retval = HOSTIF_IO_OK;
    }

done_exit:
    /* set caller's length to the value that was actually TX'd*/
    *len = tottx;
    return retval;
}

/*
  hostif_tx_cmdresp

  Description:
  Transmits buffer(s) to host in Command Response state

  Returns on Success:
  HOSTIF_IO_OK and callers 'len' argument is updated to indicate how many of the
               caller's bytes were sent *or* buffered

  Returns on Error:
  HOSTIF_IO_CONNERR TX aborted due to connection problem
  HOSTIF_IO_CANCEL - TX aborted due to cancel recieved from host
  HOSTIF_IO_CRITERR - critical error, macerrno set appropriately
  HOSTIF_IO_NOTXBUFFS - there were not tranmit buffers available
 */
static int hostif_tx_cmdresp(unsigned char* buff, unsigned int* len,
                             struct hostif_txflags* txflags)
{
    int retval = HOSTIF_IO_OK;
    int txret = 0;
    unsigned int callerlen;
    unsigned int totalTxCount;

    /* simplified (but *FAST* blocking TX using pre_cmdresp_tx_task() to ensure
       other layers can maintain timing deadlines etc */

    /* 9/17/09 DMS:  Init these outside the loop, so callerlen can be updated as we iterate */
    callerlen    = *len;
    totalTxCount = 0;
    while(1)
    {
        /* always call hostif_macops->hostif.pre_cmdresp_tx_task() (if valid)
           prior to trying to TX to usb */
        if(hostif_macops->hostif.pre_cmdresp_tx_task != 0x00000000)
        {
            int preret = hostif_macops->hostif.pre_cmdresp_tx_task();
            if( preret != 0)
            {
                /* if callback returns non-zero - we DO NOT TX and break immediately*/
                retval = preret;
                goto done_exit;
            }
        }

        txret = hostif_macops->hostif.llif.tx((buff + totalTxCount), &callerlen);
        totalTxCount = totalTxCount + callerlen;

        if(txret != HOSTIF_IO_OK &&
                txret != HOSTIF_IO_CANCEL)
        {
            /* we exit and let the caller do something with these */
            retval = txret;

            /* update len to reflect how much was tx'd */
            if(totalTxCount != *len)
                *len = totalTxCount;

            /* don't touch macerrno */
            goto done_exit;
        }

        if(totalTxCount == *len)
        {
            /* lower layer accepted buffer, we're done*/
            break;
        }
        else
        {
            hostif_macops->hostif.setTxSaturate(TX_SATURATE_SET);

            /* update caller len to reflect how much remains to tx */
            callerlen = *len - totalTxCount;
        }
    }

    /* if we get this far we can override the
       return code if a cancel is detected */
    if(hostif_macops->hostif.llif.isCANCEL())
    {
        /* higher level software will clear cancel condition */
        retval = HOSTIF_IO_CANCEL;
    }

done_exit:
    return retval;
}

static int hostif_setTxSaturate(unsigned int flagValue)
{
    hostif_tx_saturate = flagValue;

    return 0;
}

static int hostif_getTxSaturate(void)
{
    return hostif_tx_saturate;
}

#endif // BOOT_LOADER

/*
  hostif_flush

  Description:
  Flushs any local host interface module packet buffers that are
  pending transmit to host.


  Returns on Success:
  HOSTIF_IO_OK

  Returns on Error:
  HOSTIF_IO_CONNERR - connection error / lost etc
  HOSTIF_IO_CANCEL - cancel recieved from host
  HOSTIF_IO_CRITERR - on critical error, macerrno set appropriately
  HOSTIF_IO_NOTXBUFFS - no tx buffers
 */
static int hostif_flush(void)
{
    int retval = HOSTIF_IO_OK;

    if(hostifstate.state != HOSTIFSTATE_CMDRESP)
    {
        /* this is BAD - but we need to transition back to register access state when
           flush is called*/
        retval = HOSTIF_IO_CRITERR;
        macerrno = HOSTIF_ERR_BADIFSTATE;
        goto done_exit;
    }
    else
    {
        /* this is where logic might be added to call tx_pump etc to send all
           remaining buffers - if ring buffer support is enabled*/
    }

done_exit:
    /* currently - no matter what - before exiting this function we reset the host
       interface buffers and transition Register Access state*/

    /* not flush low level interface */
    hostif_macops->hostif.llif.flush();

    /* now we transition back to Register Access state - NO MATTER WHAT we transition!*/
    hostifstate.state = HOSTIFSTATE_REGACC;

    return retval;
}

/*
  hostif_linkmgr

  Description:
  High-level link management routine:

  The goal of this routine is as follows:
  1) If the host is connected, make sure the link is in a usable state

  Returns on Success:
  HOSTIF_IO_OK - link is connected, all is well

  Returns on Error:
  HOSTIF_IO_CRITERR - critical error occurred and macerrno set appropriately
  HOSTIF_IO_CONNERR - connection error, not connected, not critical, no macerrno set
 */
static int hostif_linkmgr(void)
{
    int retval = HOSTIF_IO_OK;
    int tmpret = 0;

    /* call lower level link manager*/
    tmpret = hostif_macops->hostif.llif.linkmgr();

#ifndef BOOT_LOADER
    /* If we are in cmd processing mode and the command active packets are enabled,
    * then if the tx_total has not changed and the timeout period has expired,
    * send the command active packet to let the host know we are still alive
    */
    if ((hostifstate.state == HOSTIFSTATE_CMDRESP) && (PACKET_ENABLED(hostif_macops, CMD_ACTIVE_PACKETS_ENABLED)))
    {
        struct hostpkt_command_active packet;
        struct hostif_txflags txflags;
        unsigned int txlen;
        static unsigned int last_total_tx = 0;
        static unsigned int startTickCnt = 0;

        if (hostif_macops->hostif.llif.total_tx != last_total_tx)
        {
            /*  value was updated, so reset startTime and refresh snapshot */
            last_total_tx = hostif_macops->hostif.llif.total_tx;
            hostif_macops->cpu.get_lltimer(&startTickCnt);
        }
        else
        {
            /* value remains unchanged, check for timeout */
            if ((CMD_ACTIVE_TIMEOUT * ONE_LLTIMER_S) <= hostif_macops->cpu.diff_lltimer(startTickCnt))
            {

                /* we timed out, so send the packet */
                packet.cmn.pkt_ver  = RFID_PACKET_VER_COMMAND_ACTIVE;
                packet.cmn.flags    = 0;
                packet.cmn.res0 = 0;
                packet.cmn.pkt_type = RFID_PACKET_TYPE_COMMAND_ACTIVE;
                packet.cmn.pkt_len  = RFID_PACKET_LEN_COMMAND_ACTIVE;
                packet.ms_ctr = 0;
                hostif_macops->cpu.get_msctr(&packet.ms_ctr);

                txflags.flags = HOSTTX_BLOCK;
                txflags.timeout = 0;
                txlen = RFID_PACKET_FULL_BYTE_LEN(packet.cmn.pkt_len);
                tmpret = hostif_macops->hostif.tx((unsigned char*)&packet, &txlen, &txflags);

                /* refresh the timestamp and count so we only do this on the interval */
                last_total_tx = hostif_macops->hostif.llif.total_tx;
                hostif_macops->cpu.get_lltimer(&startTickCnt);
            }
        }
    }
#endif // BOOT_LOADER

    retval = tmpret;

    return retval;
}

/* EOF - hostif.c */
