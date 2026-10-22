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
#include <rftcdbg.h>
#include <protdbg.h>
#include <string.h>
#include <engtest.h>

#ifdef CSM_DEBUGSHELL

#define CSM_LLTIMER_REG (DWT->CYCCNT)

/* CSM debug shell command handler function prototypes */
static int csmsh_quit(void);
static int csmsh_help(void);
static int csmsh_reboot(void);
static int csmsh_fmtoemcfg(void);
static int csmsh_setserialnum(void);
static int csmsh_setmfgname(void);
static int csmsh_setprodname(void);


static int csmsh_rawiooutput(void);
static int csmsh_rawioinput(void);
static int csmsh_rftcdebug(void);
static int csmsh_protdebug(void);

static int csmsh_wr_rd_FM13RD(void);
static int csmsh_read_FM13RD(void);
static int csmsh_write_FM13RD(void);

static int csmsh_dumpmem(void);
static int csmsh_wroemcfg(void);
static int csmsh_dmpoemcfg(void);

static int csmsh_set_HST_DBG1(void);
static int csmsh_uartpassthru(void);

#ifdef CSM_DEBUGSHELL_EXTRAS
static int csmsh_dump_sp(void);
static int csmsh_dptri(void);
static int csmsh_dphigh(void);
static int csmsh_uarttxfrag(void);
static int csmsh_rxlooptest(void);
static int csmsh_txbwtest(void);
static int csmsh_mstest(void);
static int csmsh_ustest(void);
static int csmsh_diffustest(void);
static int csmsh_msustest(void);
static int csmsh_FM13RDtxtest(void);
static int csmsh_FM13RDrxtest(void);
static int csmsh_dataabort(void);
static int csmsh_jump(void);
static int csmsh_wrnv(void);
static int csmsh_tilpwron(void);
static int csmsh_tilpwroff(void);
static int csmsh_FM13RDsim(void);

static int csmsh_two_wr_FM13RD(void);

static int csmsh_cfgtilnIRQ(void);
static int csmsh_chktilnIRQ(void);
static int csmsh_run_engtest_cmd(void);

static int test_sll_funcs(void);
static int csmsh_macreg_rd_test(void);
static int csmsh_func_test(void);
static int csmsh_rd_til_auxadc(void);

#ifdef EN_FM15F366
static int csmsh_cfgants(void);
static int csmsh_cfgpwrpa(void);
static int csmsh_ledtoggletest(void);
#endif //EN_FM15F366

#endif //#ifndef CSM_DEBUGSHELL_EXTRAS

/* type defs for various function pointers used below */
typedef int (*jmpf0)(void);
typedef int (*jmpf1)(unsigned int arg0);
typedef int (*jmpf2)(unsigned int arg0, unsigned int arg1);
typedef int (*jmpf3)(unsigned int arg0, unsigned int arg1, unsigned int arg2);
typedef int (*jmpf4)(unsigned int arg0, unsigned int arg1, unsigned int arg2, unsigned int arg3);

/* eng sub command */
typedef int (*engtest_subcmd)(unsigned int arg0, unsigned int arg1);

/* command list for CSM debug shell.
   The common debug shell code will call these routines when a command
   character is executed */
const static struct dbgsh_cmdentry csmcmdlist[] =
{
    /* cmdchar  cmdhandler help */
    { "Q",             csmsh_quit,          "QUIT the CSM debug shell"},
    { "reboot",        csmsh_reboot,        "soft reboot the mac/board"},
    { "formatoem",     csmsh_fmtoemcfg,     "Format the oem configuration are in nv memory"},
    { "set_serial_num",csmsh_setserialnum,  "Set the device serial number in oem config"},
    { "set_prod_name", csmsh_setprodname,   "Set the product name in oem config"},
    { "set_mfg_name",  csmsh_setmfgname,    "Set the manufacturer name in oem config"},

    { "raw_ioout",     csmsh_rawiooutput,   "raw fmsh IO line output (any set of PAxx line)"},
    { "raw_ioin",      csmsh_rawioinput,    "raw fmsh IO line input  (any set of PAxx lines)"},
    { "read_FM13RD",   csmsh_read_FM13RD,   "Read a FM13RD register"},
    { "write_FM13RD",  csmsh_write_FM13RD,  "Write a FM13RD register"},
    { "wr_rd_FM13RD",  csmsh_wr_rd_FM13RD,  "Combined Write + Read register test"},

    { "dumpmem",       csmsh_dumpmem,       "Dump Memory"},
    { "write_oemcfg",  csmsh_wroemcfg,      "Write and oem config word (address and data)"},
    { "dump_oemcfg",   csmsh_dmpoemcfg,     "dump a range of oem config words"},
    { "set_hst_dbg1",  csmsh_set_HST_DBG1,  "Set the HST_DBG1 register bits"},
#ifdef RFTC_DEBUGSHELL
    { "rftc-shell",    csmsh_rftcdebug,     "RF Transceiver Control debug shell"},
#endif /* ifdef RFTC_DEBUGSHELL */
    { "prot-shell",    csmsh_protdebug,     "Protocol module debug shell"},
    { "uart-shell",    csmsh_uartpassthru,  "UART <-> Console Passthru"},

#ifdef CSM_DEBUGSHELL_EXTRAS
    { "dump_sp",       csmsh_dump_sp,       "dump the stack pointer (sp) register"},
    { "usb-dp-high",   csmsh_dphigh,        "Set USB DP High"},
    { "usb-dp-tri",    csmsh_dptri,         "Set USB DP Tristate"},
    { "uart-tx-frag",  csmsh_uarttxfrag,    "Fragmented packet handling in the serial interface."},
    { "abort-test",    csmsh_dataabort,     "Data Abort (cpu exception) test"},
    { "usb-rx-loop",   csmsh_rxlooptest,    "RX Loop back test"},
    { "usb-tx-bw",     csmsh_txbwtest,      "TX bandwidth test"},
    { "ms-delay",      csmsh_mstest,        "ms delay test"},
    { "us-delay",      csmsh_ustest,        "us delay test"},
    { "diff_us_test",  csmsh_diffustest,    "test how long the diff_us function takes"},
    { "msus-test",     csmsh_msustest,      "ms + us test (regression for wrap bug)"},
    { "FM13RD-tx",     csmsh_FM13RDtxtest,  "FM13RD TX test"},
    { "FM13RD-rx",     csmsh_FM13RDrxtest,  "FM13RD RX test"},
    { "jump",          csmsh_jump,          "Jump to code at an address"},
    { "wrnv",          csmsh_wrnv,          "Test writing to NV memory (aka flash)"},
    { "til_pwr_on",    csmsh_tilpwron,      "Enable power to FM13RD (dig, ana, rst)"},
    { "til_pwr_off",   csmsh_tilpwroff,     "Disable power to FM13RD (dig, ana, rst)"},
    { "run_FM13RD_sim",csmsh_FM13RDsim,     "Run FM13RD simulator for bus test"},
    { "two_wr_FM13RD", csmsh_two_wr_FM13RD, "Write 1 til. reg twice with 2 diff. values"},
    { "cfg_nIRQ",      csmsh_cfgtilnIRQ,    "Configured the nIRQ_FM13RD line"},
    { "check_nIRQ",    csmsh_chktilnIRQ,    "Check the level nIRQ_FM13RD line"},
    { "run_engtest",   csmsh_run_engtest_cmd, "Run an ENGTEST sub-command"},
    { "g_tp_test",     csmsh_g_tp_test,     "Validate elk gpio and FM13RD parallel together"},
    { "macreg_rd_test",csmsh_macreg_rd_test,"Mac register read timing test"},
    { "cfunc_test",    csmsh_func_test,     "RAM/ROM C Function timing test"},
    { "rd_til_auxadc", csmsh_rd_til_auxadc, "read all FM13RD aux adc channels"},

#ifdef EN_FM15F366
    { "cfg_ants",      csmsh_cfgants,       "Configure ANT_TX0, TX1, RX0, RX1 lines"},
    { "cfg_papwr",     csmsh_cfgpwrpa,      "Configure the nPWREN_PA line"},
    { "led-toggle",    csmsh_ledtoggletest, "LED toggle test"},
#endif //EN_FM15F366

    { "test-sll-funcs", test_sll_funcs,    "super low level func test"},

#endif  //CSM_DEBUGSHELL_EXTRAS

    /* leave this here as last command */
    { "?",             csmsh_help,          "HELP listing"}
};
/* length of command list */
static int csmcmdnum = sizeof(csmcmdlist) / sizeof(struct dbgsh_cmdentry);

/* mac operations poitner for use in the shell */
static struct macops* csmsh_macops;


/* Simple shell startup wrapper - so the shell can easily be called from mainmain.c*/
int csm_do_csmshell(struct macops* themacops)
{
    csmsh_macops = themacops;
    return dbgsh_start(csmsh_macops,
                       (struct dbgsh_cmdentry*)&csmcmdlist,
                       csmcmdnum,
                       "CSM Debug Shell v1.0");
}

/*
  csmsh_quit

  Description:
  Shell QUIT command handler
  Causes the shell to exit.

  Returns 1 always - causing the shell to exit normally
*/
static int csmsh_quit(void)
{
    csmsh_macops->dbg.pr_ser("\r\n...quiting CSM Debug Shell - have a nice day!\r\n\r\n");
    return 1;
}

/*
  csmsh_help

  Description:
  Shell HELP command handler
  Lists the help string for each command in the command list.

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_help(void)
{
    int x;

    csmsh_macops->dbg.pr_ser("\r\nCSM Debug Shell Help\r\n");
    csmsh_macops->dbg.pr_ser("Command ... Help Text\r\n");
    for (x = 0; x < csmcmdnum; x++)
    {
        csmsh_macops->dbg.pr_ser("%s\r\n   %s\r\n",
                                 csmcmdlist[x].cmdstr, csmcmdlist[x].help);
    }
    return 0;
}

/*
  reboots the board/MAC/Firmware etc
*/
static int csmsh_reboot(void)
{
    csmsh_macops->cpu.reset_device(RESET_DEVICE_MAGIC_KEY);
    return 0;
}

