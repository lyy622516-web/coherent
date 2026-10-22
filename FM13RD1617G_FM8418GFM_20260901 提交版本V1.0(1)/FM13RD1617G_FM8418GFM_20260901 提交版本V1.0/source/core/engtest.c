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
#include <string.h>
#include <rftc_comm.h>
#include <engtest.h>
#include <rftc_chanctl.h>
#include <prot29k.h>

#ifdef ENABLECMD_ENGTEST

struct macops* engtest_macops;

#ifndef ENGTEST_BIGBOUNDS
#define PATTDATAMAX (16-RFID_PACKET_CMN_LEN)
#else
#define PATTDATAMAX 268  /* number of 32 bit words */
#endif //ENGTEST_BIGBOUNDS  

int set_GrossGains(struct macops *themacops,
                   unsigned short pa_ctrl_1,
                   unsigned short pa_ctrl_2,
                   unsigned short mixerPwr,
                   unsigned short txlpf_ctl,
									 unsigned short pa_apc_adc);
extern GrossGain_t gross_gain_table[];
extern GrossGain_t gross_gain_table[];

#ifdef SUPPORT_29K
extern void build29kSortCmdBuffer(unsigned int mem_bank,
                           unsigned int target,
                           unsigned int action,
                           unsigned int maskAddress,
                           unsigned int maskLength,
                           unsigned int mask[],
                           PSTREAM_WRITER pstr_wr);
extern void send29kSortCmdBuffer(struct macops* themacops, PSTREAM_WRITER pstr_wr);
extern int AuthTagCmd(struct macops* themacops, unsigned char *cmd, int cmdlen, unsigned char *resp, int retlen);
extern int xmit29kSecComm(struct macops* macops, unsigned short handle);
extern int xmit29kReadCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short readCnt,unsigned short handle);
extern int xmit29kWriteCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short tagData,unsigned short handle);
extern int xmit29kEraseCmd(struct macops* macops,unsigned int tagBank,unsigned int tagPtr,unsigned short wordCount,unsigned short handle);
extern int xmit29kLockCmd(struct macops* macops,unsigned int tagBank,unsigned char payload,unsigned short handle);
extern int xmit29kKillCmd(struct macops* macops,unsigned short handle);
#endif

unsigned char _LFST_32BIT(unsigned int resetSeed);

static char pattpktbuff[(RFID_PACKET_CMN_LEN*RFID_PACKET_BYTES_PER_UNIT) +
                                                                         (PATTDATAMAX*RFID_PACKET_BYTES_PER_UNIT)];

