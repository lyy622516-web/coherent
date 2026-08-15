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
#include <stdio.h>
#include <math.h>
#include <rftcdbg.h>
#include "rftc_chanctl.h"

/* The contents of this file are only required when enabling the debug shell */
#ifdef RFTC_DEBUGSHELL

/* local function prototypes */
static int rftcsh_hello(void);
static int rftcsh_quit(void);
static int rftcsh_help(void);
static int rftcsh_readFmshADCs(void);
static int rftcsh_readFmshADCs10(void);
static int rftcsh_readFM13RDADCs(void);
static int rftcsh_readFM13RDADCs10(void);
static int rftcsh_readtemps(void);
static int rftcsh_readantsense(void);
static int rftcsh_readrfpower(void);
static int rftcsh_lockfreqchan(void);
static int rftcsh_unlockfreqchan(void);
static int rftcsh_cwon(void);
static int rftcsh_cwoff(void);
static int rftcsh_rxbuff(void);
static int rftcsh_maxrf(void);

static int rftcsh_txbuffer(void);

static int rftcsh_txpreamble(void);
static int rftcsh_txframesync(void);
static int rftcsh_FM13RDWriteReg(void);
static int rftcsh_FM13RDReadReg(void);
static int rftcsh_MacWriteReg(void);
static int rftcsh_MacReadReg(void);
static int rftcsh_setlinkprofile(void);
static int rftcsh_tagPer(void);

static int rftcsh_repeatReadRxFifo(void);
static int rftcsh_drmenable(void);
static int rftcsh_drmdisable(void);
static int rftcsh_prothwinit(void);
static int rftcsh_prothwdeinit(void);
static int rftcsh_cwon_with_updates(void);


#if defined(RFTC_PERFORM_SPUR_WORKAROUND)
static int rftcsh_8669SpurWorkaround(void);
#endif // #if defined(RFTC_PERFORM_SPUR_WORKAROUND)

/* command list for CSM debug shell.
   The common debug shell code will call these routines when a command
   character is executed */
struct dbgsh_cmdentry rftccmdlist[] = {
    /* cmdchar  cmdhandler help */
    { "Q",      rftcsh_quit,                "QUIT the RFTC debug shell"},
    { "H",      rftcsh_hello,               "Print a friendly message"},
    { "a",      rftcsh_readFmshADCs,       "Read Fmsh ADCs once"},
    { "b",      rftcsh_readFmshADCs10,     "Read Fmsh ADCs ten times"},
    { "c",      rftcsh_readFM13RDADCs,      "Read FM13RD ADCs once"},
    { "d",      rftcsh_readFM13RDADCs10,    "Read FM13RD ADCs ten times"},
    { "e",      rftcsh_readtemps,           "Read temperature sensors" },
    { "f",      rftcsh_readantsense,        "Read antenna-sense resistance" },
    { "g",      rftcsh_readrfpower,         "Read forward RF Power" },

    { "h",      rftcsh_lockfreqchan,        "Lock freq chan" },
    { "i",      rftcsh_unlockfreqchan,      "Unlock freq chan" },
    { "m",      rftcsh_cwon,                "Turn on carrier wave" },
    { "n",      rftcsh_cwoff,               "Turn off carrier wave" },

    { "rxbuff", rftcsh_rxbuff,              "Receive a 128-bit buffer" },
    { "max",    rftcsh_maxrf,               "Set maximum RF power" },
    { "txbuff", rftcsh_txbuffer,            "Tx a buffer: (0x55AA55AA) across RF interface" },

    { "txp",    rftcsh_txpreamble,          "Tx a preamble across RF interface" },
    { "txfs",   rftcsh_txframesync,         "Tx a framesync across RF interface" },

    { "twr",rftcsh_FM13RDWriteReg,          "FM13RD Write Register" },
    { "trr",rftcsh_FM13RDReadReg,           "FM13RD Read Register" },
    { "mwr",rftcsh_MacWriteReg,             "MAC Write Register" },
    { "mrr",rftcsh_MacReadReg,              "MAC Read Register" },
    { "ulp",rftcsh_setlinkprofile,          "Update Link Profile" },

    { "per",rftcsh_tagPer,                  "Tag packet error rate test" },

    { "repread",rftcsh_repeatReadRxFifo,    "Repeat reading RX FIFO" },