/*
  csmsh_fmtoemcfg

  Formats the OEM configuration area in flash by
*/
static int csmsh_fmtoemcfg(void)
{
    int tmpret = 0;
    unsigned char region_sel = 'Z';
    unsigned char hostif_sel = 'Z';
    unsigned char platform_sel = 'Z';
    unsigned char lbt_sel = 'Z';
    oemInitializationConfiguration_t configuration;

    configuration.raw = 0;

    /* Ask the user the region of operation */
    csmsh_macops->dbg.pr_ser("\r\nPlease select region: (0) FCC, (1) ETSI, (2) CHINA840, (3) CHINA920, (4) Japan, (5) FCC_Expand");
    tmpret = csmsh_macops->dbg.rd_ser((char*)&region_sel, 1);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("\r\nERROR: user aborted.\r\n");
        goto done_exit;
    }

    switch (region_sel)
    {
    case '0':
        configuration.fld.region = REGION_FCC;
        break;
    case '1':
        configuration.fld.region = REGION_ETSI;
        break;
    case '2':
        configuration.fld.region = REGION_CHINA_840;
    case '3':
        configuration.fld.region = REGION_CHINA_920;
        break;
    case '5':
        configuration.fld.region = REGION_FCC_EXPAND0;
        break;
    default:
        csmsh_macops->dbg.pr_ser("\r\nERROR: Unknown region selected.\r\n");
        goto done_exit;
    }

    if( REGION_JAPAN == configuration.fld.region )
    {
        /* If in Japan region, ask the user if LBT should be enabled */
        csmsh_macops->dbg.pr_ser("\r\nPlease select option for LBT: (0) Disable, (1) Enable");
        tmpret = csmsh_macops->dbg.rd_ser((char*)&lbt_sel, 1);

        if(tmpret != 0)
        {
            csmsh_macops->dbg.pr_ser("\r\nERROR: user aborted.\r\n");
            goto done_exit;
        }

        switch(lbt_sel)
        {
        case '0':
            configuration.fld.lbt_enable = 0;
            break;
        case '1':
            configuration.fld.lbt_enable = 1;
            break;
        default:
            csmsh_macops->dbg.pr_ser("\r\nERROR: Uknown LBT option selected.\r\n");
            goto done_exit;
        }
    }

    /* Ask the user the target platform */
    csmsh_macops->dbg.pr_ser("\r\nPlease select platform: (0) Elkhorn, (1) Hidden Glen");
    tmpret = csmsh_macops->dbg.rd_ser((char*)&platform_sel, 1);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("\r\nERROR: user aborted.\r\n");
        goto done_exit;
    }

    switch (platform_sel)
    {
    case '0':
        configuration.fld.platform = PLATFORM_FM15F366;
        break;
    case '1':
        configuration.fld.platform = PLATFORM_FM15F366_A;
        break;
    default:
        csmsh_macops->dbg.pr_ser("\r\nERROR: Unknown platform selected.\r\n");
        goto done_exit;
    }

    /* Ask the user whether they would like settings for USB or UART */
    csmsh_macops->dbg.pr_ser("\r\nPlease select host interface default: (A) USB, (B) UART");
    tmpret = csmsh_macops->dbg.rd_ser((char*)&hostif_sel, 1);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    if (  ('b' != hostif_sel)
            &&('B' != hostif_sel)
            &&('a' != hostif_sel)
            &&('A' != hostif_sel))
    {
        csmsh_macops->dbg.pr_ser("\r\nERROR: Unknown host interface selected.\r\n");
        goto done_exit;
    }

    if( (hostif_sel == 'B') || (hostif_sel == 'b') )
    {
        configuration.fld.hostif = OEMCFG_PHYS_HOST_IF_UART;
    }
    else
    {
        configuration.fld.hostif = OEMCFG_PHYS_HOST_IF_USB;
    }

    configuration.fld.enable = 1;

    if(csmsh_macops->oemcfg.initialization(OEMCFG_MAGIC_FORMAT_KEY,configuration) != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: initialization failed, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
    return 0;
}

/*
  csmsh_setserialnum
  Easy way to set the device serial number and
  test oem config code at the same time

  Returns 0 always
*/
static int csmsh_setserialnum()
{
    char buff[(OEMCFGBASESIZE_SERIAL_NUM*2)+1];
    unsigned int bufflen = (OEMCFGBASESIZE_SERIAL_NUM*2);
    int tmpret = 0;

    buff[(OEMCFGBASESIZE_SERIAL_NUM*2)] = 0x0;

    csmsh_macops->dbg.prompt_string_ser("Enter sevice serial number string (80 chars max)",
                                        (char*)buff, &bufflen);
    /* bounds check user input */
    if(bufflen < 1)
    {
        csmsh_macops->dbg.pr_ser("ERROR: no user input\r\n");
        goto done_exit;
    }
    /* output what the user typed */
    csmsh_macops->dbg.pr_ser("%d chars, data->%s<-\r\n", bufflen, buff);

    /* now call the generic usb string descriptor write function */
    tmpret = csmsh_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_SERIAL_NUM, buff, bufflen);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write string to oem cfg, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }
done_exit:
    return 0;
}

/*
  csmsh_setmfgname
  Easy way to set the device Manufacturer Name and
  test oem config code at the same time

  Returns 0 always
*/
static int csmsh_setmfgname()
{
    char buff[(OEMCFGBASESIZE_MFG_NAME*2)+1];
    unsigned int bufflen = (OEMCFGBASESIZE_MFG_NAME*2);
    int tmpret = 0;

    buff[(OEMCFGBASESIZE_MFG_NAME*2)] = 0x0;

    csmsh_macops->dbg.prompt_string_ser("Enter mfg name string (80 chars max)",
                                        (char*)buff, &bufflen);
    /* bounds check user input */
    if(bufflen < 1)
    {
        csmsh_macops->dbg.pr_ser("ERROR: no user input\r\n");
        goto done_exit;
    }
    /* output what the user typed */
    csmsh_macops->dbg.pr_ser("%d chars, data->%s<-\r\n", bufflen, buff);

    /* now call the generic usb string descriptor write function */
    tmpret = csmsh_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_MFG_NAME, buff, bufflen);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write string to oem cfg, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }
done_exit:
    return 0;
}

/*
  csmsh_setprodname
  Easy way to set the device Product Name and
  test oem config code at the same time

  Returns 0 always
*/
static int csmsh_setprodname()
{
    char buff[(OEMCFGBASESIZE_PROD_NAME*2)+1];
    unsigned int bufflen = (OEMCFGBASESIZE_PROD_NAME*2);
    int tmpret = 0;

    buff[(OEMCFGBASESIZE_PROD_NAME*2)] = 0x0;

    csmsh_macops->dbg.prompt_string_ser("Enter product name string (80 chars max)",
                                        (char*)buff, &bufflen);
    /* bounds check user input */
    if(bufflen < 1)
    {
        csmsh_macops->dbg.pr_ser("ERROR: no user input.\r\n");
        goto done_exit;
    }
    /* output what the user typed */
    csmsh_macops->dbg.pr_ser("%d chars, data->%s<-\r\n", bufflen, buff);

    /* now call the generic usb string descriptor write function */
    tmpret = csmsh_macops->oemcfg.wrusbstrdesc(OEMCFGBASE_PROD_NAME, buff, bufflen);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write string to oem cfg, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }
done_exit:
    return 0;
}


/*
  csmsh_rawiooutput

  Description:
  Allows user to output to any fmsh IO line (at their own risk)
*/
static int csmsh_rawiooutput()
{
#if 0	//tyw 
    unsigned int outmask = 0, outdata = 0;
    int tmpret = 0;

    csmsh_macops->dbg.pr_ser("WARNING - you should be familiar with the board schematic\r\n"
                             " before settings lines into output mode and driving them\r\n");
    /* prompt for line mask */
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a 32bit mask indicating which lines you want to set",
             &outmask);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* prompt for data*/
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a 32bit value for the line data\r\n"
             "only bits set to 1 in mask are affected.",
             &outdata);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* now configure those lines for output */
    tmpret = csmsh_macops->cpu.cfg_gpio(outmask, outmask, 0x00000000);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to configure lines, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

    /* now write the data */
    tmpret = csmsh_macops->cpu.wr_gpio(outmask, outdata);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write lines, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
#endif
    return 0;
}

/*
  csmsh_rawioinput

  Description:
  Allows user to READ (input) any set of fmsh IO lines (at their own risk)
*/
static int csmsh_rawioinput()
{
#if 0	//tyw 
    unsigned int inmask = 0, indata = 0, pullups = 0;
    int tmpret = 0;

    csmsh_macops->dbg.pr_ser("WARNING - you should be familiar with the board schematic\r\n"
                             " before settings lines into input mode\r\n");
    /* prompt for line mask */
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a 32bit mask indicating which lines you want read",
             &inmask);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* prompt for pull up values*/
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a 32bit value for pull up control\r\n"
             "bits set to 1 enable pull up (using mask previously entered\r\n",
             &pullups);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* now configure those lines for input */
    tmpret = csmsh_macops->cpu.cfg_gpio(inmask, 0x00000000, pullups);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to configure lines, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

    /* now write the data */
    tmpret = csmsh_macops->cpu.rd_gpio(inmask, &indata);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write lines, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
#endif

    return 0;
}

#ifdef RFTC_DEBUGSHELL
/*
  csmsh_rftcdebug

  Description:
  Simply launches the debug shell associated with the RF Transceiver Control
  code (RFTC).

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_rftcdebug(void) {
    //rftc_debugshell(csmsh_macops);
    return 0;
}
#endif /* ifdef RFTC_DEBUGSHELL */

/*
  csmsh_protdebug

  Description:
  Launches the debug shell for the protocol module.

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_protdebug(void) {
    //prot_debugshell(csmsh_macops);
    return 0;
}

/*
  allow the user to set HST_DBG1 register bits
*/
static int csmsh_set_HST_DBG1()
{
    int tmpret = 0;
    unsigned int val = 0;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a value for HST_DBG1",
             &val);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    /* now write the value to HST_DBG1 */
    tmpret = csmsh_macops->hostif.rem_wr_reg(HST_DBG1, val);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("rem_wr_reg failed with 0x%x, macerrno = 0x%X\r\n",
                                 tmpret, macerrno);
        goto done_exit;
    }
done_exit:
    return 0;
}

#ifdef CSM_DEBUGSHELL_EXTRAS
/*
  csmsh_dump_sp
  Test routine for the sll_get_sp debug function
*/
static int csmsh_dump_sp(void)
{
#if 0
    unsigned int spval = 0;
    spval = sll_get_sp();
    csmsh_macops->dbg.pr_ser("sp = 0x%X\r\n",spval);
#endif
    return 0;
}
#endif

/*
  csmsh_wr_rd_FM13RD
  write a register and then read it back with looping and serial
  display options
*/
static int csmsh_wr_rd_FM13RD(void)
{
    unsigned int count = 0, x, display = 1, promptint = 0;
    unsigned short addr = 0, data = 0, rddata = 0;
    unsigned int goodwr = 0, goodrd = 0, badwr = 0, badrd = 0, goodcmp = 0, badcmp = 0;
    char ynprompt[2];
    int tmpret = 0;
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter FM13RD register address to write/read",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    addr = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter data to write",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    data = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of times to loop writing/reading",
             &count);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    csmsh_macops->dbg.pr_ser("Display status to terminal? [y | n] (default is \'y\')\r\n");
    ynprompt[0] = 'y';
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'n')
    {
        display = 0;
    }
    else
    {
        csmsh_macops->dbg.pr_ser("Display status remains enabled\r\n");
    }

    csmsh_macops->dbg.pr_ser("About to write/read addr 0x%x %d times!\r\n", addr, count);
    csmsh_macops->dbg.pr_ser("Press enter to start test\r\n");
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    for ( x = 0; x < count; x++)
    {
        if(display)
        {
            csmsh_macops->dbg.pr_ser("start wr addr 0x%x data = 0x%x\r\n", addr, data);
        }
        /* write the register */
        tmpret = csmsh_macops->FM13RDif.wr_reg(addr, data);
        if(tmpret != 0)
        {
            badwr++;
            /* error */
            if(display)
            {
                csmsh_macops->dbg.pr_ser("FM13RDif.wr_reg returned error 0x%x\r\n", tmpret);
            }
        }
        else
        {
            goodwr++;
        }
        if(display)
        {
            csmsh_macops->dbg.pr_ser("end wr\r\n");
        }

        /* now read back */
        rddata = 0;
        tmpret = csmsh_macops->FM13RDif.rd_reg(addr, &rddata);
        if(tmpret != 0)
        {
            badrd++;
            /* error */
            if(display)
            {
                csmsh_macops->dbg.pr_ser("FM13RDif.rd_reg returned error 0x%x\r\n", tmpret);
            }
        }
        else
        {
            goodrd++;
            if(data == rddata)
            {
                goodcmp++;
            }
            else
            {
                if(display)
                {
                    csmsh_macops->dbg.pr_ser("cmp fail- wrdata = 0x%X rddata=0x%X\r\n",
                                             data, rddata);
                }
                badcmp++;
            }
        }
        if(display)
        {
            csmsh_macops->dbg.pr_ser("end rd\r\n");
        }
    } /* for(...*/