/* EngTest Sub Commands Prototypes */
static int handle_CMD_ENGTEST_sub00(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub01(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub02(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub03(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub04(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub05(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub06(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub07(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub08(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub09(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0A(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0B(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0C(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0D(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0E(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub0F(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub10(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub11(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub12(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub13(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub14(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub15(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub16(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub17(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub18(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub19(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub1A(unsigned int arg0, unsigned int arg1);
static int handle_CMD_ENGTEST_sub1B(unsigned int arg0, unsigned int arg1);


/* EngTest Sub Command Table */
const struct eng_subcmd eng_subcmd_table[] =
{
    {handle_CMD_ENGTEST_sub00, "subcmd 0x00 - Send All Packet Types"},
    {handle_CMD_ENGTEST_sub01, "subcmd 0x01 - Send Inventory Packets"},
    {handle_CMD_ENGTEST_sub02, "subcmd 0x02 - Reserved 0x02"},
    {handle_CMD_ENGTEST_sub03, "subcmd 0x03 - Invoke Debug Shell"},
    {handle_CMD_ENGTEST_sub04, "subcmd 0x04 - Power Cycle FMSH Reader Chip"},
    {handle_CMD_ENGTEST_sub05, "subcmd 0x05 - RSSI Streaming Test"},
    {handle_CMD_ENGTEST_sub06, "subcmd 0x06 - PLL Lock"},
    {handle_CMD_ENGTEST_sub07, "subcmd 0x07 - TX RX IF Filter Tuning"},
    {handle_CMD_ENGTEST_sub08, "subcmd 0x08 - Reserved 0x08"},
    {handle_CMD_ENGTEST_sub09, "subcmd 0x09 - SSP On/Off Control"},
    {handle_CMD_ENGTEST_sub0A, "subcmd 0x0A - BER/PER Test"},
    {handle_CMD_ENGTEST_sub0B, "subcmd 0x0B - Read Sensors"},
    {handle_CMD_ENGTEST_sub0C, "subcmd 0x0C - Activate Antenna"},
    {handle_CMD_ENGTEST_sub0D, "subcmd 0x0D - SIR Test"},
    {handle_CMD_ENGTEST_sub0E, "subcmd 0x0E - Tx Command"},
    {handle_CMD_ENGTEST_sub0F, "subcmd 0x0F - Test Debug Packet"},
    {handle_CMD_ENGTEST_sub10, "subcmd 0x10 - Memory Dump"},
    {handle_CMD_ENGTEST_sub11, "subcmd 0x11 - Calculate Sensor Interpolations"},
    {handle_CMD_ENGTEST_sub12, "subcmd 0x12 - LBT Test"},
    {handle_CMD_ENGTEST_sub13, "subcmd 0x13 - UART Test String"},
    {handle_CMD_ENGTEST_sub14, "subcmd 0x14 - LED Test"},
    {handle_CMD_ENGTEST_sub15, "subcmd 0x15 - Generic GPIO Control"},
    {handle_CMD_ENGTEST_sub16, "subcmd 0x16 - Generic Transmitter Control"},
    {handle_CMD_ENGTEST_sub17, "subcmd 0x17 - Generic DAC Control"},
    {handle_CMD_ENGTEST_sub18, "subcmd 0x18 - DRM Filter"},
    {handle_CMD_ENGTEST_sub19, "subcmd 0x19 - Receiver Test"},
    {handle_CMD_ENGTEST_sub1A, "subcmd 0x1A - RSSI Measurement"},
    {handle_CMD_ENGTEST_sub1B, "subcmd 0x1B - SSP Stress"},
};

/* Setup the number of command handlers */
const unsigned int num_engtest1_subcmds = sizeof(eng_subcmd_table)/sizeof(struct eng_subcmd);

/*
  handle_CMD_ENGTEST

  Description:
  base CMD_ENGTEST command handler calls individual sub-command handlers

  Note that the ENGTEST command uses HST_ENGTEST_ARG0 and HST_ENGTEST_ARG1
  in the following ways:

  HST_ENGTEST_ARG0
    - bits 7:0 are setup by the host to indicate the sub-command to run
    - bits 31:8 are available for sub-command specific argument data

  HST_ENGTEST_ARG1
    - 31:0 are used for sub-command specific argument data

  Returns on success:
  0

  Returns on failure:
  -1 and macerrno set appropriately
 */
int handle_CMD_ENGTEST(struct macops* themacops)
{
    int retval = 0, tmpret = 0;
    unsigned int engtest_arg0;
    unsigned int engtest_arg1;
    unsigned int subcmdidx = 0;
    unsigned int reginfo = 0;

    engtest_macops = themacops;

    retval |= engtest_macops->hostif.loc_rd_reginfo(HST_ENGTEST_RESULT_SEL, &reginfo);

    /* Clear Results Register */
    for ( int index = 0; index < ((reginfo >> SELECTOR_SIZE_SHIFT) & 0xFF); index++)
    {
        retval |= engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT_SEL, index);
        retval |= engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT, 0);
    }

    /* pull in the HST_ENGTEST_ARGx registers */
    tmpret = engtest_macops->hostif.loc_rd_reg(HST_ENGTEST_ARG0, &engtest_arg0);
    if(tmpret != 0)
    {
        /* this is BAD */
        engtest_macops->dbg.pr_ser("%s BAD - failed to read HST_ENGTEST_ARG0 register???\r\n",
                                   __FUNCTION__);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit;
    }
    tmpret = engtest_macops->hostif.loc_rd_reg(HST_ENGTEST_ARG1, &engtest_arg1);
    if(tmpret != 0)
    {
        /* this is BAD */
        engtest_macops->dbg.pr_ser("%s BAD - failed to read HST_ENGTEST_ARG1 register???\r\n",
                                   __FUNCTION__);
        retval = -1;
        /* don't need to override macerrno */
        goto done_exit;
    }

    /* setup and bounds check the sub-command index */
    subcmdidx = (engtest_arg0 & 0x000000FF);
    if(subcmdidx > (num_engtest1_subcmds-1))
    {
        engtest_macops->dbg.pr_ser("%s bogus engineering sub-command index - %d\r\n"
                                   " you need to write HST_ENGTEST_ARG0 with a valid index value\r\n",
                                   __FUNCTION__, subcmdidx);

        /* note: we don't consider this a "critical" error - we just return success */
        retval = 0;
        goto done_exit;
    }

    /* call the sub-command handler */
    retval = eng_subcmd_table[subcmdidx].subcmd((engtest_arg0 >> 8), engtest_arg1);

done_exit:
    return retval;
}


/*
   handle_CMD_ENGTEST_sub00 (CMD_ENGTEST_PACKETS)

   Description:
   Reserved for developer test only

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub00(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    int x = 0;
    struct hostpkt_engtestpat*       pattpkt;
    struct hostpkt_cyc_beg*          cycbeg;
    struct hostpkt_ant_beg*          antbeg;
    struct hostpkt_inv_rnd_beg*      invrndbeg;
    struct hostpkt_inv_rnd_beg_diag* invrndbegdiag;
    struct hostpkt_inv_rnd_end_diag* invrndenddiag;
    struct hostpkt_18k6c_inv*        inv;
    struct hostpkt_18k6c_inv_diag*   invdiag;
    struct hostpkt_18k6c_acc*        isoacc;
    struct hostpkt_noncrit_fault*    fault;
    int txret = 0;
    unsigned int txlen = 0;
    struct hostif_txflags txflags;

    engtest_macops->dbg.pr_ser("Invoking %s\r\n", __FUNCTION__);

#ifdef CSMDBG_EXECSTATE
    engtest_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
    /* point pointes at packet buffer */
    pattpkt       = (struct hostpkt_engtestpat*)pattpktbuff;
    cycbeg        = (struct hostpkt_cyc_beg*)pattpktbuff;
    antbeg        = (struct hostpkt_ant_beg*)pattpktbuff;
    invrndbeg     = (struct hostpkt_inv_rnd_beg*)pattpktbuff;
    invrndbegdiag = (struct hostpkt_inv_rnd_beg_diag*)pattpktbuff;
    invrndenddiag = (struct hostpkt_inv_rnd_end_diag*)pattpktbuff;
    inv           = (struct hostpkt_18k6c_inv*)pattpktbuff;
    invdiag       = (struct hostpkt_18k6c_inv_diag*)pattpktbuff;
    isoacc        = (struct hostpkt_18k6c_acc*)pattpktbuff;
    fault         = (struct hostpkt_noncrit_fault*)pattpktbuff;

    /* setup host tx flags to blocking mode - for now*/
    txflags.flags = HOSTTX_NONE;

    /* ok - currently ENGTEST does the following
      sends one of each type of test patter packet */

    /* setup and send a ZEROS packet */
    pattpkt->cmn.pkt_ver  = RFID_PACKET_VER_ENGTESTPAT;
    pattpkt->cmn.flags    = 0;
    pattpkt->cmn.pkt_type = RFID_PACKET_TYPE_ENGTESTPAT_ZZS;
    pattpkt->cmn.pkt_len  = PATTDATAMAX;
    for (x = 0; x < pattpkt->cmn.pkt_len; x++)
    {
        pattpkt->data[x] = 0x00000000;
    }
    txlen = RFID_PACKET_FULL_BYTE_LEN(pattpkt->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)pattpkt, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    /* setup and send a F's packet */
    pattpkt->cmn.pkt_ver  = RFID_PACKET_VER_ENGTESTPAT;
    pattpkt->cmn.flags    = 0;
    pattpkt->cmn.pkt_type = RFID_PACKET_TYPE_ENGTESTPAT_FFS;
    pattpkt->cmn.pkt_len  = PATTDATAMAX;
    for (x = 0; x < pattpkt->cmn.pkt_len; x++)
    {
        pattpkt->data[x] = 0xFFFFFFFF;
    }
    txlen = RFID_PACKET_FULL_BYTE_LEN(pattpkt->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)pattpkt, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    /* setup and send a walking zeros packet (8 words only)*/
    pattpkt->cmn.pkt_ver  = RFID_PACKET_VER_ENGTESTPAT;
    pattpkt->cmn.flags    = 0;
    pattpkt->cmn.pkt_type = RFID_PACKET_TYPE_ENGTESTPAT_W0S;
    pattpkt->cmn.pkt_len  = 8;
    for (x = 0; x < pattpkt->cmn.pkt_len; x++)
    {
        pattpkt->data[x] = ~(1 << x);
    }
    txlen = RFID_PACKET_FULL_BYTE_LEN(8);
    txret = engtest_macops->hostif.tx((unsigned char*)pattpkt, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    /* setup and send a walking ones packet (32 words only)*/
    pattpkt->cmn.pkt_ver  = RFID_PACKET_VER_ENGTESTPAT;
    pattpkt->cmn.flags    = 0;
    pattpkt->cmn.pkt_type = RFID_PACKET_TYPE_ENGTESTPAT_W1S;
    pattpkt->cmn.pkt_len  = 8;
    for (x = 0; x < pattpkt->cmn.pkt_len; x++)
    {
        pattpkt->data[x] = (1 << x);
    }
    txlen = RFID_PACKET_FULL_BYTE_LEN(8);
    txret = engtest_macops->hostif.tx((unsigned char*)pattpkt, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    /* setup and send a bounds check PATTDATAMAX bytes*/
    pattpkt->cmn.pkt_ver  = RFID_PACKET_VER_ENGTESTPAT;
    pattpkt->cmn.flags    = 0;
    pattpkt->cmn.pkt_type = RFID_PACKET_TYPE_ENGTESTPAT_BND;
    pattpkt->cmn.pkt_len  = PATTDATAMAX;
    for (x = 0; x < pattpkt->cmn.pkt_len; x++)
    {
        pattpkt->data[x] = 0x00000000;
    }
    pattpkt->data[0] = 0xFFFFFFFF;
    pattpkt->data[PATTDATAMAX-1] = 0xFFFFFFFF;
    txlen = RFID_PACKET_FULL_BYTE_LEN(pattpkt->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)pattpkt, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    cycbeg->cmn.pkt_ver  = RFID_PACKET_VER_CYCLE_BEGIN;
    cycbeg->cmn.flags    = 0;
    cycbeg->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_CYCLE_BEGIN;
    cycbeg->cmn.pkt_len  = RFID_PACKET_LEN_CYCLE_BEGIN;
    txlen = RFID_PACKET_FULL_BYTE_LEN(cycbeg->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)cycbeg, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    antbeg->cmn.pkt_ver  = RFID_PACKET_VER_ANTENNA_BEGIN;
    antbeg->cmn.flags    = 0;
    antbeg->cmn.pkt_type = RFID_PACKET_TYPE_ANTENNA_BEGIN;
    antbeg->cmn.pkt_len  = RFID_PACKET_LEN_ANTENNA_BEGIN;
    antbeg->antenna      = 0xA000000A;
    txlen = RFID_PACKET_FULL_BYTE_LEN(antbeg->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)antbeg, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    invrndbeg->cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_BEGIN;
    invrndbeg->cmn.flags    = 0;
    invrndbeg->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_BEGIN;
    invrndbeg->cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_BEGIN;
    txlen = RFID_PACKET_FULL_BYTE_LEN(invrndbeg->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)invrndbeg, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    invrndbegdiag->cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_BEGIN_DIAGS;
    invrndbegdiag->cmn.flags    = 0;
    invrndbegdiag->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_BEGIN_DIAGS;
    invrndbegdiag->cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_BEGIN_DIAGS;
    engtest_macops->cpu.get_msctr(&invrndbegdiag->ms_ctr);
    invrndbegdiag->sing_params  = 0x5116;

    txlen = RFID_PACKET_FULL_BYTE_LEN(invrndbegdiag->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)invrndbegdiag, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    invrndenddiag->cmn.pkt_ver  = RFID_PACKET_VER_INVENTORY_ROUND_END_DIAGS;
    invrndenddiag->cmn.flags    = 0;
    invrndenddiag->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_ROUND_END_DIAGS;
    invrndenddiag->cmn.pkt_len  = RFID_PACKET_LEN_INVENTORY_ROUND_END_DIAGS;
    engtest_macops->cpu.get_msctr(&invrndenddiag->ms_ctr);
    invrndenddiag->crc_failures = 0xC12CFAA1;
    txlen = RFID_PACKET_FULL_BYTE_LEN(invrndenddiag->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)invrndenddiag, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    inv->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_INVENTORY;
    inv->cmn.flags    = 0;
    inv->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY;
    inv->cmn.pkt_len  = PATTDATAMAX;
    engtest_macops->cpu.get_msctr(&inv->ms_ctr);
    txlen = RFID_PACKET_FULL_BYTE_LEN(inv->cmn.pkt_len);
    /* now put some dummy data in there */
    for (x = 0; x < (inv->cmn.pkt_len - RFID_PACKET_LEN_MIN_18K6C_INVENTORY); x++)
    {
        inv->inv_data[x] = 0x54414753; /* "TAGS" */
    }
    txret = engtest_macops->hostif.tx((unsigned char*)inv, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    invdiag->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_INVENTORY_DIAGS;
    invdiag->cmn.flags    = 0;
    invdiag->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY_DIAGS;
    invdiag->cmn.pkt_len  = RFID_PACKET_LEN_18K6C_INVENTORY_DIAGS;
    invdiag->prot_parms   = 0x60000000;
    txlen = RFID_PACKET_FULL_BYTE_LEN(invdiag->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)invdiag, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    isoacc->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_TAG_ACCESS;
    isoacc->cmn.flags    = 0;
    isoacc->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_TAG_ACCESS;
    isoacc->cmn.pkt_len  = PATTDATAMAX;
    engtest_macops->cpu.get_msctr(&isoacc->ms_ctr);
    isoacc->command      = 0x01;
    isoacc->tag_error_code   = 0x10;
    isoacc->res0         = 0x0000;
    /* now put some dummy data in there */
    txlen = (isoacc->cmn.pkt_len - RFID_PACKET_LEN_MIN_18K6C_TAG_ACCESS);
    for (x = 0; x < txlen; x++)
    {
        isoacc->data[x] = 0x41434353; /* "ACCS" */
    }
    txlen = RFID_PACKET_FULL_BYTE_LEN(isoacc->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)isoacc, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    fault->cmn.pkt_ver  = RFID_PACKET_VER_NONCRITICAL_FAULT;
    fault->cmn.flags    = 0;
    fault->cmn.pkt_type = RFID_PACKET_TYPE_NONCRITICAL_FAULT;
    fault->cmn.pkt_len  = RFID_PACKET_LEN_NONCRITICAL_FAULT;
    engtest_macops->cpu.get_msctr(&fault->ms_ctr);
    fault->fault_type   = 0xFA14;
    fault->fault_subtype= 0x4110;
    fault->context      = 0xC43C4000;
    txlen = RFID_PACKET_FULL_BYTE_LEN(fault->cmn.pkt_len);
    txret = engtest_macops->hostif.tx((unsigned char*)fault, &txlen, &txflags);
    if(txret != HOSTIF_IO_OK)
    {
        /* we consider this critical for this ENGTEST command */
        retval = -1;
        goto tx_err_exit;
    }

    /* Bug 10418 - Add support for all packet types */

#ifdef CSMDBG_EXECSTATE
    engtest_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //CSMDBG_EXECSTATE
    return retval;

tx_err_exit:
    engtest_macops->dbg.pr_ser("-%s tx_err %x\r\n", __FUNCTION__, txret);
    return retval;
}

/*
   handle_CMD_ENGTEST_sub01 (CMD_ENGTEST_INV_PACKETS)

   Description:
   Reserved for developer's test only.
   Sends command response in a loop for testing host interface performance.

   Arg0:
   23:0 - Reserved

   Arg1:
   15:0 - Number of loops, 0xFFFF runs untils Cancel is received
   31:16 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub01(unsigned int arg0, unsigned int arg1)
{
    int retval = 0, x = 0, txret = 0;
    unsigned int txlen = 0, num2tx = 0;
    struct hostpkt_18k6c_inv* inv;
    RFID_PACKET_COMMON *cmn;
    struct hostif_txflags txflags;
    unsigned int txstart, txsum=0, txdiffus = 0, txnum=0, txmin = 0xFFFFFFFF, txmax = 0;
    unsigned int txminnum = 0, txmaxnum = 0;
    engtest_macops->hostif.pre_cmdresp_tx_task = 0x00000000;

    /* Bug 10419 - Add cmdresp_tx_task callback with carrierwave_off */

    /* set common ptr to start of packet buff */
    cmn = (RFID_PACKET_COMMON*)pattpktbuff;

    /* bounds check - 0xFFFF is max */
    num2tx = arg1 & 0xFFFF;

    txflags.flags = HOSTTX_NONE;

    /* setup the pointer */
    inv = (struct hostpkt_18k6c_inv*)pattpktbuff;

    /* setup the tag epc packet fields etc */
    inv->cmn.pkt_ver  = RFID_PACKET_VER_18K6C_INVENTORY;
    inv->cmn.flags    = 0;
    inv->cmn.pkt_type = RFID_PACKET_TYPE_18K6C_INVENTORY;
    inv->cmn.pkt_len  = PATTDATAMAX;
    engtest_macops->cpu.get_msctr(&inv->ms_ctr);

    /* now put some dummy data in there */
    for (x = 0; x < (inv->cmn.pkt_len - RFID_PACKET_LEN_MIN_18K6C_INVENTORY); x++)
    {
        inv->inv_data[x] = 0x54414753; /* "TAGS" */
    }

    /* now transmit the requisite number of times
       - if arg1 == 0xFFFF we go infinetly until a CANCEL is recieved*/
    for (x = 0; x < num2tx; x++)
    {
        txlen = RFID_PACKET_FULL_BYTE_LEN(cmn->pkt_len);
        engtest_macops->cpu.get_lltimer(&txstart);
        txret = engtest_macops->hostif.tx((unsigned char*)pattpktbuff, &txlen, &txflags);
        txdiffus = engtest_macops->cpu.diff_us(txstart);
        txsum += txdiffus;
        if(txmin > txdiffus) {
            txmin = txdiffus;
            txminnum = txnum;
        }
        if(txmax < txdiffus) {
            txmax = txdiffus;
            txmaxnum = txnum;
        }
        txnum++;
        if(txret != HOSTIF_IO_OK &&
                txret != HOSTIF_IO_NOTXBUFFS &&
                txret != HOSTIF_IO_TXTO)
        {
            if(txret == HOSTIF_IO_CANCEL)
            {
                engtest_macops->dbg.pr_ser("%s got CANCEL(1) from host, exiting\r\n",
                                           __FUNCTION__);
                engtest_macops->hostif.llif.clrCANCEL();
                /* this is not an error - leave retval alone*/
                if(txlen != RFID_PACKET_FULL_BYTE_LEN(cmn->pkt_len))
                {
                    engtest_macops->dbg.pr_ser("%s actual txlen(0x%X) less than TXd(0x%X)\r\n",
                                               __FUNCTION__,
                                               txlen,
                                               RFID_PACKET_FULL_BYTE_LEN(cmn->pkt_len));
                }
            }
            else
            {
                /* we consider this critical for this ENGTEST command */
                retval = -1;
            }
            /* any non-OK result causes us to exit */
            goto done_exit;
        }

        /* this allows it to run forever - until HOSTIF_IO_CANCEL detected above*/
        if(num2tx == 0xFFFF)
        {
            x = 0;
        }
    }

done_exit:
    engtest_macops->dbg.pr_ser("TX Stats:\r\n");
    engtest_macops->dbg.pr_ser("  # tx  : %d\r\n"
                               "  avg us: %d\r\n"
                               "  min us: %d (on tx %d)\r\n"
                               "  max us: %d (on tx %d)\r\n",
                               txnum, (txsum/txnum), txmin, txminnum, txmax, txmaxnum);

    return retval;
}

/*
   handle_CMD_ENGTEST_sub02 (CMD_ENGTEST_RESERVED_02)

   Description:
   Deprecated Command (SSP, LED Stress Test)

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */

static int handle_CMD_ENGTEST_sub02(unsigned int arg0, unsigned int arg1)
{
    macerrno = CSM_ERR_BADENGTESTSUBCMD;
    return(-1);
}

/*
   handle_CMD_ENGTEST_sub03 (CMD_ENGTEST_DEBUG_SHELL)

   Description:
   This command causes the FMSH firmware to start the serial debug shell.
   The user must then connect a serial terminal at 115200-N-8-1 line protocol to the development
   board DBG port where supported shell commands can then be issued.
   Once the serial shell is terminated, the host may resume host interface transactions after
   receiving a Command End packet (see the FMSH Host Interface Packet Definitions document).

   Arg0:
   23:0 - Reserved

   Arg1:
   31:0 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub03(unsigned int arg0, unsigned int arg1)
{
    engtest_macops->dbg.pr_ser("Invoking %s\r\n", __FUNCTION__);
//#if defined(MAC_DEBUGSHELL)
//    return(csm_do_csmshell(engtest_macops));
//#else
//    macerrno = CSM_ERR_BADENGTEST1SUBCMD;
//    return(-1);
//#endif
    return(0);
}

/*
   handle_CMD_ENGTEST_sub04 (CMD_ENGTEST_POWER_CYCLE_FMSH)

   Description:
   This command causes the FMSH firmware to blindly power cycle the FMSH chip, as well as all related
   interfaces and supplies. After the command returns, the FMSH chip is in it's power up default state.
   Using this command may cause subsequently issued production mode commands to fail because all state
   maintained by the FMSH firmware could be out of sync.

   Arg0:
   23:0 - Control
       0 = Reset FMSH
       1 = Change FMSH GPIO lines (see Arg1)

   Arg1:
   0:0 - CPUIO_nPWREN_TILDEN Value
   1:1 - CPUIO_TILDEN_RESET Value
   2:2 - CPUIO_nPWREN_RF Value
   3:3 - Reserved
   4:4 - CPUIO_nPWREN_TILDEN Enable
   5:5 - CPUIO_TILDEN_RESET Enable
   6:6 - CPUIO_nPWREN_RF Enable
   31:7 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub04(unsigned int arg0, unsigned int arg1)
{
    int retval=0;

    return(retval);

}

#define ISR_LOOP_FAILSAFE 0x1000
#define ADCCONV_LOOP_FAILSAFE 0x10
static unsigned short getauxadc(unsigned int chan)
{
    unsigned short auxadcdata = 0;
    return auxadcdata;
}

/*
   handle_CMD_ENGTEST_sub05 (CMD_ENGTEST_RSSI_TEST)

   Description:
   This command streams FMSH chip RX path data to the host and is used to characterize RX path
   performance for use with LBT and interferer detection.

   Arg0:
   23:0 - Reserved

   Arg1:
   15:0 - specify the number of RSSI samples to read.
   16:16 - Reserved
   17:17 - Enable read of FMSH chip wide and narrow band values
   18:18 - Reserved
   19:19 - Reserved
   31:20 - Reserved

   If the RSSI samples to read (15:0) are set to 0xFFFF the test will  read continuously until
   a Cancel Control Command (see Control Commands in FMSH Firmware Datasheet).
   When in continuous mode, Test RSSI packets are sent with 16 RSSI data elements.

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub05(unsigned int arg0, unsigned int arg1)
{
    int retval = 0, txret = 0, numsamps = 0, contmode = 0, x = 0, gotcancel = 0;
    unsigned int txlen,  samp_LNA = 0, samp_IFLNA_peak = 0, samp_ext_fb = 0;
    unsigned short samp_RSSI = 0;
    struct hostpkt_eng_rssi rssipkt;
    struct hostif_txflags txflags;
    txflags.flags = HOSTTX_NONE;

    engtest_macops->dbg.pr_ser("START RSSI stream test command\r\n");

    numsamps = arg1 & 0xFFFF;
    if(numsamps == 0xFFFF)
    {
        contmode = 1;
    }

    if(numsamps == 0x0000)
    {
        /* just exit - sheesh */
        goto done_exit;
    }

    /* setup the flags in the packet
       flags are in the same order, just right justified*/
    rssipkt.command_flags = (arg1 >> ENGRSSI_FLAGS_ARG1_SHIFT) & ENGRSSI_FLAGS_MASK;

    /* note - this code assumes that all RSSI related setup has been done - and that we
       can chug away as fast as possible to read the values...*/

    while (1)
    {
        rssipkt.cmn.pkt_ver  = RFID_PACKET_VER_ENG_RSSI;
        rssipkt.cmn.flags    = 0;
        rssipkt.cmn.pkt_type = RFID_PACKET_TYPE_ENG_RSSI;
        rssipkt.cmn.pkt_len  = RFID_PACKET_LEN_ENG_RSSI;

        txlen = RFID_PACKET_CMN_LEN*sizeof(INT32U);

        /* read external "Full" (board lev. power det.) band RSSI measurement*/
        if (rssipkt.command_flags & ENGRSSI_FLAG_EXTFB_VALID)
        {
            /* -- not supported yet */
            samp_ext_fb = 0xFFFFFFFF;
        }

        /* read internal tilden Wide and Narrow band RSSI measurements */
        if (rssipkt.command_flags & ENGRSSI_FLAG_RSSI_VALID)
        {
            /* This needed porting for tilden 2  */
            engtest_macops->FM13RDif.rd_reg(0x0285, &samp_RSSI);
        }

        /* read internal LNA high and low ADC values
         - these represent "full band" RSSI measurement - this is a RF power detector
         that can span 860 - 960 - but still depends on any board level filtering */
        if(rssipkt.command_flags & ENGRSSI_FLAG_LNA_VALID)
        {
            samp_LNA = getauxadc(3);
            samp_LNA <<=16;
            samp_LNA |= getauxadc(4);
        }

        /* Read IFLNA Peak I and Q values - this give us a good idea of
         correlation between input power and if a signal should make it
         through the IF Filter (assuming it is setup properly)*/
        if(rssipkt.command_flags & ENGRSSI_FLAG_IFLNA_I_Q_VALID)
        {
            samp_IFLNA_peak =  getauxadc(1);
            samp_IFLNA_peak <<=16;
            samp_IFLNA_peak |= getauxadc(2);
        }

        /* TX the data element */
        engtest_macops->cpu.get_msctr(&rssipkt.msctr);
        rssipkt.ext_fb = samp_ext_fb;
        rssipkt.lna_high_low = samp_LNA;
        rssipkt.iflna_peakI_peakQ = samp_IFLNA_peak;
        rssipkt.nb_rssi = (samp_RSSI >> 8) & 0xFF;
        rssipkt.wb_rssi = (samp_RSSI >> 0) & 0xFF;

        txlen = RFID_PACKET_FULL_BYTE_LEN(rssipkt.cmn.pkt_len);
        txret = engtest_macops->hostif.tx((unsigned char*)&rssipkt, &txlen, &txflags);

        if(txret != HOSTIF_IO_OK)
        {
            if(txret == HOSTIF_IO_CANCEL)
            {
                /* packet was sent - however, we need to finish sending some stuff */
                gotcancel = 1;
            }
            else
            {
                engtest_macops->dbg.pr_ser("failed to send rssi_data[0x%x]\r\n", x);
                /* we consider this critical for this ENGTEST command */
                retval = -1;
                goto done_exit;
            }
        }

        /* this is the appropriate place to break if we have received
           a cancel - because we have transmitted a full packet*/
        if(gotcancel)
        {
            engtest_macops->dbg.pr_ser("RSSI TX breaking on cancel\r\n");
            break;
        }

        if(!contmode)
        {
            /* adjust values controlling our RSSI samplimg and data TX */
            numsamps--;
            if(numsamps == 0)
            {
                break;
            }
        }
    }

done_exit:
    engtest_macops->dbg.pr_ser("END RSSI stream test command\r\n");
    return retval;
}

/*
   handle_CMD_ENGTEST_sub06 (CMD_ENGTEST_PLL_LOCK)

   Description:
   Force PLL Lock algorithm to run.
   The PLL will lock at the last operational frequency based on HST_RFTC_FRQCH_SEL or
   if a test frequency is set, the frequency defined by the HST_TEST_FREQUENCY_xxx registers.

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub06(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    retval = engtest_macops->rftc.pll.LockFreqChan(engtest_macops,0);
    return retval;
}

/*
   handle_CMD_ENGTEST_sub07 (CMD_ENGTEST_IFFILTER_TUNE)

   Description:
   Not Implemented.

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub07(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    unsigned short tune_c_res = 0, tune_r = 0, tx_or_rx = 0;
    unsigned short rdtemp = 0;
    unsigned int x = 0;

    tx_or_rx = (arg1 & 0x1);
    tune_r = (arg1 >> 1) & 0xFF;

    if(tx_or_rx)
    {
        engtest_macops->dbg.pr_ser("IF Filter tune: tuning TX path IF filter\r\n");
    }
    else
    {
        engtest_macops->dbg.pr_ser("IF Filter tune: tuning RX path IF filter\r\n");
        if(tune_r == 0)
        {
            /* no tuning required - set tune_c to predefined val 63 */
            tune_c_res = 63;
            goto write_results;
        }
    }

    //0x0112  = 0 = stop tuning
    engtest_macops->FM13RDif.wr_reg(0x0112, 0x0);

    //0x0400 bit 3 - enable analog portion of tuning
    engtest_macops->FM13RDif.rd_reg(0x0400, &rdtemp);
    rdtemp |= (0x1 << 3);
    engtest_macops->FM13RDif.wr_reg(0x0400, rdtemp);

    //0x0412 bits 11:6 - write tune_r value
    engtest_macops->FM13RDif.rd_reg(0x0412, &rdtemp);
    rdtemp &= ~(0x0FC0);
    rdtemp |= (tune_r << 6);
    engtest_macops->FM13RDif.wr_reg(0x0412, rdtemp);

    //0x0112 bits 2:1 - setup tuning speed = 50Khz, and start tuning
    engtest_macops->FM13RDif.wr_reg(0x0112, (0x2 | 0x1));

    //0x0420 - loop until bit 2==1, indicating that tuning is complete
    engtest_macops->FM13RDif.rd_reg(0x0420, &rdtemp);
    for(x = 0; ((rdtemp & 0x4) == 0x0); x++)
    {
        engtest_macops->FM13RDif.rd_reg(0x0420, &rdtemp);
        if(x == 1000)
        {
            engtest_macops->dbg.pr_ser("IF Filter tune: timeout waiting for tune_stop, using current val\r\n");
            break;
        }
        engtest_macops->cpu.delay_ms(1);
    }
    //maccmd_macops->dbg.pr_ser("IF Filter tune: got tune_stop after %d tries\r\n", x);

    //0x0420 - read tuning results from bits 8:3
    tune_c_res = ((rdtemp & 0x01F8)  >> 3);
write_results:
    engtest_macops->dbg.pr_ser("IF Filter tune: tune_c is: 0x%x\r\n", tune_c_res);
    /* now write the result to the appropriate place */
    if(tx_or_rx)
    {
        /* TX = register 0x0413 bits 5:0 */
        engtest_macops->FM13RDif.rd_reg(0x0413, &rdtemp);
        rdtemp &= ~(0x003F);
        rdtemp |= tune_c_res;
        engtest_macops->FM13RDif.wr_reg(0x0413, rdtemp);
    }
    else
    {
        /* RX = register 0x0411 bits 6:1 */
        engtest_macops->FM13RDif.rd_reg(0x0411, &rdtemp);
        rdtemp &= ~(0x007E);
        rdtemp |= (tune_c_res << 0x1);
        engtest_macops->FM13RDif.wr_reg(0x0411, rdtemp);
    }

    //0x0400 bit 3 - disable analog portion of tuning
    engtest_macops->FM13RDif.rd_reg(0x0400, &rdtemp);
    rdtemp &= ~((0x1 << 3));
    engtest_macops->FM13RDif.wr_reg(0x0400, rdtemp);

    return retval;
}

/*
   handle_CMD_ENGTEST_sub08 (CMD_ENGTEST_RESERVED_08)

   Description:
   Deprecated Command (Frequency Hopping Inventory Test with stats output)

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub08(unsigned int arg0, unsigned int arg1)
{
    macerrno = CSM_ERR_BADENGTESTSUBCMD;
    return(-1);
}


/*
   handle_CMD_ENGTEST_sub09 (CMD_ENGTEST_SSP_CONTROL)

   Description:
   Enable or disable the FMSH chip interface control lines.  Allows the ability to characterize
   FMSH device without the digital interface being clocked / enabled.

   Arg0:
   23:0 - Reserved

   Arg1:
   0:0 - Control
       0 = Disable
       1 = Enable
   31:1 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub09(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    if(arg1 & 0x1)
    {
        /* Enable */
        engtest_macops->FM13RDif.bus_en();
    }
    else
    {
        /* Disable */
        engtest_macops->FM13RDif.bus_dis();
    }

    return retval;
}

/*
   handle_CMD_ENGTEST_sub0A (CMD_ENGTEST_BER_PER_TEST)

   Description:
   This test is for internal use only and is expected to be used only with a Bench DV FPGA board.
   The test begins by sending a GPIO trigger (using GPIO Pin 1) to the FPGA board.
   The trigger signal causes the FPGA board to send back a simulated tag response after some
   period of time (measured at about 500 usec when using M=4, 250 Khz  (62.5 kbps)).
   The development board attempts to read the simulated tag data. If it is able to read something,
   it prints it to the screen. If it times out waiting for a response, it returns 1 (macerrno=0)
   and prints it to the screen.

   Arg0:
   23:0 - Reserved

   Arg1:
   15:0 - indicate the number of iterations
   14:16 - Number of bits, 0 = 128 bits
   31:17 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub0A(unsigned int arg0, unsigned int arg1) {
    int retval=0;

    return retval;
}

/*
   handle_CMD_ENGTEST_sub0B (CMD_ENGTEST_READ_SENSORS)

   Description:
   Typically, the onboard sensors for temperature and RF power detection are read when the carrier
   wave is brought up. The data read from the sensors is copied to the following FMSH firmware
   virtual registers (see FMSH MAC Register Set Definitions document):
   MAC_ANT_DESC_STAT    - antenna-sense resistor
   MAC_RFTC_PAPWRLEV    - RF Forward Power
   MAC_RFTC_REVPWRLEV   - RF Reverse Power
   MAC_RFTC_AMBIENTTEMP - Ambient Temperature
   MAC_RFTC_XCVRTEMP    - Xcvr Temperature
   MAC_RFTC_PATEMP      - PA temperature
   MAC_RFTC_PACURRENT   - PA Current

   This command allows a selection of sensors to be read without having to bring up the carrier wave.
   It does not return any special packets. It just updates the same FMSH firmware registers listed in the above.

   In addition, this command allows the sensors to be read a number of times, and the results averaged.
   (This is not possible when  reading the sensors as part of bringing up the carrier-wave.)
   This command dumps the raw ADC readings (or the average of the ADC readings if the loop count is
   greater than 1) to FMSH firmware raw ADC registers MAC_RFTC_FWDRFPWRRAWADC through MAC_RFTC_XCVRTEMPRAWADC.
   This can be useful for calibration.
   Note that the sensors are read only if they are enabled here and enabled in OEMCFG HW_OPTIONS0
   (see OEM Configuration Area Definitions document). If the sensors are disabled through OEMCFG HW_OPTIONS0
   but are enabled for reading by this command, then the registers which report the disabled sensors report
   a value of 0. Also, the hardware should support any enabled sensors (a reader which does not have an
   RF Reverse Power sensor should disable it), otherwise the reported sensor readings have undefined behavior.

   Arg0:
   Reserved

   Arg1:
   0:0 - Reserved
   7:1 - Number of reading over which to average
   15:8 - Reserved
   16:16 - Enable reading RF Forward Power sensor
   17:17 - Enable reading RF Reverse Power sensor
   18:18 - Enable reading Antenna Sense Resistor sensor
   19:19 - Enable reading Ambient Temperature sensor
   20:20 - Enable reading PA Temperature sensor
   21:21 - Enable reading RFID Transceiver Temperature sensor
   22:22 - Enable reading PA Current sensor
   31:23 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
#define ET1SUB11_FORMAT(arg)  (arg & 0x00000001)
#define ET1SUB11_AVECNT(arg)  ((arg >> 1) & 0x0000007F)
#define ET1SUB11_CHKPAFWDPWR(arg) (arg & 0x00010000)
#define ET1SUB11_CHKREVPWR(arg) (arg & 0x00020000)
#define ET1SUB11_CHKANTSENSE(arg) (arg & 0x00040000)
#define ET1SUB11_CHKAMBIENTTEMP(arg) (arg & 0x00080000)
#define ET1SUB11_CHKPATEMP(arg) (arg & 0x00100000)
#define ET1SUB11_CHKXCVRTEMP(arg) (arg & 0x00200000)
#define ET1SUB11_CHKPACURRENT(arg) (arg & 0x00400000)

static int handle_CMD_ENGTEST_sub0B(unsigned int arg0, unsigned int arg1) {
    int i;
    int accForwardPAPower=0;
    int accReverseRfPower=0;
//    unsigned int accAntennaSenseResistance=0;
//    int accTempAmbient=0;
//    int accTempPA=0;
//    int accTempXcvr=0;
//    int accPACurrent=0;
    unsigned int adcVal;

    /* set up some variables to accumulate readings on the various ADCs.
     * these will be used for averaging.
     */
    unsigned int accForwardPAPwrADC=0;
    unsigned int accReversePAPwrADC=0;
//    unsigned int accAntSenseResADC=0;
//    unsigned int accTempAmbientADC=0;
//    unsigned int accTempPaADC=0;
//    unsigned int accTempXcvrADC=0;
//    unsigned int accPACurrentADC=0;

    unsigned int nAveragingCnt = ET1SUB11_AVECNT(arg1);
    if (nAveragingCnt == 0) {
        // Use the default - which is 1
        nAveragingCnt = 1;
    }

    for (i=0; i < nAveragingCnt; i++) {
        if (ET1SUB11_CHKPAFWDPWR(arg1)) {
            int forwardPAPower;
            unsigned int flags = RFTC_RDPAPWR_FLAG_TEMPCOMP;
            if (engtest_macops->rftc.api.carrierWaveIsOn) {
                flags |= RFTC_RDPAPWR_FLAG_FREQCOMP;
            }
            if (engtest_macops->rftc.sens.ReadPAPower(&forwardPAPower,&adcVal,flags) != 0) {
                engtest_macops->dbg.pr_ser("ReadPAPower() returned error! macerrno=0x%X\r\n",macerrno);
            } else {
                accForwardPAPower += forwardPAPower;
                accForwardPAPwrADC += adcVal;
            }
        }

        if (ET1SUB11_CHKREVPWR(arg1)) {
            int reverseRfPower;
            if (engtest_macops->rftc.sens.ReadRevRfPower(&reverseRfPower,&adcVal) != 0) {
                engtest_macops->dbg.pr_ser("ReadRevRfPower() returned error! macerrno=0x%X\r\n",macerrno);
            } else {
                accReverseRfPower += reverseRfPower;
                accReversePAPwrADC += adcVal;
            }
        }
//        if (ET1SUB11_CHKANTSENSE(arg1)) {
//            unsigned int antennaSenseResistance;

//            if (engtest_macops->rftc.sens.ReadAntSense(&antennaSenseResistance,&adcVal) != 0) {
//                engtest_macops->dbg.pr_ser("ReadAntSense() returned error! macerrno=0x%X\r\n",macerrno);
//            } else {
//                accAntennaSenseResistance += antennaSenseResistance;
//                accAntSenseResADC += adcVal;
//            }
//        }
//        if (ET1SUB11_CHKAMBIENTTEMP(arg1)) {
//            int tempAmbient;

//            if (engtest_macops->rftc.sens.ReadTempAmbient(&tempAmbient,&adcVal) != 0) {
//                engtest_macops->dbg.pr_ser("ReadTempAmbient() returned error! macerrno=0x%X\r\n",macerrno);
//            } else {
//                accTempAmbient += tempAmbient;
//                accTempAmbientADC += adcVal;
//            }
//        }
//        if (ET1SUB11_CHKPATEMP(arg1)) {
//            int tempPA;

//            if (engtest_macops->rftc.sens.ReadTempPA(&tempPA,&adcVal) != 0) {
//                engtest_macops->dbg.pr_ser("ReadTempPA() returned error! macerrno=0x%X\r\n",macerrno);
//            } else {
//                accTempPA += tempPA;
//                accTempPaADC += adcVal;
//            }
//        }
//        if (ET1SUB11_CHKXCVRTEMP(arg1)) {
//            int tempXcvr;

//            if (engtest_macops->rftc.sens.ReadTempXcvr(&tempXcvr,&adcVal) != 0) {
//                engtest_macops->dbg.pr_ser("ReadTempXcvr() returned error! macerrno=0x%X\r\n",macerrno);
//            } else {
//                accTempXcvr += tempXcvr;
//                accTempXcvrADC += adcVal;
//                //engtest_macops->dbg.pr_ser("  XcvrTemp=%d, adcVal=%d",tempXcvr,adcVal);
//            }
//        }
//        if (ET1SUB11_CHKPACURRENT(arg1)) {
//            unsigned int paCurrent;

//            if (engtest_macops->rftc.sens.ReadPACurrent(&paCurrent,&adcVal) != 0) {
//                engtest_macops->dbg.pr_ser("ReadPACurrent() returned error! macerrno=0x%X\r\n",macerrno);
//            } else {
//                accPACurrent += paCurrent;
//                accPACurrentADC += adcVal;
//            }
//        }
    }

    if (ET1SUB11_CHKPAFWDPWR(arg1)) {
        int regVal = accForwardPAPower/(int)nAveragingCnt;
        unsigned int adcAve = accForwardPAPwrADC/nAveragingCnt;

        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_PAPWRLEV, (unsigned int)regVal) != 0) {
            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_PAPWRLEV,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
        }

        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_FWDRFPWRRAWADC, adcAve) != 0) {
            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_FWDRFPWRRAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
        }
    }
    if (ET1SUB11_CHKREVPWR(arg1)) {
        int regVal = accReverseRfPower/(int)nAveragingCnt;
        unsigned int adcAve = accReversePAPwrADC/nAveragingCnt;

        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_REVPWRLEV, (unsigned int)regVal) != 0) {
            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_REVPWRLEV,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
        }

        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_REVRFPWRRAWADC, adcAve) != 0) {
            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_REVRFPWRRAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
        }
    }
//    if (ET1SUB11_CHKANTSENSE(arg1)) {
//        int regVal = accAntennaSenseResistance/(int)nAveragingCnt;
//        unsigned int adcAve = accAntSenseResADC/nAveragingCnt;

//        if (engtest_macops->hostif.loc_wr_reg(MAC_ANT_DESC_STAT,regVal) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_ANT_DESC_STAT,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
//        }

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_ANTSENSERAWADC, adcAve) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_ANTSENSERAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
//        }
//    }
//    if (ET1SUB11_CHKAMBIENTTEMP(arg1)) {
//        int regVal = accTempAmbient/(int)nAveragingCnt;
//        unsigned int adcAve = accTempAmbientADC/nAveragingCnt;

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_AMBIENTTEMP, (unsigned int)regVal) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_AMBIENTTEMP,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
//        }
//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_AMBTEMPRAWADC, adcAve) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_AMBTEMPRAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
//        }
//    }
//    if (ET1SUB11_CHKPATEMP(arg1)) {
//        int regVal = accTempPA/(int)nAveragingCnt;
//        unsigned int adcAve = accTempPaADC/nAveragingCnt;

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_PATEMP, (unsigned int)regVal) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_PATEMP,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
//        }

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_PATEMPRAWADC, adcAve) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_PATEMPRAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
//        }
//    }
//    if (ET1SUB11_CHKXCVRTEMP(arg1)) {
//        int regVal = accTempXcvr/(int)nAveragingCnt;
//        unsigned int adcAve = accTempXcvrADC/nAveragingCnt;

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_XCVRTEMP, (unsigned int)regVal) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_XCVRTEMP,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
//        }

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_XCVRTEMPRAWADC, adcAve) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_XCVRTEMPRAWADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
//        }
//    }
//    if (ET1SUB11_CHKPACURRENT(arg1)) {
//        int regVal = accPACurrent/(int)nAveragingCnt;
//        unsigned int adcAve = accPACurrentADC/nAveragingCnt;

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_PACURRENT, (unsigned int)regVal) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_PACURRENT,%d) returned error! macerrno=0x%X\r\n",regVal,macerrno);
//        }

//        if (engtest_macops->hostif.loc_wr_reg(MAC_RFTC_PACURRENTADC, adcAve) != 0) {
//            engtest_macops->dbg.pr_ser("macops->hostif.loc_wr_reg(MAC_RFTC_PACURRENTADC,%d) returned error! macerrno=0x%X\r\n",adcAve,macerrno);
//        }
//    }

    return(0);
}

/*
   handle_CMD_ENGTEST_sub0C (CMD_ENGTEST_ANTENNA)

   Description:
   This command allows direct host control over the physical antenna switch.

   Arg0:
   23:0 - Reserved

   Arg1:
   1:0 - Antenna pair to use
       0 = use antenna pair TX/RX 0
       1 = use antenna pair TX/RX 1
       2 = use antenna pair TX/RX 2
       3 = use antenna pair TX/RX 3
   31:2 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub0C(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    engtest_macops->dbg.pr_ser("Set Antenna: %d\r\n",arg1);

    retval |= engtest_macops->rftc.api.SetAntenna(engtest_macops,arg1,0);

    if (retval == 0)
    {
        engtest_macops->dbg.pr_ser("Successfully set antenna\r\n");
    }
    else
    {
        engtest_macops->dbg.pr_ser("Error setting antenna [%X]\r\n", macerrno);
    }

    return retval;
}

/*
   handle_CMD_ENGTEST_sub0D (CMD_ENGTEST_SIR_TEST)

   Description:
   SIR Test Function.

   Arg0:
   23:0 - Reserved

   Arg1:
   10:0 - Matrix Scan Count. Number of 3x3 matrix scans to perform.
   20:11 - Inter Matrix Scan Delay. Amount of time to wait between 3x3 matrix scans.
   21:21 - Coarse Full Scan
       0 = Do nothing
       1 = Perform a coarse full scan before running any 3x3 matrix scans. If bit 22 is set to 1 too,
           the coarse full scan will be performed after the fine full scan.
   22:22 - Manual Ccan
       0 = Do nothing
       1 = Perform a full manual scan, scanning all possible points which gives the lowest RSSI.
   27:23 - Reserved
   28:28 - CW Control
       0 = Do nothing
       1 = Invoke CW_ON at the beginning of the command, prior to invoking any scans. Also causes
           CW_OFF to be invoked at the completion of the command, after all scans have completed.
   31:29 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub0D(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    return retval;
}

#if GJB_SECCOMM
extern int xmit7kGetSecParaCmd(struct macops* macops, unsigned short handle);
extern int xmit7kSecComm(struct macops* macops, unsigned short handle);
extern int xmit7kGetAuth(struct macops* macops, unsigned short handle);
extern int xmit7kSAuth(struct macops* macops, unsigned short handle);
extern int xmit7kReqSAuth(struct macops* macops, unsigned short handle);
extern int xmit7kMulSAuth(struct macops* macops, unsigned short handle, u8* tok, int tok_len);
#endif

static int handle_CMD_ENGTEST_sub0E(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
	uint8_t cmd[32] = {0};
    unsigned char resp[32];
	unsigned short crc = 0;
	unsigned short rn16 = 0;
	unsigned short password = 0;
	unsigned char pwdtype = 0;
	unsigned char bank = 0;
	unsigned short handle = 0;
	STREAM_WRITER str_wr = {0};
	engtest_macops->rftc.api.CarrierWave_On(engtest_macops,RFTC_CWON_FLAG_LOCKPLL);
	
	switch (arg0) {
#ifdef SUPPORT_29K
		case GB_SORT:
	        /* Initialize the stream writer. */
	        str_wr.bits_written = 0;
	        str_wr.pBuffer = cmd;
		    build29kSortCmdBuffer(0, 0, 0, 0, 0, 0, &str_wr);
	        send29kSortCmdBuffer(engtest_macops, &str_wr);
			break;
		case GB_QUERY:
			xmit29kQueryCmd(engtest_macops, 0, 0);
			break;
		case GB_QUERY_REP:
			xmit29kQueryRep(engtest_macops, 0);
			break;
		case GB_DIVIDE:
			xmit29kDivide(engtest_macops, 0, 0);
			break;
		case GB_DISPERSE:
			xmit29kDisperse(engtest_macops, 0);
			break;
		case GB_SHRINK:
			xmit29kShrink(engtest_macops, 0);
			break;
		case GB_ACK:
			cmd[0] = 0x40;
		    engtest_macops->rftc.rfcomm29k.TxPreamble();
		    engtest_macops->rftc.rfcomm29k.TxBuffer(18, cmd, 0);
			break;
		case GB_NAK:
			xmit29kNak(engtest_macops);
			break;
		case GB_GET_SEC_PARA:
			cmd[0] = RFID_29K_GETSECPARA;	
			AuthTagCmd(engtest_macops, cmd, 1, resp, 0);
			break;
		case GB_REQ_SAUTH:
			cmd[0] = RFID_29K_REQSAUTH;
			AuthTagCmd(engtest_macops, cmd, 1, resp, 0);
			break;
		case GB_SAUTH:
			cmd[0] = RFID_29K_SAUTH;
			AuthTagCmd(engtest_macops, cmd, 1 + 8, resp, 0);
			break;
		case GB_MUL_SAUTH:
			cmd[0] = RFID_29K_MULSAUTH;
			AuthTagCmd(engtest_macops, cmd, 1 + 8, resp, 0);
			break;
		case GB_SEC_COMM:
			xmit29kSecComm(engtest_macops, handle);
			break;
		case GB_REFRESH_RN:
			cmd[0] = RFID_29K_REFRESHRN;
		    crc = ~crc16(cmd, 24);
		    cmd[3] = crc >> 8;
		    cmd[4] = crc;
			
		    engtest_macops->rftc.rfcomm29k.TxPreamble();
		    engtest_macops->rftc.rfcomm29k.TxBuffer(40, cmd, 0);
			break;
		case GB_GET_RN:
			xmit29kGetRN(engtest_macops, 0, &rn16, 0);
			break;
		case GB_ACCESS:
		    /* Build common parts of both the first and second access command */
			cmd[0] = RFID_29K_ACCESS;
			cmd[1] = (bank << 2) | (pwdtype >> 2);
	        /* Build remainder of access command with appropriate half of password */
	        password = password ^ rn16;
			cmd[2] = ((pwdtype) << 6) | (password >> 10);
			cmd[3] = password >> 2;
			cmd[4] = (password << 6) | (handle >> 10);
			cmd[5] = handle >> 2;
			cmd[6] = handle << 6;
			crc = ~crc16(cmd,50);
			cmd[6] |= crc >> 10;
			cmd[7] = crc >> 2;
			cmd[8] = crc << 6;
			
            engtest_macops->rftc.rfcomm29k.TxPreamble();
            engtest_macops->rftc.rfcomm29k.TxBuffer(66, cmd, 0);
			break;
		case GB_READ:
			xmit29kReadCmd(engtest_macops, 3, 0, 0, handle);
			break;
		case GB_WRITE:
			xmit29kWriteCmd(engtest_macops, 3, 1, 0, handle);
			break;
		case GB_ERASE:
			xmit29kEraseCmd(engtest_macops, 3, 0, 1, handle);
			break;
		case GB_LOCK:
			xmit29kLockCmd(engtest_macops, 3, 0, handle);
			break;
		case GB_KILL:
			xmit29kKillCmd(engtest_macops, handle);
			break;
#endif
	}
	
	engtest_macops->rftc.api.CarrierWave_Off(engtest_macops);
	
    return retval;
}