    { "drmenable",rftcsh_drmenable,         "DRM Filter Enable" },
    { "drmdisable",rftcsh_drmdisable,       "DRM Filter Disable" },
    { "prothwinit",rftcsh_prothwinit,       "Init hardware for protocol operation" },
    { "prothwdeinit",rftcsh_prothwdeinit,   "Deinit hardware after protocol operation" },

#if defined(RFTC_PERFORM_SPUR_WORKAROUND)
    { "spurwa",rftcsh_8669SpurWorkaround,   "866.9MHz Spur Workaround" },
#endif //#if defined(RFTC_PERFORM_SPUR_WORKAROUND)

    { "cwonwupdate",rftcsh_cwon_with_updates,"CW ON with update at 100msec & 200msec" },

    /* leave this here as last command */
    { "?", rftcsh_help,       "HELP listing"}
};

/* length of command list */
static int rftccmdnum = sizeof(rftccmdlist) / sizeof(struct dbgsh_cmdentry);

/* mac operations poitner for use in the shell */
static struct macops* rftcsh_macops;

int rftc_debugshell(struct macops* themacops) {
    rftcsh_macops = themacops;
    return dbgsh_start(rftcsh_macops,
                       (struct dbgsh_cmdentry*)&rftccmdlist,
                       rftccmdnum,
                       "RFTC Debug Shell v1.0");
}

static int rftcsh_hello(void) {
    rftcsh_macops->dbg.pr_ser("\r\nHello, world, from the RFTC Debug Shell!\r\n");
    return(0);
}

static int rftcsh_readFmshADCs(void) {

    return(0);
}

static int rftcsh_readFmshADCs10(void) {

    return(0);
}

static int rftcsh_readFM13RDADCs(void) {

    return(0);
}

static int rftcsh_readFM13RDADCs10(void) {

    return(0);
}

static int rftcsh_readtemps(void) {

    return(0);
}

static int rftcsh_readantsense(void) {

    return(0);

}

static int rftcsh_readrfpower(void) {

    return(0);

}

static int rftcsh_quit(void) {
    rftcsh_macops->dbg.pr_ser("\r\nquitting RFTC Debug Shell\r\n");
    return(1);
}


static int rftcsh_lockfreqchan(void) {

    return(0);
}

static int rftcsh_unlockfreqchan(void) {
    int retval;

    rftcsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = rftcsh_macops->rftc.pll.UnlockFreqChan(rftcsh_macops)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSuccess\r\n");
    }
    return(0);
}

static int rftcsh_cwon(void) {
    int retval;

    if ((retval = rftcsh_macops->rftc.api.CarrierWave_On(rftcsh_macops,RFTC_CWON_FLAG_LOCKPLL)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }

    return(0);
}

static int rftcsh_cwoff(void) {
    int retval;

    rftcsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = rftcsh_macops->rftc.api.CarrierWave_Off(rftcsh_macops)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }
    return(0);
}


static int rftcsh_txbuffer(void) {

    return(0);
}


static int rftcsh_txpreamble(void) {
    int retval;

    rftcsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = rftcsh_macops->rftc.rfcomm.TxPreamble()) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }
    return(0);
}

static int rftcsh_txframesync(void) {
    int retval;

    rftcsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = rftcsh_macops->rftc.rfcomm.TxFrameSync()) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }
    return(0);
}


static int rftcsh_rxbuff(void) {

    return 0;

}

static int rftcsh_maxrf(void) {

    return(0);
}