done_exit:
    csmsh_macops->dbg.pr_ser("%s done\r\n"
                             "  goodwr = %d\r\n"
                             "  badwr  = %d\r\n"
                             "  goodrd = %d\r\n"
                             "  badrd  = %d\r\n"
                             "  goodcmp= %d\r\n"
                             "  badcmp = %d\r\n"
                             "  last macerrno = 0x%X\r\n",
                             __FUNCTION__, goodwr, badwr,
                             goodrd, badrd, goodcmp, badcmp, macerrno);
    return 0;
}

/*
  csmsh_read_FM13RD
  Prompts the user for address and numober of times to read
  then calls the read FM13RDif function
*/
static int csmsh_read_FM13RD(void)
{
    unsigned int count = 0, x, display = 1,disprdtime = 0, promptint = 0, trig = 0, breakonerr = 0, cntstatus = 0;
    unsigned short addr = 0, data = 0;
    unsigned int llstart = 0, llend = 0, lldiff = 0, cmpval = 0, cmpgoods = 0, cmpbads = 0, ifgoods = 0, ifbads = 0;
    unsigned int nzmismat = 0, zmismat = 0;
    char ynprompt [2];
    int tmpret = 0;
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter FM13RD register address to read",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    addr = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter 16bit read compare value\r\n (FFFFFFFF means no compare)",
             &cmpval);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    csmsh_macops->dbg.pr_ser("Stop running on error? [y | n] (default is \'y\')\r\n");
    breakonerr = 1;
    ynprompt[0] = 'y';
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'n')
    {
        breakonerr = 0;
    }

    csmsh_macops->dbg.pr_ser("Trig ELK GPIO 0 on error? [y | n] (default is \'n\')\r\n");
    ynprompt[0] = 'n';
    trig = 0;
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'y')
    {
        trig = 1;
    }
    if(trig)
    {
        /* configure elk gpio 0 for use with trigger a scope */
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of times to loop reading (0xFFFFFFFF = until shift-x)",
             &count);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    cntstatus = 0;
    csmsh_macops->dbg.pr_ser("Display a status counter every 16K reads (default is \'y\')\r\n");
    ynprompt[0] = 'y';
    cntstatus = 1;
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'n')
    {
        cntstatus = 0;
    }

    csmsh_macops->dbg.pr_ser("Display read timing to terminal? [y | n] (default is \'n\')\r\n");
    ynprompt[0] = 'n';
    disprdtime = 0;
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'y')
    {
        disprdtime = 1;
    }

    csmsh_macops->dbg.pr_ser("Display verbose status to terminal? [y | n] (default is \'n\')\r\n");
    ynprompt[0] = 'n';
    display = 0;
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'y')
    {
        display = 1;
    }

    csmsh_macops->dbg.pr_ser("About to read 0x%x %X times!\r\n", addr, count);
    csmsh_macops->dbg.pr_ser("Press enter to start\r\n");
    csmsh_macops->dbg.rd_ser(ynprompt, 1);
    x = 0;
    while(1)
    {
        if(display)
        {
            csmsh_macops->dbg.pr_ser("start rd addr 0x%x \r\n", addr);
        }
        data = 0;
        //csmsh_macops->cpu.get_lltimer(&llstart);
        llstart = CSM_LLTIMER_REG;
        tmpret = csmsh_macops->FM13RDif.rd_reg(addr, &data);

        //csmsh_macops->cpu.get_lltimer(&llend);
        llend = CSM_LLTIMER_REG;
        lldiff = llend - llstart;
        if(disprdtime)
        {
            csmsh_macops->dbg.pr_ser("rd_tks,%d\r\n",lldiff);
        }
        if (tmpret != 0)
        {
            ifbads++;
            /* error */
            if(display)
            {
                csmsh_macops->dbg.pr_ser("FM13RDif.rd_reg returned error 0x%x, macerrno = 0x%X\r\n",
                                         tmpret, macerrno);
            }

            if(trig)
            {
                /* toggle line */

            }

            csmsh_macops->dbg.pr_ser("FM13RDif.rd_reg got unexpected macerrno 0x%X\r\n", macerrno);

            if(breakonerr)
            {
                goto done_exit;
            }
        }
        else
        {
            ifgoods++;
            if(cmpval != 0xFFFFFFFF)
            {
                /* now check data compare */
                if(data != cmpval)
                {
                    cmpbads++;
                    if(trig)
                    {
                        /* toggle line */

                    }
                    if(breakonerr)
                    {
                        goto done_exit;
                    }
                }
                else
                {
                    cmpgoods++;
                }
            }
        }
        if(display)
        {
            csmsh_macops->dbg.pr_ser("end rd data 0x%x \r\n", data);
        }

        /* display test counter*/
        if(cntstatus == 1 && (x % 0x4000 == 0))
        {
            csmsh_macops->dbg.pr_ser("Stats:\r\n"
                                     "  count        = %d\r\n"
                                     "  Cmp goods    = %d\r\n"
                                     "  Cmp bads     = %d\r\n"
                                     "  IF goods     = %d\r\n"
                                     "  IF bads      = %d\r\n"
                                     "  z mismat     = %d\r\n"
                                     "  nz mismat    = %d\r\n"
                                     "  act. mismat# = %d\r\n"
                                     "  macerrno     = 0x%X\r\n",
                                     x,
                                     cmpgoods,
                                     cmpbads,
                                     ifgoods,
                                     ifbads,
                                     zmismat,
                                     nzmismat,
                                     0xFFFFFFFF,
                                     macerrno);
        }
        if(((x % 0x4000) == 0) && csmsh_macops->dbg.is_rd_avail())
        {
            unsigned char abort = 'f';
            csmsh_macops->dbg.rd_ser((char*)&abort, 1);
            if(abort == 'X')
            {
                csmsh_macops->dbg.pr_ser("\r\nReceved user abort on count %d\r\n - exiting test!\r\n", x);
                goto done_exit;
            }
        }
        x++;
        if(count == 0xFFFFFFFF)
        {
            continue;
        }
        else if(x >= count)
        {
            break;
        }
    } /* while(1)...*/

done_exit:
    if(display)
    {
        csmsh_macops->dbg.pr_ser("llstart = 0x%X, llend = 0x%X, lldiff = 0x%X\r\n", llstart, llend, lldiff);
    }
    csmsh_macops->dbg.pr_ser("Final stats:\r\n"
                             "  count        = %d\r\n"
                             "  Cmp goods    = %d\r\n"
                             "  Cmp bads     = %d\r\n"
                             "  IF goods     = %d\r\n"
                             "  IF bads      = %d\r\n"
                             "  z mismat     = %d\r\n"
                             "  nz mismat    = %d\r\n"
                             "  act. mismat# = %d\r\n"
                             "  macerrno     = 0x%X\r\n",
                             x,
                             cmpgoods,
                             cmpbads,
                             ifgoods,
                             ifbads,
                             zmismat,
                             nzmismat,
                             0xFFFFFFFF,
                             macerrno);
    return 0;
}

/*
  csmsh_read_FM13RD
  Prompts the user for address and numober of times to read
  then calls the read FM13RDif function
*/
static int csmsh_write_FM13RD(void)
{
//  unsigned int count = 0, x, display = 1, promptint = 0;
//  unsigned short addr = 0, data = 0, goods = 0, bads = 0;
//  unsigned int llstart = 0, llend = 0, lldiff = 0;
//  char ynprompt[2];
//  int tmpret = 0;
//  tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter FM13RD register address to write",
//                                               &promptint);

//  if(tmpret != 0)
//  {
//    csmsh_macops->dbg.pr_ser("aborted\r\n");
//    goto done_exit;
//  }
//  addr = promptint;

//  tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter data to write",
//                                               &promptint);

//  if(tmpret != 0)
//  {
//    csmsh_macops->dbg.pr_ser("aborted\r\n");
//    goto done_exit;
//  }
//  data = promptint;

//  tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of times to loop writing",
//                                               &count);
//  if(tmpret != 0)
//  {
//    csmsh_macops->dbg.pr_ser("aborted\r\n");
//    goto done_exit;
//  }

//  csmsh_macops->dbg.pr_ser("Display status to terminal? [y | n] (default is \'y\')\r\n");
//  ynprompt[0] = 'y';
//  tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
//  if(ynprompt[0] == 'n')
//  {
//    display = 0;
//  }
//  else
//  {
//    csmsh_macops->dbg.pr_ser("Display status remains enabled\r\n");
//  }

//  csmsh_macops->dbg.pr_ser("About to write addr 0x%x %d times!\r\n", addr, count);
//  for ( x = 0; x < count; x++)
//  {
//    if(display)
//    {
//      csmsh_macops->dbg.pr_ser("start wr addr 0x%x data = 0x%x\r\n", addr, data);
//    }
//    //csmsh_macops->cpu.get_lltimer(&llstart);
//    llstart = CSM_LLTIMER_REG;
//    tmpret = csmsh_macops->FM13RDif.wr_reg(addr, data);
//    //csmsh_macops->cpu.get_lltimer(&llend);
//    llend = CSM_LLTIMER_REG;
//    lldiff = llend - llstart;
//    if(tmpret != 0)
//    {
//      bads++;
//      /* error */
//      if(display)
//      {
//        csmsh_macops->dbg.pr_ser("FM13RDif.wr_reg returned error 0x%x\r\n", tmpret);
//      }
//    }
//    else
//    {
//      goods++;
//    }
//    if(display)
//    {
//      csmsh_macops->dbg.pr_ser("end wr\r\n");
//    }
//  }

//  if(display)
//  {
//    csmsh_macops->dbg.pr_ser("llstart = 0x%X, llend = 0x%X, lldiff = 0x%X\r\n", llstart, llend, lldiff);
//  }

//done_exit:

//  csmsh_macops->dbg.pr_ser("%s done , goods = %d, bads = %d, last macerrno = 0x%X\r\n",
//                           __FUNCTION__, goods, bads, macerrno);
    return 0;
}