/*
   handle_CMD_ENGTEST_sub0F (CMD_ENGTEST_DEBUG_PACKET)

   Description:
   Send Debug Packets.

   Arg0:
   7:0 - Id
   15:8 - Function Number
       0 = DEBUG_ADD_8
       1 = DEBUG_ADD_16
       2 = DEBUG_ADD_32
       3 = DEBUG_MULTI_8
       4 = DEBUG_MULTI_16
       5 = DEBUG_MULTI_32
       6 = DEBUG_SEND
       7 = DEBUG_SET_AUTOSEND
       8 = DEBUG_CLEAR_BUFFER
       9 = DEBUG_RESET
       10 = DEBUG_SEND_ALL

   Arg1:
   31:0 - Data

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub0F(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    int id = 0;
    int data = 0;
    int function = 0;

    id = (arg0 >> 0) & 0xFF;
    function = (arg0 >> 8) & 0xF;
    data = arg1;

    engtest_macops->dbg.pr_ser("*** Test Debug Packet Function ***\r\n");
    engtest_macops->dbg.pr_ser("Function: %d\r\n", function);
    engtest_macops->dbg.pr_ser("Id:       %d\r\n", id);
    engtest_macops->dbg.pr_ser("Data:     %d 0x%X\r\n", data,data);

    if ( function == 0 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket8(%d, 0x%X)\r\n",id,data);
        AddDebugPacket8(engtest_macops,id,data);
    }
    else if ( function == 1 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket16(%d, 0x%X)\r\n",id,data);
        AddDebugPacket16(engtest_macops,id,data);
    }
    else if ( function == 2 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket32(%d, 0x%X)\r\n",id,data);
        AddDebugPacket32(engtest_macops,id,data);
    }
    else if ( function == 3 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket8(%d, Iterate %d)\r\n",id,data);
        for ( int index=0; index<data; index++)
        {
            AddDebugPacket8(engtest_macops,id,index+1);
        }
    }
    else if ( function == 4 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket16(%d, Iterate %d)\r\n",id,data);
        for ( int index=0; index<data; index++)
        {
            AddDebugPacket16(engtest_macops,id,index+1);
        }
    }
    else if ( function == 5 )
    {
        engtest_macops->dbg.pr_ser("AddDebugPacket32(%d, Iterate %d)\r\n",id,data);
        for ( int index=0; index<data; index++)
        {
            AddDebugPacket32(engtest_macops,id,index+1);
        }
    }
    else if ( function == 6 )
    {
        engtest_macops->dbg.pr_ser("SendDebugPacket(%d)",id);
        SendDebugPacket(engtest_macops,id);
    }
    else if ( function == 7 )
    {
        engtest_macops->dbg.pr_ser("SetDebugPacketAutoSendBytes(%d, %d)\r\n",id,data);
        SetDebugPacketAutoSendBytes(engtest_macops,id,data);
    }
    else if ( function == 8 )
    {
        engtest_macops->dbg.pr_ser("ClearDebugPacketBuffer(%d)\r\n",id);
        ClearDebugPacketBuffer(engtest_macops,id);
    }
    else if ( function == 9 )
    {
        engtest_macops->dbg.pr_ser("ResetDebugPacket(%d)\r\n",id);
        ResetDebugPacket(engtest_macops,id);
    }
    else if ( function == 10 )
    {
        engtest_macops->dbg.pr_ser("SendAllDebugPackets\r\n");
        SendAllDebugPackets(engtest_macops);
    }
    else
    {
        engtest_macops->dbg.pr_ser("NO FUNCTION DEFINED (%d)\r\n",function);
    }

    engtest_macops->dbg.pr_ser("\n\r",function);

    return retval;
}

/*
   handle_CMD_ENGTEST_sub10 (CMD_ENGTEST_MEMORY_DUMP)

   Description:
   Dumps memory contents.

   Arg0:
   7:0 - Type
      0 = DEBUG_MEMORY_VREG
      1 = DEBUG_MEMORY_FMSH
      2 = DEBUG_MEMORY_OEM
      3 = DEBUG_MEMORY_ROM (Base Address 0x100000)
      4 = DEBUG_MEMORY_RAM (Base Address 0x200000)
   8:8 - Access Mode
      0 = Multiple Access Mode - Start/End Address (Memory Dump Packets)
      1 = Single Access Mode (Results in ENGTEST_RESULT)
   23:9 - Reserved

   Arg1:
   Multiple Address Range Access Mode
   15:0 - Start Address
   31:16 - End Addresss
      For DEBUG_MEMORY_ROM and DEBUG_MEMORY_RAM
      Address is defined in 16 Byte Blocks
          Address 0 is 0x000000, Address 1 is 0x000010, Address 2 is 0x000020, etc
   Single Address Range Access Mode
   31:0 - Single Address

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub10(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    DEBUG_MEMORY_DUMP_TYPES type = (DEBUG_MEMORY_DUMP_TYPES)(arg0 & 0xFF);
    int startAddress = arg1 & 0xFFFF;
    int endAddress = (arg1 >> 16) & 0xFFFF;
    int singleAddress = arg1;
    int singleData = 0;
    unsigned int *pSingleAddress;
    INT16U data16;
    INT32U data32;

    if  ( ((arg0 >> 8) & 1) == 1 )
    {
        switch ( type )
        {
        case DEBUG_MEMORY_VREG:
            singleAddress &= 0xFFFF;
            retval = engtest_macops->hostif.loc_rd_reg(singleAddress, &data32);
            singleData = data32;
            break;

        case DEBUG_MEMORY_TILDEN:
            singleAddress &= 0xFFFF;
            retval = engtest_macops->FM13RDif.rd_reg(singleAddress, &data16);
            singleData = data16;
            break;

        case DEBUG_MEMORY_OEM:
            singleAddress &= 0xFFFF;
            retval = engtest_macops->oemcfg.local_read(singleAddress, &data32);
            singleData = data32;
            break;

        case DEBUG_MEMORY_ROM:
            pSingleAddress = (unsigned int*)(((singleAddress >> 2) & 0xFFFFF) << 2);
            singleAddress = (int)pSingleAddress + 0x100000;
            if ( pSingleAddress < (unsigned int*)0x40000 )
            {
                singleData = (int)*pSingleAddress;
            }
            break;

        case DEBUG_MEMORY_RAM:
            pSingleAddress = (unsigned int*)((((singleAddress >> 2) & 0xFFFFF) << 2) + 0x200000);
            singleAddress = (int)pSingleAddress;
            if ( pSingleAddress >= (unsigned int*)0x200000 && pSingleAddress < (unsigned int*)0x210000 )
            {
                singleData = (int)*pSingleAddress;
            }
            break;

        default:
            break;
        }

        engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT_SEL, 0);
        engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT, singleAddress);
        engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT_SEL, 1);
        engtest_macops->hostif.loc_wr_reg(HST_ENGTEST_RESULT, singleData);

        engtest_macops->dbg.pr_ser("Single Memory Dump Type:%d Address:%X Data:%X\n\r",type,singleAddress,singleData);
    }
    else
    {
        engtest_macops->dbg.pr_ser("Multiple Memory Dump Type:%d Start:%X End:%X\n\r",type,startAddress,endAddress);
        MemoryDump(engtest_macops,type,startAddress,endAddress);
    }

    return retval;
}

/*
   handle_CMD_ENGTEST_sub11 (CMD_ENGTEST_SENSOR_INTERPOLATE)

   Description:
   Calculate sensor interpolations.

   Arg0:
   23:0 - Type
       0 = Forward Power (Default Start:0, End 1023, Scale:10)
       1 = Reverse Power (Default Start:0, End 1023, Scale:10)
       2 = Ambient Temperature (Default Start:0, End 1023, Scale:1)
       3 = Xcvr Temperature (Default Start:0, End 255, Scale:1)
       4 = Antenna Sense (Default Start:0, End 255, Scale:1000)
       5 = PA Temp (Default Start:0, End 255, Scale:1)
       6 = PA Current (Default Start:0, End 255, Scale:1000)

   Arg1:
   11:0 - Start Index
   23:12 - End Index
   31:24 - Scale
   If Arg1=0, defaults will be used.

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub11(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    return retval;
}



/*
   handle_CMD_ENGTEST_sub12 (CMD_ENGTEST_LBT_TEST)

   Description:
   Performs LBT measurement as configured in the MAC firmare when LBT is enabled at run time.

   Arg0:
   7:0 - Function Id
       0 = Perform Measurement with internal Cordic Configuration
       1 = Pre Measurement
       2 = Post Measurement
       3 = Perform Measurement with Cordic Configuration Override Value
       4 = Perform Measurement with Cordic Configuration Index Override Value
   23:4 - Iterations, 0 = 1 iteration

   Arg1:
   31:0 - Cordic Configuration

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub12(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    return retval;
}

/*
   handle_CMD_ENGTEST_sub13 (CMD_ENGTEST_UART_TEST)

   Description:
   Send a test string to UART.
   The Host UART String option is only available when the host interface type is not UART.
   Debug UART String is '[%d] Debug UART Test String.\r\n' where %d is the String Id.
   Host UART String is '[%d] Host UART Test String.\r\n' where %d is the String Id.

   Arg0:
   23:0 - UART Type
     0 = Debug UART
     1 = Host UART

   Arg1:
   31:0 - String Id

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub13(unsigned int arg0, unsigned int arg1)
{
    static int hostUartInitialized = 0;

    int retval = 0;
    int type = arg0;
    int stringId = arg1;
    unsigned int macInfo = 0;
    unsigned int baud_rate = 0;

    // Test String will be sent to Host UART if interface configured for UART
    retval |= engtest_macops->hostif.loc_rd_reg(MAC_INFO, &macInfo);
    if ( ((macInfo >> 4) & 1) == OEMCFG_PHYS_HOST_IF_UART )
    {
        if ( type == 1 )
        {
            engtest_macops->csm.SetMacErrorDiags(0x13,arg0,arg1);
            macerrno = HOSTIF_ERR_INVALIDENGTESTARG;
            retval = -1;
            return retval;
        }
    }


    if ( type == 0 )
    {
        retval |= engtest_macops->dbg.pr_ser("[%d] Debug UART Test String\r\n", stringId);
    }
    else if ( type == 1 )
    {
        unsigned char hostTestString[256];
        //unsigned int  hostTestStringLen = 0;

        if ( hostUartInitialized == 0 )
        {
            engtest_macops->oemcfg.local_read(OEMCFGADDR_HW_OPTIONS5, &baud_rate);
            //hostuart_lowlevel_init(engtest_macops,baud_rate);
            hostUartInitialized = 1;
        }

        sprintf((char *)hostTestString, "[%d] Host UART Test String\r\n", stringId);
        //hostTestStringLen = strlen((char const *)hostTestString);
        //hostuart_tx(hostTestString, &hostTestStringLen);
    }
    else
    {
        engtest_macops->csm.SetMacErrorDiags(0x13,arg0,arg1);
        macerrno = HOSTIF_ERR_INVALIDENGTESTARG;
        retval = -1;
    }

    return retval;
}

/*
   handle_CMD_ENGTEST_sub14 (CMD_ENGTEST_LED_TEST)

   Description:
   Board LED Tests.  LED 0-2 and GPIO 0-3 can be set for test purposes.

   Arg0:
   3:0 - LED Selection
       0 = Sequence through all LEDs.  GPIO0, GPIO1, GPIO2, GPIO3, LED0, LED1, LED2
       1 = GPIO0
       2 = GPIO1
       3 = GPIO2
       4 = GPIO3
       5 = LED0
       6 = LED1
       7 = LED2

   4:4 - LED On Level
       0 = High
       1 = Low

   5:5 - Force LED On Enable
       0 = Disbale
       1 = Enable

   6:6 - Force LED Off Enable
       0 = Disbale
       1 = Enable

   Arg1:
   31:0 - On Duration in milliseconds, 0 = 500ms

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub14(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;


    return retval;
}

/*
   handle_CMD_ENGTEST_sub15 (CMD_ENGTEST_GPIO_CONTROL)

   Description:
   Generic GPIO Control

   Arg0:
   23:0 - Option
       0 = Clear GPO
       1 = Set GPO
       2 = Read GPI
       3 = Configure as GPO
       4 = Configure as GPI with no pullup
       5 = Configure as GPI with pullup
       6 = Get all GPO configuration
       7 = Get all GPI configuration
       8 = Get all GPI Pullup configuration

   Arg1:
   31:0 - GPIO Number

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub15(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    unsigned int option = arg0;
    unsigned int gpio = arg1;

    engtest_macops->dbg.pr_ser("Generic GPIO Control [Option:%d, GPIO:%d] ", option, gpio);



    return retval;
}

/*
   handle_CMD_ENGTEST_sub16 (CMD_ENGTEST_TX_CONTROL)

   Description:
   Generic Transmitter Control

   Arg0:
   23:0 - Option
     0 = Disable Transmitter
     1 = Enable Transmitter
     2 = Set Power Scaler I and Q to same value
     3 = Set Power Scaler I and Q
     4 = Set Tx Gain
     5 = Set Tx Gain Code Index
     6 = Set Power Scaler to Unity
     7 = Set Power Scaler I and Q to same value (8-Bit Mode)
            fm-1 - Set all 8-bits
            fm-2 - Set upper 8-bit of 12-bit word

   Arg1:
   31:0 - Control Value
     Option 0 (Disable)
       31:0 - Reserved
     Option 1 (Enable)
       31:0 - Reserved
     Option 2 (Power Scaler Same)
       11:0 - I and Q Value
       31:12 - Reserved
     Option 3 (Power Scaler)
       15:0 - I Value
       31:16 - Q Value
     Option 4 (Tx Gain)
       2:0 - txfilt_gain
       5:3 - txmix_gain
       9:6 - txmix_pwr
       13:10 - pa_ssb
       19:14 - pa_power
       24:20 - pa_mid_match
       31:25 - reserved
     Option 5 (TX Gain Code Index)
       31:0 - Gain Index
     Option 6 (Power Scaler Unity)
       31:0 - Reserved
     Option 7 (Power Scaler Same, 8-bit)
       7:0 - I and Q Value
       31:8 - Reserved
     Option 8 (Power Scaler, 8-bit)
       7:0 - I Value
       15:8 - Reserved
       23:16 - Q Value
       31:24 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub16(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    unsigned int option = arg0;
    unsigned int setting = arg1;

    engtest_macops->dbg.pr_ser("Tx Control [Option:%d, Setting:%X] ", option, setting);

    if ( option == 2 || option == 7 )
    {
        setting = setting | (setting << 16);
    }

    switch (option)
    {
    case 0:
    {
        engtest_macops->dbg.pr_ser("(Disable Tx) ");
        retval |= engtest_macops->rftc.api.llcwops.DisableExternalPa(engtest_macops);
    }
    break;
    case 1:
    {
        engtest_macops->dbg.pr_ser("(Enable Tx) ");
        //retval |= engtest_macops->rftc.pll.LockFreqChan(engtest_macops,0);
        retval |= engtest_macops->rftc.api.llcwops.EnableExternalPa(engtest_macops);
    }
    break;
    case 2:
    case 3:
    case 7:
    case 8:
    {
        rftc_set_externalpabias((float)arg1/1000);
        engtest_macops->dbg.pr_ser("(PA Power DAC %d,%d) ",arg1, arg1*145/100);
    }
    break;

    case 4:

        break;
    case 5:
    {
        engtest_macops->dbg.pr_ser("(Gain Index %d) ", setting);
        if ( setting >= MAX_SIZE_GROSS_GAIN_TABLE )
        {
            engtest_macops->csm.SetMacErrorDiags(0x16,arg0,arg1);
            macerrno = HOSTIF_ERR_INVALIDENGTESTARG;
            retval = -1;
            goto done_exit;
        }

        retval |= set_GrossGains(engtest_macops,
                                 gross_gain_table[setting].pa_ctrl_1,
                                 gross_gain_table[setting].pa_ctrl_2,
                                 gross_gain_table[setting].txmix_pwr,
                                 gross_gain_table[setting].txlpf_ctl,
				                         gross_gain_table[setting].pa_apc);
    }
    break;
    case 6:
    {
        engtest_macops->dbg.pr_ser("(Power Scaler Unity) ");
    }
    break;
    default:
    {
        engtest_macops->csm.SetMacErrorDiags(0x16,arg0,arg1);
        macerrno = HOSTIF_ERR_INVALIDENGTESTARG;
        retval = -1;
    }
    break;
    }

done_exit:

    if ( retval == 0 )
    {
        engtest_macops->dbg.pr_ser("Success\r\n");
    }
    else
    {
        engtest_macops->dbg.pr_ser("Error 0x%X\r\n", macerrno);
    }

    return retval;
}


/*
   handle_CMD_ENGTEST_sub17 (CMD_ENGTEST_DAC_CONTROL)

   Description:
   Generic DAC Control

   Arg0:
   23:0 - Option
     0 = Set DAC0 with auto-enable
     1 = Set DAC1 with auto-enable
     2 = Set DAC0
     3 = Set DAC1
     4 = Enable DAC0
     5 = Enable DAC1
     6 = Disable DAC0
     7 = Disable DAC1

   Arg1:
   7:0 - DAC Value
   31:8 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub17(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;


    return retval;
}

/*
   handle_CMD_ENGTEST_sub18 (CMD_ENGTEST_DRM_FILTER)

   Description:

   DRM Filter Configuration

   Arg0:
   23:0 - Reserved

   Arg1:
   0:0 - Configuration (Based on OEM Setting)
     0 = Disable DRM Filter
     1 = Enable DRM Filter
   3:1 - Reserved
   4:4 - External DRM Filter Enable Override
     0 = Do not override
     1 = Override
   5:5 - External DRM Filter Enable Override Value
     0 = Disable
     1 = Enable
   7:6 - Reserved
   8:8 - Internal DRM Filter Enable Override
     0 = Do not override
     1 = Override
   9:9 - Internal DRM Filter Enable Override Value
     0 = Disable
     1 = Enable
   10:10 - Internal and External DRM Filter Enable Override
     0 = Do not override
     1 = Override
   11:11 - Internal and External  DRM Filter Enable Override Value
     0 = Disable
     1 = Enable
   31:12 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub18(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    return retval;
}

/*
   handle_CMD_ENGTEST_sub19 (CMD_ENGTEST_RECEIVER_TEST)

   Description:

   Receiver Test with Test Tag

   Arg0:
   23:0 - Iterations

   Arg1:
   0:11 - Receive Bits (0 = 128 bits)
   12:12 - Send Result Data Packets
   13:13 - Send Raw Rx Data Packets
   14:14 - Send Raw Ref Data Packets
   15:15 - Send Raw Compare Data Packets
   16:16 - Reset RNG Seed (No Receive Function, Reset Only)
   17:17 - Print Debug Messages
   18:18 - Noise Measurement

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately
 */