static int rftcsh_FM13RDWriteReg(void) {
    char cbuf[9];
    unsigned int addr,value,size,retval;

    rftcsh_macops->dbg.pr_ser("\r\naddr: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&addr);

    rftcsh_macops->dbg.pr_ser("\r\nvalue: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&value);

    if ((retval = rftcsh_macops->FM13RDif.wr_reg(addr,value)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nFM13RD write error: %x ",retval);
        return(0);
    }
    return(0);
}

static int rftcsh_FM13RDReadReg(void) {
    char cbuf[9];
    unsigned int addr,size,retval;
    unsigned short value;

    rftcsh_macops->dbg.pr_ser("\r\naddr: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&addr);

    if ((retval = rftcsh_macops->FM13RDif.rd_reg(addr,&value)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nFM13RD read error: %x ",retval);
        return(0);
    }
    rftcsh_macops->dbg.pr_ser("\r\nvalue: %x ",value);
    return(0);
}

static int rftcsh_MacWriteReg(void) {
    char cbuf[9];
    unsigned int addr,value,size,retval;

    rftcsh_macops->dbg.pr_ser("\r\nmac_addr: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&addr);

    rftcsh_macops->dbg.pr_ser("\r\nmac_value: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&value);

    if ((retval = rftcsh_macops->hostif.loc_wr_reg(addr,value)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nMAC Reg write error: %x ",retval);
        return(0);
    }
    return(0);
}

static int rftcsh_MacReadReg(void) {
    char cbuf[9];
    unsigned int addr,size,retval;
    unsigned int value;

    rftcsh_macops->dbg.pr_ser("\r\nmac_addr: ");
    size = 9;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&addr);

    if ((retval = rftcsh_macops->hostif.loc_rd_reg(addr,&value)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nMAC Reg read error: %x ",retval);
        return(0);
    }
    rftcsh_macops->dbg.pr_ser("\r\nvalue: %x ",value);
    return(0);
}



static int rftcsh_setlinkprofile(void) {
    unsigned int selector;
    unsigned int size;
    int retval;
    char cbuf[10];

    rftcsh_macops->dbg.pr_ser("\r\nEnter the link profile number, or <return> to use MAC reg 0xB60: ");
    size = 6;
    rftcsh_macops->dbg.rdline_ser(cbuf,&size);
    if (sscanf(cbuf,"%d",&selector) == EOF) {
        rftcsh_macops->hostif.loc_rd_reg(HST_RFTC_CURRENT_PROFILE,&selector);
    } else {
        rftcsh_macops->hostif.loc_wr_reg(HST_RFTC_CURRENT_PROFILE,selector);
    }

    if ((retval = rftcsh_macops->rftc.api.UpdateLinkProfile(rftcsh_macops)) != 0) {
        rftcsh_macops->dbg.pr_ser("\r\nERROR Updating Link Profile to %d. Error = %d, macerrno = 0x%x\n\r",selector,retval,macerrno);
    } else {
        rftcsh_macops->dbg.pr_ser("\r\nSUCCESS Loaded link profile %d\r\n",selector);
    }
    return(0);
}



static int rftcsh_tagPer(void)
{
    unsigned char pcEpcCrcSerTid[68];
    int status,i;
    unsigned short rn16,epcLength, tidLength;
    rftcsh_macops->rftc.rfcomm.InitQueryParms();
    xmitQueryCmd(rftcsh_macops,0,0,0);
    status = getRN16(rftcsh_macops,&rn16,1,0);
    if(status)
        return 0;
    epcLength = 512;
    tidLength = 0;
    status = getPcEpcCrcSerializedTid(rftcsh_macops,pcEpcCrcSerTid,&epcLength,0,0, &tidLength,rn16);

    if(status != 0) {
        for(i=0; i<epcLength>>3; i++)
            rftcsh_macops->dbg.pr_ser("%x",pcEpcCrcSerTid[i]);
        rftcsh_macops->dbg.pr_ser("\r\n");
    }
    return 0;
}

static int rftcsh_repeatReadRxFifo(void) {

    return(0);
}

int rftcsh_drmenable(void) {

    return(0);
}

int rftcsh_drmdisable(void) {

    return(0);
}

int rftcsh_prothwinit(void) {

    return(0);
}

int rftcsh_prothwdeinit(void) {

    return(0);
}

#if defined(RFTC_PERFORM_SPUR_WORKAROUND)
int rftcsh_8669SpurWorkaround(void) {

    return(0);
}
#endif // #if defined(RFTC_PERFORM_SPUR_WORKAROUND)


int rftcsh_cwon_with_updates(void) {

    return(0);
}

static int rftcsh_help(void) {
    int x;

    rftcsh_macops->dbg.pr_ser("\r\nRFTC Debug Shell Help\r\n");
    rftcsh_macops->dbg.pr_ser("Command ... Help Text\r\n");

    for (x = 0; x < rftccmdnum; x++) {
        rftcsh_macops->dbg.pr_ser(  "%s : %s\r\n",
                                    rftccmdlist[x].cmdstr, rftccmdlist[x].help);
    }
    return(0);
}
#endif /* ifdef RFTC_DEBUGSHELL */