/*
  csmsh_dumpmem

  Description:
  Dump memory any address supported..user must know what they are doing.

  Returns on success:
  0

  Returns on failure:
  likely will crash the cpu on failure.
*/
static int csmsh_dumpmem()
{
    int retval = 0, promptret = 0;
    unsigned int baseaddr = 0, dumpnum = 0;

    /* quick warning */
    csmsh_macops->dbg.pr_ser("WARNING - this function will attempt "
                             "to do exactly as you request\r\n");
    /* prompt the user for the base address */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Please enter the address"
                " for the dump", &baseaddr);
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted..\r\n");
        goto done_exit;
    }

    /* prompt the user for the length */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Please enter the number of bytes"
                " to dump", &dumpnum);
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted..\r\n");
        goto done_exit;
    }

    /* now dump it */
    csmsh_macops->dbg.pr_ser("Dumping from 0x%X to 0x%X\r\n", baseaddr,
                             (baseaddr + dumpnum));
    csmsh_macops->dbg.dmphex((char*)baseaddr, dumpnum);

done_exit:
    return retval;
}

/*
  csmsh_wroemcfg
  Write an oem configuration word.
*/
static int csmsh_wroemcfg(void)
{
    unsigned int oemaddr = 0, oemdata = 0, verify = 0;
    int tmpret = 0;

    csmsh_macops->dbg.pr_ser("Valid OEM address are from 0x%x to 0x%x\r\n",
                             OEMCFGADDR_FIRST, OEMCFGADDR_LAST);

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter OEM config word ADDRESS",
             &oemaddr);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter OEM config word DATA",
             &oemdata);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->oemcfg.local_write(oemaddr, oemdata);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: write failed, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

    /* now verify */
    tmpret = csmsh_macops->oemcfg.local_read(oemaddr, &verify);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: verify read,  macerrno = 0x%X\r\n", macerrno);
        goto done_exit;
    }
    else if(oemdata != verify)
    {
        csmsh_macops->dbg.pr_ser("ERROR: verify read data mismatch\r\n");
        goto done_exit;
    }
    else
    {
        csmsh_macops->dbg.pr_ser("write succeeded\r\n");
    }

done_exit:
    return 0;
}

/*
  csmsh_dmpoemcfg
  Dump a range of oem configuration values
*/
static int csmsh_dmpoemcfg(void)
{
    unsigned int start = 0, end = 0, x = 0, data = 0;
    int tmpret = 0;

    csmsh_macops->dbg.pr_ser("Valid OEM address are from 0x%x to 0x%x (inclusive)\r\n",
                             OEMCFGADDR_FIRST, OEMCFGADDR_LAST);

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter start address",
             &start);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter end address",
             &end);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    for (x = start; x <= end; x++)
    {
        tmpret = csmsh_macops->oemcfg.local_read(x, &data);
        if(tmpret != 0)
        {
            csmsh_macops->dbg.pr_ser("ERROR: failed to read addr 0x%x, macerrno = 0x%X\r\n",
                                     x, macerrno);
            goto done_exit;
        }
        csmsh_macops->dbg.pr_ser("oemaddr=0x%X data=0x%X\r\n", x, data);
    }

done_exit:
    return 0;
}

int hostuart_rxarbsize(unsigned char *buff, unsigned int *bufflen, unsigned granularity);
/*
  csmsh_uartpassthru
  This function created to help with bluetooth / uart dongle initialization
  prior the the production mac code booting up.
*/
static int csmsh_uartpassthru()
{
//  int done = 0;
//  static char upt_rx[128];
//  unsigned int nb;
//  unsigned int tmpoemcfgval = 0;
//  volatile AT91PS_USART puart = AT91C_BASE_US1;      // Device interface to USART1.

//  if(csmsh_macops->oemcfg.local_read(OEMCFGADDR_HW_OPTIONS1,&tmpoemcfgval) != 0)
//    return 0;
//  if(OEMCFG_PHYS_HOST_IF_GET(tmpoemcfgval) != OEMCFG_PHYS_HOST_IF_UART)
//    return 0;

//  csmsh_macops->hostif.llif.setRawMode(RAW_MODE_RAW_NOCTLCMD);

//  while (!done)
//  {
//    if (csmsh_macops->dbg.is_rd_avail())
//    {
//      if (!csmsh_macops->dbg.rd_ser(upt_rx, 1))
//      {
//        if (upt_rx[0] == 0x03)
//        {
//          done = 1;
//          continue;
//        }
//        nb = 1;
//        csmsh_macops->dbg.wr_ser(upt_rx, nb);
//        while (!puart->US_CSR & 0x01)
//          ;
//        puart->US_THR = upt_rx[0];
//      }
//    }
//    nb = 128;
//    if (!csmsh_macops->hostif.llif.rx((unsigned char*)upt_rx, &nb))
//    {
//      if (nb)
//        csmsh_macops->dbg.wr_ser(upt_rx, nb);
//    }
//  }
//  csmsh_macops->hostif.llif.ioctl(HOSTIF_IOCTL_RX_RESYNC, 0);
//  csmsh_macops->hostif.llif.setRawMode(RAW_MODE_DISABLED);
    return 0;
}

/*****************************************************************************
  *********************************************************************
  EVERYTHING BELOW THIS LINE IS ABOVE AND BEYOND THE "MINIMAL CSM SHELL"
  ..."EXTRAS"
  *********************************************************************
*****************************************************************************/
#ifdef CSM_DEBUGSHELL_EXTRAS
/*
  csmsh_dptri

  Description:
  Set USB DP line TRI-STATE

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_dptri()
{
    //pPIOA->PIO_SODR = USB_DP_PULLUP;
    return 0;
}

/*
  csmsh_dphigh

  Description:
  Set USB DP line HIGH

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_dphigh()
{
    //pPIOA->PIO_CODR = USB_DP_PULLUP;
    return 0;
}


/*
  csmsh_jump

  Description:
  Jump to an arbitrary code address (function with up to 4 args);

  Returns on Success:
  if you're lucky and know what you're doing!
*/
static int csmsh_jump()
{
    unsigned int addr = 0, arg0 = 0, arg1 = 0, arg2 = 0, arg3 = 0, numargs = 0;
    int promptret = 0, retval = 0;
    jmpf0 func0;
    jmpf1 func1;
    jmpf2 func2;
    jmpf3 func3;
    jmpf4 func4;

    /* prompt for the address and all args */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter jump address.", &addr);
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* prompt for arg0 */
    numargs = 0;
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter arg0", &arg0);
    if(promptret == 0)
    {
        numargs++;
    }
    else
    {
        goto call_func;
    }

    /* prompt for arg1 */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter arg1", &arg1);
    if(promptret == 0)
    {
        numargs++;
    }
    else
    {
        goto call_func;
    }

    /* prompt for arg2*/
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter arg2", &arg2);
    if(promptret == 0)
    {
        numargs++;
    }
    else
    {
        goto call_func;
    }

    /* prompt for arg3*/
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter arg3", &arg3);
    if(promptret == 0)
    {
        numargs++;
    }
    else
    {
        goto call_func;
    }

call_func:
    switch(numargs)
    {
    case 0:
        func0 = (jmpf0)addr;
        retval = func0();
        break;

    case 1:
        func1 = (jmpf1)addr;
        retval = func1(arg0);
        break;

    case 2:
        func2 = (jmpf2)addr;
        retval = func2(arg0, arg1);
        break;

    case 3:
        func3 = (jmpf3)addr;
        retval = func3(arg0, arg1, arg2);
        break;

    case 4:
        func4 = (jmpf4)addr;
        retval = func4(arg0, arg1, arg2, arg3);
        break;
    }

    csmsh_macops->dbg.pr_ser("the func returned value 0x%x\r\n", retval);

done_exit:
    return 0;
}

/*
  csmsh_wrnv

  Description:
  Test writing a 32bit word to an arbitrary address in nv memory (aka flash)
*/
static int csmsh_wrnv()
{
    unsigned int addr, pagebase, pageoff, value;
    int promptret = 0;
    T_BOARD_NV_WR_WORD pagebuff[BOARD_NV_WR_SIZE_WORDS];

    /* clear our local page buffer */
    memset(pagebuff, 0x0, (BOARD_NV_WR_SIZE_WORDS*BOARD_NV_WR_WORD_SIZE));

    /* prompt for the flash address */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter 4 byte aligned address", &addr);
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }
    /* make sure address is word aligned */
    if((addr & (BOARD_NV_WR_WORD_SIZE-1)) != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: that address is not 4 byte aligned, aborting\r\n");
        goto done_exit;
    }

    /* prompt for the value to be written */
    promptret = csmsh_macops->dbg.prompt_hexint_ser("Enter value to write", &value);
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted\r\n");
        goto done_exit;
    }

    /* break the users address down into page and byte offset */
    pagebase = addr & (~(BOARD_NV_WR_SIZE_BYTES-1));
    pageoff  = addr & (BOARD_NV_WR_SIZE_BYTES-1);
    pageoff /= BOARD_NV_WR_WORD_SIZE;

    /* first read in the curret page data */
    promptret = csmsh_macops->cpu.rd_nv(pagebase,
                                        (unsigned char*)pagebuff,
                                        (BOARD_NV_WR_SIZE_WORDS*BOARD_NV_WR_WORD_SIZE));
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: nv read of page failed, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

    /* put the users data into our page buffer at the correct offset */
    pagebuff[pageoff] = value;

    /* write the page buffer back to flash */
    promptret = csmsh_macops->cpu.wr_nv(pagebase,
                                        (unsigned char*)pagebuff,
                                        (BOARD_NV_WR_SIZE_WORDS*BOARD_NV_WR_WORD_SIZE));
    if(promptret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: nv write failed, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
    return 0;
}

/*
  csmsh_tilpwron

  Description:
  Power on FM13RD - nPWREN_FM13RD, nPWREN_RF and FM13RD_RESET signals are
  affected.

  Returns: 0
*/
static int csmsh_tilpwron()
{
    csmsh_macops->FM13RDif.power_on();
    csmsh_macops->dbg.pr_ser("Now check signals nPWREN_FM13RD, nPWREN_RF, RESET_FM13RD\r\n");
    return 0;
}

/*
  csmsh_tilpwroff

  Description:
  Power off FM13RD - nPWREN_FM13RD, nPWREN_RF and FM13RD_RESET signals are
  affected.

  Returns: 0
*/
static int csmsh_tilpwroff()
{
    csmsh_macops->FM13RDif.power_off();
    csmsh_macops->dbg.pr_ser("Now check signals nPWREN_FM13RD, nPWREN_RF, RESET_FM13RD\r\n");
    return 0;
}