static int handle_CMD_ENGTEST_sub19(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    return retval;
}

unsigned char _LFST_32BIT(unsigned int resetSeed)
{
    static unsigned int seed = 0xFFFFFFFF;

    if ( resetSeed )
    {
        seed = 0xFFFFFFFF;
        return 0;
    }

    unsigned int lfsr_n = seed;
    unsigned int fdbk_bit = 0;
    unsigned char lfsr_out = 0;

    for ( int index = 0; index < 8; index++ )
    {
        fdbk_bit = (lfsr_n & 1);
        lfsr_n = (lfsr_n >> 1) ^ (0x82091040 * fdbk_bit);
        lfsr_out |= ((lfsr_n >> 15) & 1) << (7 - index);
    }

    seed = lfsr_n;

    return lfsr_out;
}



/*
   handle_CMD_ENGTEST_sub1A (CMD_ENGTEST_RSSI_MEASUREMENT)
   Description:

   Setup and perform narrowband RSSI measurements.

   Arg0:
   7:0 - Function Id
       0 = Perform narrowband RSSI measurement
       1 = Pre Measurement - setup the transceiver for RSSI measurement.
       2 = Post Measurement - restore the transceiver settings prior to RSSI measurement.
   23:4 - Iterations, 0 = 1 iteration

   Arg1:
   31:0 - Reserved

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately

*/
static int handle_CMD_ENGTEST_sub1A(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;

    return retval;
}