#ifdef EN_FM15F366
/*
  csmsh_cfgants

  Configure Antenna lines
*/
static int csmsh_cfgants()
{
#if 0
    unsigned int antcfg = 0, usercfg = 0, x = 0;
    unsigned int map[2] = {CPUIO_ANT0, CPUIO_ANT1};
    int tmpret = 0;

    /* first make sure they're all configured as outputs */
    tmpret = csmsh_macops->cpu.cfg_gpio((CPUIO_ANT0 | CPUIO_ANT1),
                                        (CPUIO_ANT0 | CPUIO_ANT1),
                                        0x00000000);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to config gpio ANTx lines as output\r\n"
                                 " macerrno = 0x%x\r\n", macerrno);
        goto done_exit;
    }

    /* now prompt the user for settings */
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter ANT config as a hex value\r\n"
             " bits 1:0 == ANT1:ANT0\r\n"
             " bits set to 1 drive line high, 0 drive low\r\n",
             &usercfg);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted..\r\n");
        goto done_exit;
    }

    /* loop settings up the value to write to gpio */
    for ( x = 0; x < 2; x++)
    {
        if(usercfg & (1 << x))
        {
            antcfg |= map[x];
        }
    }

    /* now write the value */
    tmpret = csmsh_macops->cpu.wr_gpio((CPUIO_ANT0 | CPUIO_ANT1),antcfg);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write gpio lines, macerrno = 0x%x\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
#endif
    return 0;
}

/*
  csmsh_cfgpwrpa

  configures the nPWREN_PA signal
*/
static int csmsh_cfgpwrpa()
{
#if 0
    char buff[2];
    unsigned int bufflen = 2;
    unsigned int outval = 0;
    int tmpret = 0;

    /* first make sure they're all configured as outputs */
    tmpret = csmsh_macops->cpu.cfg_gpio((CPUIO_PA_nPWREN_PA),
                                        (CPUIO_PA_nPWREN_PA),
                                        0x00000000);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to config gpio nPWREN_PA line as output\r\n"
                                 " macerrno = 0x%x\r\n", macerrno);
        goto done_exit;
    }


    csmsh_macops->dbg.prompt_string_ser("Enter 1 to set line high, 0 to set low",
                                        buff, &bufflen);
    /* bounds check user input */
    if(bufflen < 1)
    {
        csmsh_macops->dbg.pr_ser("ERROR: no user input.\r\n");
        goto done_exit;
    }

    switch(buff[0])
    {
    case '0':
        outval = 0;
        break;

    case '1':
        outval |= CPUIO_PA_nPWREN_PA;
        break;

    default:
        csmsh_macops->dbg.pr_ser("ERROR: you need to enter a 0 or 1\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->cpu.wr_gpio(CPUIO_PA_nPWREN_PA, outval);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to write gpio line, macerrno = 0x%x\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
#endif
    return 0;
}
#endif //EN_FM15F366

/*
  csmsh_dataabort

  Description:
  causes a data abort (CPU exception)

  Returns 0 always - causing the shell to continue processing commands etc
*/
extern void kill_myself_with_a_prefetch_abort(void);
static int csmsh_dataabort()
{
    char buff[2];
    unsigned int undefinstrs[8] =
    {
        0xF0000000,
        0xF0000000,
        0xF0000000,
        0xF0000000,
        0xF0000000,
        0xF0000000,
        0xF0000000,
        0xF0000000
    };
    unsigned int bufflen = 2;
    unsigned int* ptr = 0;
    unsigned int deref = 0;
    jmpf0 func0;

    csmsh_macops->dbg.prompt_string_ser("Enter 1 for data abort\r\n"
                                        "      2 for undefined instr\r\n"
                                        "      3 for prefetch abort\r\n"
                                        "      4 for func call to addr 0x00000000\r\n",
                                        buff, &bufflen);
    /* bounds check user input */
    if(bufflen < 1)
    {
        csmsh_macops->dbg.pr_ser("ERROR: no user input.\r\n");
        goto done_exit;
    }

    switch(buff[0])
    {
    case '1':
        /* straight forward data abort based on data deref of invalid mem address */
        ptr = (unsigned int*)0x003FEFEF;
        deref = *ptr;
        (void )deref;
        break;

    case '2':
        /* branch to an instruction at an valid mem address, with bogus instructions*/
        func0 = (jmpf0)undefinstrs;
        func0();
        break;

    case '3':
//        kill_myself_with_a_prefetch_abort();
        /* branch to an invalid mem address */
        break;

    case '4':
        /* call to address zero - should result in a screen of death because
           low level reset vector code checks LR for non-zero*/
        func0 = (jmpf0)0x00000000;
        func0();
        break;

    default:
        csmsh_macops->dbg.pr_ser("ERROR: bogus input.\r\n");
        goto done_exit;
    }

done_exit:
    return 0;
}

/*
  csmsh_FM13RDtxtest

  Description:
  Uses FM13RD interface functions to read/write FM13RD registers

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_FM13RDtxtest()
{
    int retval = 0;
    csmsh_macops->dbg.pr_ser("%s\r\n", __FUNCTION__);
    /* now do a "register write" ..this TX's over SSP */
    csmsh_macops->FM13RDif.wr_reg(0x0000, 0xAAAA);
    csmsh_macops->FM13RDif.wr_reg(0x0000, 0x1111);
    return retval;
}

/* test function called by csmsh_func_test */
//#pragma optimize=no_inline
static int ramtestfunc(unsigned int arg0, unsigned int arg1)
{
    int retval = CSM_LLTIMER_REG +arg0;
    return retval;
}

/* test function called by csmsh_func_test */
//#pragma optimize=no_inline
int romtestfunc(unsigned int arg0, unsigned int arg1)
{
    int retval = CSM_LLTIMER_REG +arg0;
    return retval;
}

/*
  csmsh_func_test
  Run time how long it takes to run a ram based C function
  Be sure to also double check assembly output to make sure optimizer
  is not fooling us.
*/
static int csmsh_func_test(void)
{
    unsigned int before = 0, after = 0, rawdiff = 0;
    volatile int tmp;
    before = CSM_LLTIMER_REG;
    tmp=ramtestfunc(before,after);
    after = CSM_LLTIMER_REG;
    if(after == before)
    {
        csmsh_macops->dbg.pr_ser("ramfunc_tks,<1 tick\r\n");
    }
    else
    {
        rawdiff = after >= before ? after - before : (0xFFFFFFFF - before) + after;
        csmsh_macops->dbg.pr_ser("ramfunc_tks,%d\r\n",rawdiff);
    }

    before = CSM_LLTIMER_REG;
    tmp = romtestfunc(before,after);
    after = CSM_LLTIMER_REG;

    rawdiff = after >= before ? after - before : (0xFFFFFFFF - before) + after;
    if(after == before)
    {
        csmsh_macops->dbg.pr_ser("romfunc_tks,<1 tick\r\n");
    }
    else
    {
        rawdiff = after >= before ? after - before : (0xFFFFFFFF - before) + after;
        csmsh_macops->dbg.pr_ser("romfunc_tks,%d\r\n",rawdiff);
    }

    return 0;
}

/*
  csmsh_macreg_rd_test

  Test / characterize timing for reading mac registers
*/
static int csmsh_macreg_rd_test(void)
{
    unsigned int before = 0, after = 0, rawdiff = 0,msdiff = 0, usdiff = 0;
    unsigned int readval = 0;

    /* print a header line */
    csmsh_macops->dbg.pr_ser("normal,before,after,msdiff,usdiff\r\n");
    before = CSM_LLTIMER_REG;
    csmsh_macops->hostif.loc_rd_reg(MAC_VER, &readval);
    after = CSM_LLTIMER_REG;
    rawdiff = after > before ? after - before : (0xFFFFFFFF - before) + after;
    msdiff = (rawdiff > ONE_LLTIMER_MS ? rawdiff / ONE_LLTIMER_MS : 0);
    usdiff = (rawdiff > ONE_LLTIMER_US ? rawdiff / ONE_LLTIMER_US : 0);
    csmsh_macops->dbg.pr_ser("normal,%d,%d,%d,%d\r\n",before,after,msdiff,usdiff);

    csmsh_macops->dbg.pr_ser("selector,before,after,msdiff,usdiff\r\n");
    before = CSM_LLTIMER_REG;
    csmsh_macops->hostif.loc_rd_reg(HST_RFTC_FRQCH_SEL, &readval);
    after = CSM_LLTIMER_REG;
    rawdiff = after > before ? after - before : (0xFFFFFFFF - before) + after;
    msdiff = (rawdiff > ONE_LLTIMER_MS ? rawdiff / ONE_LLTIMER_MS : 0);
    usdiff = (rawdiff > ONE_LLTIMER_US ? rawdiff / ONE_LLTIMER_US : 0);
    csmsh_macops->dbg.pr_ser("selector,%d,%d,%d,%d\r\n",before,after,msdiff,usdiff);

    csmsh_macops->dbg.pr_ser("banked,before,after,msdiff,usdiff\r\n");
    before = CSM_LLTIMER_REG;
    csmsh_macops->hostif.loc_rd_reg(HST_RFTC_FRQCH_CFG, &readval);
    after = CSM_LLTIMER_REG;
    rawdiff = after > before ? after - before : (0xFFFFFFFF - before) + after;
    msdiff = (rawdiff > ONE_LLTIMER_MS ? rawdiff / ONE_LLTIMER_MS : 0);
    usdiff = (rawdiff > ONE_LLTIMER_US ? rawdiff / ONE_LLTIMER_US : 0);
    csmsh_macops->dbg.pr_ser("banked,%d,%d,%d,%d\r\n",before,after,msdiff,usdiff);

    return 0;
}

/*
  csmsh_FM13RDrxtest

  Description:
  Performs some FM13RD / Mac serial interface bug regression testing using
  autoread and RX path with options to interleave turning autoread on and off.

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_FM13RDrxtest()
{
    int retval = 0, aronoff = 0, arenable = 0;
    (void)aronoff;
    (void)arenable;
#if 0
    char ynprompt[2];
    unsigned int count = 0, x = 0;
    unsigned int rddata = 0;
    unsigned int norxctr = 0, rxctr = 0, ver_nodata = 0;
    unsigned short vertmp = 0;
    int tmpret = 0;
    ynprompt[1] = '\0';


    csmsh_macops->dbg.pr_ser("This test enables auto read on FM13RD and then reads\r\n"
                             "until the read count is reached or the user aborts\r\n");

    csmsh_macops->dbg.pr_ser("Abort reads with Shift-X\r\n");

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter read count",
             &count);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    arenable = 0;
    csmsh_macops->dbg.pr_ser("Enable Autoread (neg. testing) (default is \'y\')\r\n");
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'n')
    {
        arenable = 0;
    }
    else
    {
        arenable = 1;
    }

    if(arenable)
    {
        aronoff = 0;
        csmsh_macops->dbg.pr_ser("Disable autoread every 0x4000 loops? (default is \'y\')\r\n");
        tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
        if(ynprompt[0] == 'n')
        {
            aronoff = 0;
        }
        else
        {
            aronoff = 1;
        }
    }

    /* cheezy flush of SSP RX */
    rddata = pSSC->SSC_RHR;
    rddata = pSSC->SSC_RHR;

    /* toggle dtest pins to proving we can write to FM13RD BEFORE autoread is enabled*/
    csmsh_macops->FM13RDif.wr_reg(0x0500, 0x40F); //dtest 0 and 1 low
    csmsh_macops->FM13RDif.wr_reg(0x0500, 0x403); //dtest 0 and 1 high
    csmsh_macops->FM13RDif.wr_reg(0x0500, 0x40F); //dtest 0 and 1 low

    /* enabled mission mode */

    if(arenable)
    {
        /* manuall enable the RX path */
        tmpret = csmsh_macops->FM13RDif.wr_reg(0x0204, 0x0003);
        /* verify write "took" */
        vertmp = 0;
        tmpret = csmsh_macops->FM13RDif.rd_reg(0x0204, &vertmp);
        if(!(vertmp & 0x0002))
        {
            csmsh_macops->dbg.pr_ser("verify(1) on 0x0204 failed! retval = 0x%X macerrno = 0x%X\r\n",tmpret, macerrno);
            goto done_exit;
        }

        /* write register 0x0109 to enable enough bits to get lots of RX data - but not lock the part from write access*/
        tmpret = csmsh_macops->FM13RDif.wr_reg(0x0109, 0x000C);
    }

    /* now start slurping as much data as we can take, outputing a status indicator
       every so  often to tell the user we're alive */
    for ( x = 0; x < count; x++)
    {
        /* wait for RX data on serial interface (SSP) */
        if(!(pSSC->SSC_SR & AT91C_SSC_RXRDY))
        {
            norxctr++;
        }
        else
        {
            rxctr++;
            /* pull in data */
            rddata = pSSC->SSC_RHR;
        }

        /* interleave autoread on/off with accesses */
        if((x % 0x4000 == 0) && aronoff)
        {
            /* wait 5 ms - good for scope capture */
            //csmsh_macops->cpu.delay_ms(5);

            /* verify no data is coming back after turning off bypass mode.
             - we're good to go when we try 0x100 times with no data.*/
            ver_nodata = 0;
            while(ver_nodata < 0x100)
            {
                /* toggle dtest pins to see if writes are getting through to */
                csmsh_macops->FM13RDif.wr_reg(0x0500, 0x403); //dtest 0 and 1 high
                csmsh_macops->FM13RDif.wr_reg(0x0500, 0x40F); //dtest 0 and 1 low

                /* try to turn autoread and manual override off */
                tmpret = csmsh_macops->FM13RDif.wr_reg(0x0109, 0x0000);

                if(!(pSSC->SSC_SR & AT91C_SSC_RXRDY))
                {
                    ver_nodata++;
                }
                else
                {
                    /* cheezy flush of SSP RX */
                    rddata = pSSC->SSC_RHR;
                    rddata = pSSC->SSC_RHR;

                    csmsh_macops->dbg.pr_ser("fail no data verify @: %u!\r\n", ver_nodata);
                    /* reset counter if we got something*/
                    ver_nodata = 0;
                }
                /* check user abort */
                if(csmsh_macops->dbg.is_rd_avail())
                {
                    unsigned char abort = 'f';
                    csmsh_macops->dbg.rd_ser((char*)&abort, 1);
                    if(abort == 'X')
                    {
                        csmsh_macops->dbg.pr_ser("\r\nReceved user abort on count %d - exiting test!\r\n", x);
                        goto done_exit;
                    }
                }
            }
            /* turn on autoread again */
            tmpret = csmsh_macops->FM13RDif.wr_reg(0x0109, 0x000C);

        }

        /* check here to see if the user is aborting the operation */
        if(((x % 0x4000) == 0) && csmsh_macops->dbg.is_rd_avail())
        {
            unsigned char abort = 'f';
            csmsh_macops->dbg.rd_ser((char*)&abort, 1);
            if(abort == 'X')
            {
                csmsh_macops->dbg.pr_ser("\r\nReceved user abort on count %d - exiting test!\r\n", x);
                goto done_exit;
            }
        }

        /* display test counter*/
        if(x % 0x4000 == 0)
        {
            csmsh_macops->dbg.pr_ser("count:   %d\r\n", x);
            csmsh_macops->dbg.pr_ser("rxctr:   %d\r\n", rxctr);
            csmsh_macops->dbg.pr_ser("norxctr: %d\r\n", norxctr);
        }
    }

done_exit:
    tmpret = csmsh_macops->FM13RDif.wr_reg(0x0109, 0x0000);
    tmpret = csmsh_macops->FM13RDif.wr_reg(0x0204, 0x0000);
    csmsh_macops->dbg.pr_ser("final stats:\r\n");
    csmsh_macops->dbg.pr_ser("count:   %d\r\n", x);
    csmsh_macops->dbg.pr_ser("rxctr:   %d\r\n", rxctr);
    csmsh_macops->dbg.pr_ser("norxctr: %d\r\n", norxctr);
#endif

    return retval;
}

#ifdef EN_FM15F366
/*
  csmsh_ledtoggletest

  Description:
  Toggles each of the LED0 - LED2

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_ledtoggletest()
{
    int retval, y, x, toggle;
    retval = 0;
    unsigned int ledidarr[3] = {CPUIO_LED0,CPUIO_LED1,CPUIO_LED2};

    /* LED1 */
    GPIOPinxConfig(GPIOD,CPUIO_LED0,Mode_Out_Up);
    LL_GPIO_SetOutputPin(GPIOD,CPUIO_LED0); // led1 off

    /* LED2, LED3 */
    GPIOPinxConfig(GPIOB,CPUIO_LED1,Mode_Out_Up);
    LL_GPIO_SetOutputPin(GPIOB,CPUIO_LED1);

    GPIOPinxConfig(GPIOB,CPUIO_LED2,Mode_Out_Up);
    LL_GPIO_SetOutputPin(GPIOB,CPUIO_LED2);

    /* Toggle all the leds */
    for ( y = 0; y < 3; y++)
    {
        csmsh_macops->dbg.pr_ser("Toggling LED%d\r\n", y);
        toggle = 0;
        for (x = 0; x < 7; x++)
        {
            if(toggle == 1)
            {
                if(y == 0)
                {
                    LL_GPIO_SetOutputPin(GPIOD,ledidarr[y]);
                }
                else
                {
                    LL_GPIO_SetOutputPin(GPIOB,ledidarr[y]);
                }
                toggle = 0;
            }
            else
            {
                if(y == 0)
                {
                    LL_GPIO_ResetOutputPin(GPIOD,ledidarr[y]);
                }
                else
                {
                    LL_GPIO_ResetOutputPin(GPIOB,ledidarr[y]);
                }
                toggle = 1;
            }
            /* delay 500 ms*/
            csmsh_macops->cpu.delay_ms(500);
        }
    }

    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 0,0,0);
    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 1,1,1);
    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 0,0,0);
    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 1,1,1);
    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 0,0,0);
    csmsh_macops->cpu.delay_ms(500);
    csmsh_macops->dbg.tog_led("%0%1%2", 1,1,1);

    return retval;
}

#endif //EN_FM15F366

/*
  csmsh_mstest

  Description:
  Calls the delay_ms function to delay 10 milliseconds and outputs
  a before / after timestamp (of the low level timer)

  Returns 0 always - causing the shell to continue processing commands etc
*/

static int csmsh_mstest()
{
    unsigned int before, after, diff, diffms, remns, funcdiff;
    int userdec = 0, userdelay = 0;
    int tmpret = 0;

    userdelay = 0;

#ifdef DEBUG_BUILD
    csmsh_macops->dbg.pr_ser("FYI - this is a DEBUG compile, timings may be different in a RELEASE compile\r\n");
#endif //DEBUG_BUILD

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter starting millisecond delay value",
             (unsigned int *)&userdelay);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter decrement value",
             (unsigned int *)&userdec);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }
    /* print out a header line */
    csmsh_macops->dbg.pr_ser("\r\n");
    csmsh_macops->dbg.pr_ser("user_time,ll_diff,ll_rem_ns,delay_ms_diff,diff_ms_res,diff_ms_us\r\n");

    while(userdelay >= 0)
    {
        before = CSM_LLTIMER_REG;
        csmsh_macops->cpu.delay_ms(userdelay);
        after = CSM_LLTIMER_REG;
        diff = after > before ? after - before : (0xFFFFFFFF - before + 1) + after;
        diffms = (diff > ONE_LLTIMER_MS ? diff / ONE_LLTIMER_MS : 0);
        remns = (diff > ONE_LLTIMER_MS ? (diff % ONE_LLTIMER_MS * LLTIMER_TICK_NS) : 0);
        csmsh_macops->dbg.pr_ser("%d,%d,%d,%d,", userdelay,diff,remns,diffms);
        /* now use cpu funcs */
        csmsh_macops->cpu.get_lltimer(&before);
        csmsh_macops->cpu.delay_ms(userdelay);
        funcdiff = csmsh_macops->cpu.diff_ms(before);
        csmsh_macops->dbg.pr_ser("%d,", funcdiff);

        before = CSM_LLTIMER_REG;
        csmsh_macops->cpu.diff_ms(before);
        after = CSM_LLTIMER_REG;
        funcdiff = after > before ? after - before : (0xFFFFFFFF - before + 1) + after;
        funcdiff = funcdiff > ONE_LLTIMER_US ? funcdiff / ONE_LLTIMER_US : 0;
        csmsh_macops->dbg.pr_ser("%d\r\n", funcdiff);

        userdelay -= userdec;
    }

done_exit:
    return 0;
}

/*
  csmsh_ustest

  Description:
  Calls the delay_us function to delay 10 microseconds and outputs
  a before / after timestamp (of the low level timer)

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_ustest()
{
    unsigned int before, after, diff, diffus, remns, funcdiff;
    int userdec = 0, userdelay = 0;
    int tmpret = 0;

#ifdef DEBUG_BUILD
    csmsh_macops->dbg.pr_ser("FYI - this is a DEBUG compile, timings may be different in a RELEASE compile\r\n");
#endif //DEBUG_BUILD

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter starting microsecond delay value",
             (unsigned int *)&userdelay);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter decrement value",
             (unsigned int *)&userdec);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: user aborted.\r\n");
        goto done_exit;
    }
    /* print out a header line */
    csmsh_macops->dbg.pr_ser("\r\n");
    csmsh_macops->dbg.pr_ser("user_time,ll_diff,ll_rem_ns,delay_us_diff,diff_us_res,diff_us_us\r\n");

    while(userdelay >= 0)
    {
        before = CSM_LLTIMER_REG;
        csmsh_macops->cpu.delay_us(userdelay);
        after = CSM_LLTIMER_REG;
        diff = after > before ? after - before : (0xFFFFFFFF - before + 1) + after;
        diffus = (diff > ONE_LLTIMER_US ? diff / ONE_LLTIMER_US : 0);
        remns = (diff > ONE_LLTIMER_US ? (diff % ONE_LLTIMER_US * LLTIMER_TICK_NS) : 0);
        csmsh_macops->dbg.pr_ser("%d,%d,%d,%d,", userdelay,diff,remns,diffus);
        /* now use cpu funcs */
        csmsh_macops->cpu.get_lltimer(&before);
        csmsh_macops->cpu.delay_us(userdelay);
        funcdiff = csmsh_macops->cpu.diff_us(before);
        csmsh_macops->dbg.pr_ser("%d,", funcdiff);

        before = CSM_LLTIMER_REG;
        csmsh_macops->cpu.diff_us(before);
        after = CSM_LLTIMER_REG;
        funcdiff = after > before ? after - before : (0xFFFFFFFF - before + 1) + after;
        funcdiff = funcdiff > ONE_LLTIMER_US ? funcdiff / ONE_LLTIMER_US : 0;
        csmsh_macops->dbg.pr_ser("%d\r\n", funcdiff);

        userdelay -= userdec;
    }