/*
   handle_CMD_ENGTEST_sub1B (CMD_ENGTEST_SSP_STRESS)
   Description:

   Setup and perform SSP Interface stress test.

   Arg0:
   7:0   - SSP Sub test
       0 = Write,Write,Read,Read (10B, 10C)
       1 = Read,Read,Read,Read (10B)
       2 = Write,Read,Write,Read (10B, 10C)
       3 = Read,Read,Read,Read (user specfied address)
       4 = Write,Write,Read,Read (10B, 10C) sweeping clock doubler manual override values
     128 = Run all in sequence
   8:8   - CW Control, 0=do nothing, 1=turn CW on for tests
   10:9  - SSP Clock Speed, 0=default, 1=slow, 2=fast
   11:11 - Reserved
   23:12
     Option 0 (for SSP Sub test 3)
       23:12 - Address to read
     Option 1 (for SSP Sub test 4)
       19:12 - Initial Clock Doubler Manual Override value
       23:20 - Clock Doubler Manual Override step size

   Arg1:
   31:0 - Iterations to run each test

   Returns on success: 0
   Returns on failure: -1 and macerrno set appropriately

 */
static int handle_CMD_ENGTEST_sub1B(unsigned int arg0, unsigned int arg1)
{
    int retval = 0;
    return retval;
}

#endif //ENABLECMD_ENGTEST