done_exit:
    return 0;
}

/*
  csmsh_diffustest
  Test how long the cpu.diff_us() function takes to run
  ..this is actually testing the library divide function
*/
static int csmsh_diffustest()
{
    csmsh_macops->dbg.pr_ser("you need to recompile for this test - with lltimer_devtest in cpuspec.c uncommented\r\n");
    return 0;
}

/*
  csmsh_msustest

  Description:
  Tests the low level timer and delay functions by running a variety of delays
  over a long period of time - note that about 70 minutes is required to test
  delay wrap logic.

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_msustest()
{
    int tmpret = 0;
    unsigned int outerloop, delayvar, delayus, delayms, x,y;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of outerloop interations",
             &outerloop);
    if(tmpret != 0)
    {
        outerloop = 10;
        csmsh_macops->dbg.pr_ser("defaulted outerloop to %d\r\n", outerloop);
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of delay variations",
             &delayvar);
    if(tmpret != 0)
    {
        delayvar = 5;
        csmsh_macops->dbg.pr_ser("defaulted delayvar to %d\r\n", delayvar);
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter seed ms delay",
             &delayms);
    if(tmpret != 0)
    {
        delayms = 1;
        csmsh_macops->dbg.pr_ser("defaulted delayms to %d\r\n", delayms);
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter seed us delay",
             &delayus);
    if(tmpret != 0)
    {
        delayus = 1;
        csmsh_macops->dbg.pr_ser("defaulted delayus to %d\r\n", delayus);
    }

    for(x = 0; x < outerloop; x++)
    {
        csmsh_macops->dbg.pr_ser("ol=%d\r\n", x);
        for(y = 0; y < delayvar; y++)
        {
            csmsh_macops->dbg.pr_ser("us=%d\r\n", (delayus+y));
            /* delay some number of micros */
            csmsh_macops->cpu.delay_us((delayus + y));

            /* delay some number of millis */
            csmsh_macops->dbg.pr_ser("ms=%d\r\n", (delayms+y));
            csmsh_macops->cpu.delay_ms((delayms + y));
        }
    }

    return 0;
}

static int csmsh_uarttxfrag()
{
    static unsigned char txbuff[132] = "01234567890123456789012345678901abcdefghijklmnopqrstuvwxyzABCDEF01234567890123456789012345678901abcdefghijklmnopqrstuvwxyzABCDEFZZFF";
    int bytes_sent = 0;
    unsigned int txbufflen  = 132;

    /* indicate to user how to abort */
    csmsh_macops->dbg.pr_ser("hit 'x' key to abort test!\r\n");

    /* re-initialize the support! */
    //hostusb_init(csmsh_macops);

    /* link manager loop - ensure connection maintained */
    while(1)
    {
        /* check here to see if the user is aborting the operation */
        if(csmsh_macops->dbg.is_rd_avail())
        {
            unsigned char abort;
            csmsh_macops->dbg.rd_ser((char*)&abort, 1);
            if(abort == 'x')
            {
                csmsh_macops->dbg.pr_ser("\r\nReceved user abort key - exiting test!\r\n");
                goto don2e_exit;
            }
        }
        bytes_sent = 0;
        txbufflen  = 33;

        while( bytes_sent < 132 )
        {
            csmsh_macops->hostif.llif.tx(&txbuff[bytes_sent],&txbufflen);
            bytes_sent += txbufflen;

            txbufflen = 33;
        }

        csmsh_macops->hostif.llif.flush();
    }

don2e_exit:

    return 0;
}

/*
  csmsh_rxlooptest

  Description:
  Test code that loops RX data back to the host
  (also does enumeration

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_rxlooptest()
{
    int retval = 0;
    int lptxret = 0;
    unsigned int lptxlen = 0;
    unsigned char rxbuff[64];
    unsigned int rxbufflen = 64;
    int rxret = 0;

    /* indicate to user how to abort */
    csmsh_macops->dbg.pr_ser("hit 'x' key to abort test!\r\n");

    /* link manager loop - ensure connection maintained */
    while(1)
    {
        /* check here to see if the user is aborting the operation */
        if(csmsh_macops->dbg.is_rd_avail())
        {
            unsigned char abort;
            csmsh_macops->dbg.rd_ser((char*)&abort, 1);
            if(abort == 'x')
            {
                csmsh_macops->dbg.pr_ser("\r\nReceved user abort key - exiting test!\r\n");
                goto done_exit;
            }
        }
        /* need to run the host link manager out here to ensure
           the link is properly maintained before waiting for a host
           transactions to come in.*/
        rxret = csmsh_macops->hostif.linkmgr();
        if(rxret == HOSTIF_IO_CRITERR)
        {
            csmsh_macops->dbg.pr_ser("ERROR: hostif linkmgr indicated critical failure, macerrno = 0x%X\r\n",
                                     macerrno);
            goto done_exit;
        }

        /* link manager returned ok, which means we're connected - do RX LOOPBACK*/
        if(rxret == HOSTIF_IO_OK)
        {
            /* attempt a recieve */
            //rxbufflen = 64;
            rxbufflen = 128;
            rxret = csmsh_macops->hostif.llif.rx(rxbuff, &rxbufflen);
#ifdef HOSTDBG_RXLENDBG
            csmsh_macops->dbg.pr_ser("%s got %d bytes from host\r\n",
                                     __FUNCTION__, rxbufflen);
#endif //HOSTDBG_RXLENDBG
            if(rxret == HOSTIF_IO_OK && rxbufflen > 0)
            {
                /* actually got something from host
                   this loop handles TXing back to host */
                while(1)
                {
                    lptxlen = rxbufflen;
                    lptxret = csmsh_macops->hostif.llif.tx(rxbuff, &lptxlen);
                    if(lptxret == HOSTIF_IO_OK)
                    {
                        if(lptxlen > 0)
                        {
                            /* good - TX'd it, break out of TX loop */
                            break;
                        }
                        else
                        {
                            /* no error - but nothing TX'd - do tx loop again*/
                            lptxlen = rxbufflen;
                        }
                    }
                    else if (lptxret == HOSTIF_IO_CRITERR)
                    {
                        /* critical error - break out of function!*/
                        csmsh_macops->dbg.pr_ser("ERROR: %s, critical error after tx, macerrno = 0x%X\r\n",
                                                 __FUNCTION__, macerrno);
                        goto done_exit;
                    }
                    else
                    {
                        csmsh_macops->dbg.pr_ser("ERROR: %s, loopback tx failed, ret=%d, macerrno = 0x%X\r\n",
                                                 __FUNCTION__, lptxret, macerrno);
                        /* some non-critical error occurred break out of this tx loop*/
                        break;
                    }
                }
            }
            else if(rxret == HOSTIF_IO_CRITERR)
            {
                csmsh_macops->dbg.pr_ser("ERROR: hostif linkmgr indicated critical failure, macerrno = 0x%X\r\n",
                                         macerrno);
                goto done_exit;
            }
            else
            {
                /* non-critical - loop again */
                continue;
            }
        } //if(rxret == HOSTIF_IO_OK

    } /* while(1) */

done_exit:
    /* tri-state DP - makes host think we're gone away */
    csmsh_dptri();
    return retval;
}

/*
  csmsh_txbwtest

  Description:
  Tranmit bandwidth test - tranmits a ton of data to the host
  in order to characterize the MACs raw ability to fully utilize
  the USB (keep up with host INs)

  Returns 0 always - causing the shell to continue processing commands etc
*/
static int csmsh_txbwtest()
{
    int retval = 0;
#if 0
    int lptxret = 0;
    int rxret = 0;
    static unsigned char txbuff[132] = "01234567890123456789012345678901abcdefghijklmnopqrstuvwxyzABCDEF01234567890123456789012345678901abcdefghijklmnopqrstuvwxyzABCDEFZZFF";
    unsigned int txbufflen    = 128;
    unsigned int nc_fail_low  = 0;
    unsigned int nc_fail_high = 0;
    unsigned int notx_low  = 0;
    unsigned int notx_high = 0;
    unsigned int oktx_high = 0;
    unsigned int oktx_low  = 0;
    unsigned int bytes_tx   = 0;
    unsigned int start_time = 0;
    unsigned int end_time   = 0;
    /* indicate to user how to abort */
    csmsh_macops->dbg.pr_ser("hit 'x' key to abort test!\r\n");

    /* re-initialize the support! */
    hostusb_init(csmsh_macops);
    // hostuart_init(csmsh_macops);

    csmsh_macops->cpu.get_msctr(&start_time);

    /* link manager loop - ensure connection maintained */
    while(1)
    {
        /* check here to see if the user is aborting the operation */
        if(csmsh_macops->dbg.is_rd_avail())
        {
            unsigned char abort;
            csmsh_macops->dbg.rd_ser((char*)&abort, 1);
            if(abort == 'x')
            {
                csmsh_macops->dbg.pr_ser("\r\nReceved user abort key - exiting test!\r\n");
                goto done_exit;
            }
        }
        /* need to run the host link manager out here to ensure
           the link is properly maintained before waiting for a host
           transactions to come in.*/
        rxret = csmsh_macops->hostif.linkmgr();
        if(rxret == HOSTIF_IO_CRITERR)
        {
            csmsh_macops->dbg.pr_ser("ERROR: hostif linkmgr indicated critical failure, macerrno = 0x%X\r\n",
                                     macerrno);
            goto done_exit;
        }

        /* if link manager returned OK - we are connected and good to go*/
        if(rxret == HOSTIF_IO_OK)
        {
            txbufflen = 128;
            lptxret = csmsh_macops->hostif.llif.tx(txbuff, &txbufflen);
            if(lptxret == HOSTIF_IO_OK)
            {
                bytes_tx += txbufflen;

                /* no critical errors */
                if(txbufflen != 128)
                {
                    if(notx_low == 0xFFFFFFFF)
                    {
                        notx_high++;
                        notx_low = 0;
                    }
                    else
                    {
                        notx_low++;
                    }
                }
                else
                {
                    if(oktx_low == 0xFFFFFFFF)
                    {
                        oktx_high++;
                        oktx_low = 0;
                    }
                    else
                    {
                        oktx_low++;
                    }
                }
            }
            else if(lptxret > 0)
            {
                /* count non-critical failures */
                if(nc_fail_low == 0xFFFFFFFF)
                {
                    nc_fail_high++;
                    nc_fail_low = 0;
                }
                else
                {
                    nc_fail_low++;
                }
            }
            else if (lptxret == -1)
            {
                /* critical error - break out of function!*/
                csmsh_macops->dbg.pr_ser("ERROR: critical error after tx, macerrno = 0x%X\r\n",
                                         macerrno);
                goto done_exit;
            }
        }
    } /* while(1) */

    csmsh_macops->hostif.llif.flush();

done_exit:
    csmsh_macops->cpu.get_msctr(&end_time);

    /* print some stats */
    csmsh_macops->dbg.pr_ser("test stats\r\n");
    csmsh_macops->dbg.pr_ser(" oktx_high ...... 0x%x\r\n", oktx_high);
    csmsh_macops->dbg.pr_ser(" oktx_low ....... 0x%x\r\n", oktx_low);
    csmsh_macops->dbg.pr_ser(" nc_fail_high ... 0x%x\r\n", nc_fail_high);
    csmsh_macops->dbg.pr_ser(" nc_fail_low .... 0x%x\r\n", nc_fail_low);
    csmsh_macops->dbg.pr_ser(" notx_high ...... 0x%x\r\n", notx_high);
    csmsh_macops->dbg.pr_ser(" notx_low ....... 0x%x\r\n", notx_low);
    csmsh_macops->dbg.pr_ser(" Bytes TX ....... %d\r\n", bytes_tx);
    csmsh_macops->dbg.pr_ser(" Time (ms) TX ... %d\r\n", end_time - start_time);

    /* tri-state DP - makes host think we're gone away */
    csmsh_dptri();
#endif
    return retval;
}


/*
  csmsh_rd_til_auxadc
  Tests reading all of FM13RD aux adc channels.
*/
static int csmsh_rd_til_auxadc(void)
{
#if 0
    unsigned int x = 0, llstart, llend, lldiff;
    unsigned short chan = 0, auxadcdata = 0, isr = 0;

    /* print header row*/
    csmsh_macops->dbg.pr_ser("til_aux_adc,ticks,chan,val\r\n");
    /* loop reading channels 1 through 11 */
    for(x = 1; x <= 11; x++)
    {
        /* clear manual override first (this was gleaned from xcvradc.c - and
           appears to be required even though not documented as such in the FM13RD MAS / IAS*/
        csmsh_macops->FM13RDif.wr_reg(0x0284, 0x0000);
        auxadcdata = 0;
        isr = 0;

        chan = 0x0030 | x;
        llstart = CSM_LLTIMER_REG;
        csmsh_macops->FM13RDif.wr_reg(0x0284, chan);
        /* poll isr waiting until ADC done set - then read the aux adc data */
        while(1)
        {
            csmsh_macops->FM13RDif.rd_reg(0x0107, &isr);
            if(isr & 0x0080)
            {
                //maccmd_macops->dbg.pr_ser("til reg 0x0107 = 0x%X\r\n", (unsigned int)tilregtemp);
                auxadcdata = 0;
                /* ISR indicates conversion done - good - break from isr loop */
                csmsh_macops->FM13RDif.rd_reg(0x010D, &auxadcdata);
                llend = CSM_LLTIMER_REG;
                break;
            }
        }
        lldiff = llend >= llstart ? llend - llstart : (0xFFFFFFFF - llstart) + llend;
        csmsh_macops->dbg.pr_ser("til_aux_adc,%d,%d,%d\r\n",lldiff,x,auxadcdata);
    }
#endif
    return 0;
}


/*
  csmsh_two_wr_FM13RD

  Write two differnent values to a single FM13RD register - useful
  for toggling bits etc.
*/
static int csmsh_two_wr_FM13RD(void)
{
#if 0
    unsigned int count = 0, x, display = 1, promptint = 0;
    unsigned short addr = 0, data0 = 0, data1 = 0, rdval = 0;
    unsigned int wrstate = 0, usdel = 0, rdcmp = 0, rdcmpgood = 0, rdcmpbad = 0,goods = 0, bads = 0;
    char ynprompt[2];
    int tmpret = 0;
    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter FM13RD register address to write",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    addr = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter the 1st data value to write",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    data0 = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter the 2nd data value to write",
             &promptint);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    data1 = promptint;

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter a delay in microseconds between writes",
             &usdel);

    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter number of times to loop writing",
             &count);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    csmsh_macops->dbg.pr_ser("Preform read & compare for each value? [y | n] (default is \'n\')\r\n");
    ynprompt[0] = 'n';
    rdcmp = 0;
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'y')
    {
        rdcmp = 1;
    }

    csmsh_macops->dbg.pr_ser("Display status to terminal? [y | n] (default is \'y\')\r\n");
    ynprompt[0] = 'y';
    tmpret = csmsh_macops->dbg.rd_ser(ynprompt, 1);
    if(ynprompt[0] == 'n')
    {
        display = 0;
    }
    else
    {
        csmsh_macops->dbg.pr_ser("Display status remains enabled\r\n");
    }

    csmsh_macops->dbg.pr_ser("About to write addr 0x%x %d times (data0=0x%X data1=0x%X)!\r\n",
                             addr, count, data0, data1);
    for ( x = 0; x < count; x++)
    {
        if(wrstate)
        {
            if(display)
            {
                csmsh_macops->dbg.pr_ser("start wr data1\r\n");
            }
            tmpret = csmsh_macops->FM13RDif.wr_reg(addr, data1);
        }
        else
        {
            if(display)
            {
                csmsh_macops->dbg.pr_ser("start wr data0\r\n");
            }
            tmpret = csmsh_macops->FM13RDif.wr_reg(addr, data0);
        }
        if(tmpret != 0)
        {
            bads++;
            /* error */
            if(display)
            {
                csmsh_macops->dbg.pr_ser("FM13RDif.wr_reg returned error 0x%x\r\n", tmpret);
            }
        }
        else
        {
            goods++;
        }
        if(display)
        {
            csmsh_macops->dbg.pr_ser("end wr\r\n");
        }

        /* read & compare mode ?*/
        if(wrstate)
        {
            if(display)
            {
                csmsh_macops->dbg.pr_ser("start rdcmp data1\r\n");
            }
            rdval = 0;
            tmpret = csmsh_macops->FM13RDif.rd_reg(addr, &rdval);
            if(rdval != data1) tmpret = 1;
        }
        else
        {
            if(display)
            {
                csmsh_macops->dbg.pr_ser("start rdcmp data0\r\n");
            }
            rdval = 0;
            tmpret = csmsh_macops->FM13RDif.rd_reg(addr, &rdval);
            if(rdval != data0) tmpret = 1;
        }
        if(tmpret != 0)
        {
            rdcmpbad++;
        }
        else
        {
            rdcmpgood++;
        }

        /* finally do the delay */
        if(usdel)
        {
            csmsh_macops->cpu.delay_us(usdel);
        }
        /* flip write state */
        wrstate ^= 0x1;
    }

done_exit:
    csmsh_macops->dbg.pr_ser("%s done,\r\n"
                             "  goodwrs       = %d\r\n"
                             "  badwrs        = %d\r\n"
                             "  goodrdcmps    = %d\r\n"
                             "  badrdcmps     = %d\r\n"
                             "  last macerrno = 0x%X\r\n",
                             __FUNCTION__, goods, bads, rdcmpgood, rdcmpbad, macerrno);
#endif
    return 0;
}



/*
  csmsh_cfgtilnIRQ
  Configure the nIRQ line for input
*/
static int csmsh_cfgtilnIRQ(void)
{
#if 0
    int tmpret = 0;

    tmpret = csmsh_macops->cpu.cfg_gpio(CPUIO_nIRQ_FM13RD,
                                        0x00000000,/*0 for bit=input*/
                                        0x00000000); /* no pullup*/
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to configure lines, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }

done_exit:
#endif
    return 0;
}

/*
  check the level of the line.
*/
static int csmsh_chktilnIRQ(void)
{
#if 0
    unsigned int val = 0;
    int tmpret = 0;

    tmpret = csmsh_macops->cpu.rd_gpio(CPUIO_nIRQ_FM13RD, &val);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("ERROR: failed to read nIRQ level, macerrno = 0x%X\r\n",
                                 macerrno);
        goto done_exit;
    }
    csmsh_macops->dbg.pr_ser("nIRQ = %d\r\n", (val == 0? 0 : 1));

done_exit:
#endif
    return 0;
}


/*
  csmsh_run_engtest_cmd

  Allows the user to manually run an engtest subcommand
  with arguments from the debug shell.
*/
static int csmsh_run_engtest_cmd()
{
    int tmpret = 0, cmdret = 0, x = 0;
    unsigned int subcmdidx = 0, arg0 = 0, arg1 = 0;
    csmsh_macops->dbg.pr_ser("- WARNING WARNING WARNING WARNING WARNING WARNING WARNING  -\r\n");
    csmsh_macops->dbg.pr_ser("- You should konw what you are doing with these commands   -\r\n");
    csmsh_macops->dbg.pr_ser("- Not all of them are meant to be run from the debug shell -\r\n");
    csmsh_macops->dbg.pr_ser("Here are all the available eng sub-commands:\r\n");
    for (x = 0; x < num_engtest1_subcmds; x++)
    {
        csmsh_macops->dbg.pr_ser(" %s\r\n", eng_subcmd_table[x].helpstr);
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("\r\nEnter sub-command number to run",
             &subcmdidx);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }
    if(subcmdidx > (num_engtest1_subcmds-1))
    {
        csmsh_macops->dbg.pr_ser("ERROR:0x%x is a bugus sub-command number, aborting\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter argument 0",
             &arg0);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    tmpret = csmsh_macops->dbg.prompt_hexint_ser("Enter argument 1",
             &arg1);
    if(tmpret != 0)
    {
        csmsh_macops->dbg.pr_ser("aborted\r\n");
        goto done_exit;
    }

    /* now run the engineering test sub-command */
    cmdret = eng_subcmd_table[subcmdidx].subcmd(arg0, arg1);
    csmsh_macops->dbg.pr_ser("cmd return val = 0x%X, macerrno = 0x%X\r\n",
                             cmdret, macerrno);

done_exit:
    return 0;
}

/*
  test_sll_funcs
  call the sll_xxx functinos to test them
  these are implemented in intsupp.asm
*/
extern void sll_print_str(unsigned char* str);
extern void sll_print_r0(unsigned int r0);
static int test_sll_funcs(void)
{
#if 0
    unsigned int r0data = 0xA5A5F00D;
    unsigned char teststr[] = "this is a test str for sll_print_str\r\n";

    csmsh_macops->dbg.pr_ser("calling sll_print_r0(0x%X)\r\n", r0data);
    sll_print_r0(r0data);
    csmsh_macops->dbg.pr_ser("\r\n..sll_print_r0 returned\r\n");

    csmsh_macops->dbg.pr_ser("calling sll_print_str(%s)\r\n", teststr);
    sll_print_str(teststr);
    csmsh_macops->dbg.pr_ser("\r\n..sll_print_str returned\r\n");
#endif
    return 0;
}


#endif //CSM_DEBUGSHELL_EXTRAS

#endif //CSM_DEBUGSHELL
