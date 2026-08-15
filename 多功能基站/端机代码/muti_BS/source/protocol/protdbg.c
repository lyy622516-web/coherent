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
#include <stdio.h>

#ifdef CSM_DEBUGSHELL

/* CSM debug shell command handler function prototypes */
static int protsh_quit(void);
static int protsh_help(void);
static int protsh_flash(void);
static int protsh_gencrc(void);
static int protsh_query(void);
static int protsh_qr(void);
static int protsh_inventory(void);
static int protsh_inventory_2(void);
static int protsh_write(void);
static int protsh_read(void);
static int protsh_kill(void);
static int protsh_select(void);
static int rftcsh_cwon(void);
static int rftcsh_cwoff(void);
static int protsh_epcMatch(void);
static int protsh_lock(void);
static int protsh_tagPer(void);
static int protsh_blockErase(void);
static int protsh_blockWrite(void);

/* command list for protocol debug shell.
   The common debug shell code will call these routines when a command
   character is executed */
struct dbgsh_cmdentry protcmdlist[] =
{
    /* cmdchar  cmdhandler help */
    { "Q", protsh_quit,       "QUIT the protocol debug shell"},
    { "f", protsh_flash,      "Flash write unit test"},
    { "c", protsh_gencrc,     "run crc tests"},
    { "q", protsh_query,      "Generate and send an 18k6c query command"},
    { "qr", protsh_qr,        "Generate query command and wait for rn16"},
    { "i1", protsh_inventory,  "run an inventory round"},
    { "i2", protsh_inventory_2,  "run an inventory round"},
    { "r", protsh_read,       "Execute a tag read"},
    { "w", protsh_write,      "Execute a tag write"},
    { "s", protsh_select,     "Generate and send an 18k6c select command"},
    { "m", rftcsh_cwon,       "Turn on carrier wave" },
    { "n", rftcsh_cwoff,      "Turn off carrier wave" },
    { "k", protsh_kill,       "Kill a tag"},
    { "e", protsh_epcMatch,   "EPC match unit test" },
    { "l", protsh_lock,       "Execute a tag lock command" },
    { "be", protsh_blockErase,"Execute a tag block erase command" },
    { "bw", protsh_blockWrite,"Execute a tag block write command" },
    { "per",protsh_tagPer,    "Tag packet error rate test" },
    /* leave this here as last command */
    { "?", protsh_help,       "HELP listing"}
};
/* length of command list */
static int protcmdnum = sizeof(protcmdlist) / sizeof(struct dbgsh_cmdentry);

/* mac operations poitner for use in the shell */
static struct macops* protsh_macops;


/* Simple shell startup wrapper - so the shell can easily be called from mainmain.c*/
int prot_debugshell(struct macops* themacops)
{
    protsh_macops = themacops;
    return dbgsh_start(protsh_macops,
                       (struct dbgsh_cmdentry*)&protcmdlist,
                       protcmdnum,
                       "Protocol Debug Shell v1.0");
}

static int protsh_quit(void)
{
    protsh_macops->dbg.pr_ser("\r\n...quiting protocol Debug Shell - have a nice day!\r\n\n");
    return 1;
}

static int protsh_help(void)
{
    int x;

    protsh_macops->dbg.pr_ser("\r\nCSM Debug Shell Help\r\n");
    protsh_macops->dbg.pr_ser("Command ... Help Text\r\n");
    for (x = 0; x < protcmdnum; x++)
    {
        protsh_macops->dbg.pr_ser("%s : %s\r\n",
                                  protcmdlist[x].cmdstr, protcmdlist[x].help);
    }
    return 0;
}


static int protsh_gencrc(void)
{
    INT16U crc;
    INT8U buf[16];

    protsh_macops->dbg.pr_ser("\r\ntest CRC routine\r\n");

    crc = ~crc16((unsigned char*)"",0);
    protsh_macops->dbg.pr_ser("Null string = %x\r\n",crc);
    buf[0] = crc>>8;
    buf[1] = crc & 0xff;
    crc = crc16(buf,16);
    protsh_macops->dbg.pr_ser("Null string with crc = %x\r\n",crc);

    buf[0] = 0x30;
    buf[1] = 0;
    buf[2] = 0xAA;
    buf[3] = 0xAA;
    buf[4] = 0xAA;
    buf[5] = 0xAA;
    buf[6] = 0xAA;
    buf[7] = 0xAA;
    buf[8] = 0xAA;
    buf[9] = 0xAA;
    buf[10] = 0xAA;
    buf[11] = 0xAA;
    buf[12] = 0xAA;
    buf[13] = 0xAA;
    crc = ~crc16(buf,112);
    protsh_macops->dbg.pr_ser(" 0x3000AAAAAAAAAAAAAAAAAAAAAAAA = %x\r\n",crc);
    buf[14] = crc>>8;
    buf[15] = crc & 0xff;
    crc = crc16(buf,128);
    protsh_macops->dbg.pr_ser(" 0x3000AAAAAAAAAAAAAAAAAAAAAAAA+CRC = %x\r\n",crc);


    buf[0] = 0xC1;
    buf[1] = 0xaa;
    buf[2] = 0x55;
    buf[3] = 0x00;
    buf[4] = 0x00;

    crc = ~crc16(buf,24);
    protsh_macops->dbg.pr_ser(" 0xC1AA55 = %x\r\n",crc);
    buf[3] = crc>>8;
    buf[4] = crc & 0xff;
    crc = crc16(buf,40);
    protsh_macops->dbg.pr_ser(" 0xC1AA55+CRC = %x\r\n",crc);

    buf[2] = 0x55;
    buf[3] = 0x55;
    buf[4] = 0x55;
    buf[5] = 0x55;
    buf[6] = 0x55;
    buf[7] = 0x55;
    buf[8] = 0x55;
    buf[9] = 0x55;
    buf[10] = 0x55;
    buf[11] = 0x55;
    buf[12] = 0x55;
    buf[13] = 0x55;
    crc = ~crc16(buf,112);
    protsh_macops->dbg.pr_ser(" 0x3000555555555555555555555555 = %x\r\n",crc);
    buf[14] = crc>>8;
    buf[15] = crc & 0xff;
    crc = crc16(buf,128);
    protsh_macops->dbg.pr_ser(" 0x3000555555555555555555555555+CRC = %x\r\n",crc);

    buf[0] = 0x30;
    buf[1] = 0;
    buf[2] = 0xA0;
    buf[3] = 0x2A;
    buf[4] = 0x05;
    buf[5] = 0x10;
    buf[6] = 0x12;
    buf[7] = 0xA0;
    buf[8] = 0x00;
    buf[9] = 0x83;
    buf[10] = 0x2A;
    buf[11] = 0x01;
    buf[12] = 0x11;
    buf[13] = 0x02;

    crc = ~crc16(buf,112);
    protsh_macops->dbg.pr_ser(" 0x3000A02A051012A000832A011102 = %x\r\n",crc);

    buf[14] = crc>>8;
    buf[15] = crc & 0xff;
    crc = crc16(buf,128);
    protsh_macops->dbg.pr_ser(" 0x3000A02A051012A000832A011102C+CRC = %x\r\n",crc);

    buf[0] = 0x00;
    buf[1] = 0x00;
    buf[2] = 0x00;
    crc = crc5(buf,0);      /* just crc  null string */
    protsh_macops->dbg.pr_ser("crc 5 for null string = %x\r\n",crc);
    buf[0] = crc <<3;

    crc = crc5(buf,5);    /* crc null string plus previous crc, result should = 0 */
    protsh_macops->dbg.pr_ser("crc 5 for null string with crc = %x\r\n",crc);


    buf[0] = 0x89;
    buf[1] = 0x00;
    buf[2] = 0x80;
    crc = crc5(buf,17);     /* crc select commad + 5 zero's */
    protsh_macops->dbg.pr_ser("crc 5 for select command 0x890080 = %x\r\n",crc);
    buf[2] = buf[2] | crc <<2;
    crc = crc5(buf,22);
    protsh_macops->dbg.pr_ser("crc 5 for select command with crc 0x890080 = %x\r\n",crc);

    buf[0] = 0x89;
    buf[1] = 0x00;
    buf[2] = 0x00;
    crc = crc5(buf,17);     /* crc select commad + 5 zero's */
    protsh_macops->dbg.pr_ser("crc 5 for select command 0x890000 = %x\r\n",crc);
    buf[2] = buf[2] | crc <<2;
    crc = crc5(buf,22);
    protsh_macops->dbg.pr_ser("crc 5 for select command with crc 0x890000 = %x\r\n",crc);

    buf[0] = 0x89;
    buf[1] = 0x01;
    buf[2] = 0x80;
    crc = crc5(buf,17);     /* crc select commad + 5 zero's */
    protsh_macops->dbg.pr_ser("crc 5 for select command 0x890180 = %x\r\n",crc);
    buf[2] = buf[2] | crc <<2;
    crc = crc5(buf,22);
    protsh_macops->dbg.pr_ser("crc 5 for select command with crc 0x890180 = %x\r\n",crc);
    return 0;
}

static int protsh_query(void)
{
    int q;
    char target;
    unsigned int hstQueryCfg;
    char cbuf[4];
    unsigned int size,loops,i;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nGenerate and transmit a query command\r\n");
    protsh_macops->dbg.pr_ser("\r\nEnter Q value (0-15): ");

    size = 3;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&q);
    protsh_macops->dbg.pr_ser("\r\nEnter target (A or B): ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    if(cbuf[0] == 'B') target=1;
    else target = 0;
    hstQueryCfg=0x1;

    protsh_macops->dbg.pr_ser("\r\nNumber of times to execute command (0 = run until keypress): ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&loops);

    if(loops == 0)
        for(;;) {
//      protsh_macops->cpu.wr_gpio(CPUIO_ELKGPIO_1, 0);
//      protsh_macops->cpu.wr_gpio(CPUIO_ELKGPIO_1, CPUIO_ELKGPIO_1);
            xmitQueryCmd(protsh_macops,q,target,hstQueryCfg);
            protsh_macops->cpu.delay_ms(50);
            if(protsh_macops->dbg.is_rd_avail())return(0);
        }

    for(i=0; i<loops; i++)
        xmitQueryCmd(protsh_macops,q,target,hstQueryCfg);
    return 0;
}

static int protsh_qr(void)
{
    int q,stat;
    char target;
    unsigned int hstQueryCfg,badReads=0,rxTimeouts=0,passCnt=0;
    char cbuf[4];
    unsigned int size,loops,i;
    unsigned short rn16,crc,epcLength;
    (void)passCnt;
    (void)crc;
    unsigned char epc[64];
    unsigned short tidLength;
    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nGenerate and transmit a query command followed by a wait for an RN16.\r\n");
    protsh_macops->dbg.pr_ser("\r\nEnter Q value (0-15): ");
    stat = 0xdeadaa55;
    rn16 = 0xdead;

    size = 3;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&q);
    protsh_macops->dbg.pr_ser("\r\nEnter target (A or B): ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    if(cbuf[0] == 'B') target=1;
    else target = 0;
    hstQueryCfg=0x1;

    protsh_macops->dbg.pr_ser("\r\nNumber of times to execute command (0 = run until keypress): ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&loops);
    protsh_macops->dbg.pr_ser("\r\n\n");

    if(loops == 0)
        xmitQueryCmd(protsh_macops,q,target,hstQueryCfg);
    for(uint8_t i = 0; i < 100; i++)
    {
        for(; ;)
        {
            stat = getRN16(protsh_macops,&rn16,1,0);

            if(stat == 0) {
                epcLength = 512;
                stat = getPcEpcCrcSerializedTid(protsh_macops,epc,(unsigned short *)&epcLength,FLAG_RXPCEPCCRC16_SENDQUERYREP,0,&tidLength,rn16);
                if(stat == 0)
                {
                    xmitQueryRep(protsh_macops,0);
                    protsh_macops->dbg.pr_ser("\r\n%d ",epcLength);
                    for(i=0; i<16; i++)
                        protsh_macops->dbg.pr_ser("%x",epc[i]);
                    protsh_macops->dbg.pr_ser("  crcOK");
                }

            }
            if(stat == 1) {
                protsh_macops->dbg.pr_ser("%d ",stat);
                xmitQueryRep_FS(protsh_macops,0);
                rxTimeouts++;
            }
            if(stat < 0) {

                protsh_macops->dbg.pr_ser("%d ",stat);
                xmitQueryRep_FS(protsh_macops,0);
                badReads++;
            }
        }
//      if((passCnt & 0xf) == 0)
//        protsh_macops->dbg.pr_ser("pass = %d  good reads = %d    bad reads = %d     rx timeouts = %d \r",goodReads,badReads,rxTimeouts,passCnt);
//        passCnt++;
        //if(protsh_macops->dbg.is_rd_avail())return(0);
    }

    for(i=0; i<loops; i++)
        xmitQueryCmd(protsh_macops,q,target,hstQueryCfg);
    return 0;
}


static int protsh_select(void)
{
    int tmpret    = 0;
    char inv_tgt  = 0,
         action   = 0,
         membank  = 0;
    int length    = 0;
    int b         = 0;
    unsigned int mem_ptr = 0;
    unsigned int mask[8];
    unsigned int mask_desc_cfg = 0;
    int i;
    char use_existing = 'Y';
    char cbuf[4];
    unsigned int selectTime;

    protsh_macops->dbg.pr_ser("\r\nUse the existing MAC VReg values (Y/N)? ");
    tmpret = protsh_macops->dbg.rd_ser( &use_existing, 1 );
    protsh_macops->dbg.pr_ser("%c\r\n", use_existing);

    if( ( use_existing == 'N' ) || ( use_existing == 'n' ) )
    {
        protsh_macops->dbg.pr_ser("\r\nEnter Select Inventory Target (0-4): ");
        tmpret  = protsh_macops->dbg.rd_ser( &inv_tgt, 1 );
        protsh_macops->dbg.pr_ser("%c\r\n", inv_tgt);
        inv_tgt -= 0x30;

        protsh_macops->dbg.pr_ser("Enter Select Action (0-7): ");
        tmpret |= protsh_macops->dbg.rd_ser( &action, 1 );
        protsh_macops->dbg.pr_ser("%c\r\n", action);
        action -= 0x30;

        protsh_macops->dbg.pr_ser("Enter Select Memory Bank (0-3): ");
        tmpret |= protsh_macops->dbg.rd_ser( &membank, 1 );
        protsh_macops->dbg.pr_ser("%c\r\n", membank);
        membank -= 0x30;

        tmpret |= protsh_macops->dbg.prompt_hexint_ser("Enter Mask Start Address (0x00-0xFF): ", &mem_ptr);

        if( tmpret != 0 )
        {
            protsh_macops->dbg.pr_ser("Command aborted.\r\n");
            return 0;
        }

        tmpret |= protsh_macops->dbg.prompt_hexint_ser("Enter Mask Length (0x00-0xFF) bits: ", (unsigned int *)&length);

        if( length > 255 )
        {
            length = 255;
            protsh_macops->dbg.pr_ser("Mask length too large. Setting to 255 by default.");
        }

        if( length < 0 )
        {
            length = 0;
            protsh_macops->dbg.pr_ser("Mask length too small. Setting to 0 by default.");
        }

        protsh_macops->dbg.pr_ser("\r\nMask registers are entered from HST_TAGMSK_0_3 - HST_TAGMSK_28_31.\r\n");
        i = 0;
        b = length;
        while( b > 0 )
        {
            tmpret = protsh_macops->dbg.prompt_hexint_ser("Enter Mask: ", &mask[i]);
            i++;
            if( tmpret != 0 )
            {
                protsh_macops->dbg.pr_ser("Command aborted.\r\n");
                return 0;
            }

            b -= 32;
        }

        tmpret  = protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_DESC_SEL, 0x0000 );
        tmpret |= protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_BANK, membank );
        tmpret |= protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_PTR,  mem_ptr );
        tmpret |= protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_LEN,  length );

        mask_desc_cfg = (0x0001) | (inv_tgt<<1) | (action<<4);
        tmpret |= protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_DESC_CFG, mask_desc_cfg );

        i = 0;
        b = length;
        while( b > 0 )
        {
            tmpret |= protsh_macops->hostif.rem_wr_reg( HST_TAGMSK_0_3+i, mask[i] );
            i++;
            b -= 32;
        }

        if( tmpret != 0 )
        {
            protsh_macops->dbg.pr_ser("Error updating MAC Vregs! Command Aborted!\r\n");
            return 0;
        }

        protsh_macops->dbg.pr_ser("Transmitting Select (VREGs modified).\r\n");
    }
    else
    {
        protsh_macops->dbg.pr_ser("\r\nTransmitting Select (VREGs existing).\r\n");
    }

    protsh_macops->dbg.pr_ser("\r\nEnter the number of Select commands to issue: ");
    length = 3; /* A grevious variable reuse! */
    protsh_macops->dbg.rdline_ser(cbuf, (unsigned int *)&length);
    sscanf(cbuf,"%d",&i);

    while(i > 0)
    {
        if (xmitSelectCmd(protsh_macops, &selectTime))
        {
            return -1;
        }
        protsh_macops->cpu.delay_ms(200);  /* This overshoots the maximum t4 delay required by 50 ms. */
        i--;
    }

    return 0;
}


/*
  flash_wr

  Description:
  This function writes an arbitrary buffer to the internal flash.  It writes one page
  at a time so the buffer size is limited to 256.  Eceding this size will simply cause
  buffer wrap around and previously written data will be over-written.

  Aways Returns Success (for now):
  0

*/
int flash_wr(unsigned int flashAddr, unsigned int * buff, int size)
{
    FLASH_Write(flashAddr, buff, size);
    protsh_macops->dbg.pr_ser("flash write done\r\n");
    return 0;
}


/*
  inputString

  Description:
  This function gets a character string from the serial port.  It reads up to maxSize
  bytes.  A carriage return will terminate it early.

  Returns number of characters read


*/
int inputString(char *buf,int maxSize)
{
    int i;
    char c;

    for(i=0; i<maxSize-1; i++) {
        while(protsh_macops->dbg.is_rd_avail == 0);
        protsh_macops->dbg.rd_ser(&c,1);
        if(c == '\r')break;
        buf[i] = c;
        protsh_macops->dbg.wr_ser(&c,1);
    }
    buf[i] = 0;
    return i;
}


/*
  protsh_flash

  Description:
  Write a character string to the internal flash.

  Returns 0 always - causing the shell to continue processing commands etc
*/

static int protsh_flash()
{
    char buffer[129];
    unsigned int flashAddress;
    int i;
    int charsRead;

    protsh_macops->dbg.pr_ser("\r\n\nFlash write unit test ");

    protsh_macops->dbg.pr_ser("\r\n\nEnter flash address (relative to the start of flash): ");
    charsRead = inputString(buffer,16);
    if(charsRead > 1) {
        sscanf(buffer,"%d",&flashAddress);
    }
    else {
        flashAddress = 0;
    }

    flashAddress += (unsigned int)0x00;

    protsh_macops->dbg.pr_ser("\r\n\nEnter string to write: ");
    for(i=0; i<129; i++) {
        buffer[i] = 0;
    }
    inputString(buffer,129);

    protsh_macops->dbg.pr_ser("\r\nFlash start address= %x\r\n",flashAddress);
    protsh_macops->dbg.pr_ser("\r\n\nContents of flash before write:\r\n");

    protsh_macops->dbg.dmphex((const char*)flashAddress,128);

    flash_wr(flashAddress, (unsigned int *)buffer,strlen(buffer));

    protsh_macops->dbg.pr_ser("\r\nContents of flash after flash write:\r\n");
    protsh_macops->dbg.dmphex((const char *)flashAddress,128);

    return 0;
}

static int rftcsh_cwon(void) {
    int retval;
    protsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = protsh_macops->rftc.api.CarrierWave_On(protsh_macops,
                  RFTC_CWON_FLAG_LOCKPLL)) != 0) {
        protsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        protsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }
    return(0);
}

static int rftcsh_cwoff(void) {
    int retval;

    protsh_macops->dbg.pr_ser("\r\nFunction=%s\r\n",__FUNCTION__);
    if ((retval = protsh_macops->rftc.api.CarrierWave_Off(protsh_macops)) != 0) {
        protsh_macops->dbg.pr_ser("\r\nERROR! retval=%d, macerrno=0x%X\r\n",retval,macerrno);
    } else {
        protsh_macops->dbg.pr_ser("\r\nSuccess.\r\n");
    }
    return(0);
}

static int tags;

/* run an inventory round */
int printInvPacket(struct macops* macops,INT8U *pcEpcCrcSerializedTid,short epcLength,unsigned char access, short tidLength)
{
    unsigned int dbg1 = macops->hst_dbg1;

    if(epcLength <0)return 0;
    tags++;

    if(dbg1&2) {
        protsh_macops->dbg.pr_ser("\r\nlength = %d,  epc =",epcLength);
        for(int i=0; i<epcLength>>3; i++)
            protsh_macops->dbg.pr_ser("%x",pcEpcCrcSerializedTid[i]);
        protsh_macops->dbg.pr_ser("\r\n");
    }
    return 0;
}


static int protsh_inventory(void)
{
    unsigned int passCnt=1;
    char cbuf[10],abFlip;
    int loops,retval;
    unsigned int size,i,tps,startTime,endTime,parm0,parm2,hstQueryCfg;
    unsigned int querys,rn16,rn16TO,epcTO,tagReads,epcCrc;
    unsigned int invCfg;

    protsh_macops->rftc.rfcomm.InitQueryParms();

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nInventory handler test\r\n");
    protsh_macops->hostif.loc_rd_reg(HST_INV_CFG, &invCfg);

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nNumber of times to execute inventory command ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&loops);
    protsh_macops->dbg.pr_ser("\r\n\n");

    protsh_macops->cpu.get_msctr(&startTime);
    //protsh_macops->rftc.rfcomm.InitQueryParms();

    protsh_macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg);
    protsh_macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_0, &parm0);
    protsh_macops->hostif.loc_rd_reg(HST_INV_ALG_PARM_2, &parm2);

    protsh_macops->proto.target = (hstQueryCfg>>4)&1;   /* Initial target (A or B) */
    protsh_macops->proto.startQ = parm0 & 0xf;          /* Starting q value */
    abFlip = parm2&1;

    //invCfg = 0;
    protsh_macops->dbg.pr_ser("invCfg = 0x%x \r\n",invCfg);
    retval = inventoryAlgs[invCfg&0xf](protsh_macops,printInvPacket,1000,1);
    querys = getInvCycleStat(QUERYS);
    rn16 = getInvCycleStat(RN16RCV);
    rn16TO = getInvCycleStat(RN16TO);
    epcTO = getInvCycleStat(EPCTO);
    tagReads = getInvCycleStat(TAGREADS);
    epcCrc = getInvCycleStat(EPCCRC);

    loops--;
    if(loops<0)loops=0;

    for(i=0; i<loops; i++) {

        if(abFlip && retval) {
            protsh_macops->proto.startQ = parm0 & 0xf;
            protsh_macops->proto.target = protsh_macops->proto.target ^ 1;
        }

        retval = inventoryAlgs[invCfg&0xf](protsh_macops,printInvPacket,1000,0);

        querys += getInvCycleStat(QUERYS);
        rn16 += getInvCycleStat(RN16RCV);
        rn16TO += getInvCycleStat(RN16TO);
        epcTO += getInvCycleStat(EPCTO);
        tagReads += getInvCycleStat(TAGREADS);
        epcCrc += getInvCycleStat(EPCCRC);
        passCnt++;
    }

    protsh_macops->cpu.get_msctr(&endTime);
    tps = (tags*1000)/(endTime-startTime);
    protsh_macops->dbg.pr_ser("\r\ntags = %d TPS = %d\r\n",tags,tps);
    protsh_macops->dbg.pr_ser("Query's = %d\r\n",querys);
    protsh_macops->dbg.pr_ser("RN16's rcvd = %d\r\n",rn16);
    protsh_macops->dbg.pr_ser("Rn16 timeouts = %d\r\n",rn16TO);
    protsh_macops->dbg.pr_ser("EPC timeouts = %d\r\n",epcTO);
    protsh_macops->dbg.pr_ser("Tag EPC Reads = %d\r\n",tagReads);
    protsh_macops->dbg.pr_ser("EPC CRC ERR = %d\r\n",epcCrc);

    return 0;
}

int inventoryTest2(struct macops* themacops)
{
    int status = 0;
    int i;
    unsigned char pcEpcCrcSerTid[68];
    unsigned short epcLength, tidLength;
    uint8_t read[10] = {0xC2, 0xC0, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // read tid->offset 0
//    uint8_t write[12] = {0xC3, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // user0->offset 0->0x6699
    static uint8_t  QueryRep_COUNT = 0;
    uint16_t crc;
    uint16_t rn16, handle;
    uint8_t rxData[32];
//		uint16_t reg1, reg2, reg3;

    xmitQueryCmd(themacops,4,0,0);//查询命令
    status = getRN16(themacops,&rn16,1,0);//获取RN16
    if(status != 0)
    {
        QueryRep_COUNT++;
        //xmitQueryRep_FS(themacops,0);
        //themacops->dbg.pr_ser("status%d \r\n",status);
        return status;
        //themacops->dbg.pr_ser("getRN16\r\n");
    }

    //rn16 = rxbuffer[0];
    /* mac operations poitner for use in the shell */
    epcLength = 512;
    tidLength = 0;
    status = getPcEpcCrcSerializedTid(themacops,pcEpcCrcSerTid,&epcLength,0,0, &tidLength,rn16);
    if(status != 0) return status;

    unsigned short rn16_test;
//    status = xmitReqRN(themacops,rn16,&rn16_test,0);
//    if(status != 0)
//    {
//        protsh_macops->dbg.pr_ser("xmitReqRN status = %d\r\n", status);
//    }
//		handle = rn16_test;
////    // step2:write
//    reg1 = rn16_test ^ 0x6699;
//    write[2] |= reg1>>10;
//    write[3] = reg1>>2;
//    write[4] = reg1<<6;
//    write[4] |= handle>>10;
//    write[5] = handle>>2;
//    write[6] = handle<<6;
//    crc = ~crc16(write, 50);
//    write[6] |= crc>>10;
//    write[7] = crc>>2;
//    write[8] = crc<<6;
//
//		einsteinif_write_register(FM13RD_REG_TX_CFG, 0x847);
//    status = rftc_rfc_tx_buffer(66, write, 0);
//    if(status != 0) return status;
//    status = rftc_rfc_rx_tag_response(20000, 33, rxData, handle,0);
//		if(status != 0) return status;

    //unsigned short rn16_test;
    status = xmitReqRN(themacops,rn16,&rn16_test,0);
    if(status != 0)
    {
        protsh_macops->dbg.pr_ser("xmitReqRN status = %d\r\n", status);
    }

//    status = xmitReadCmd(macops,bank,ptr,wordCount,handle);
    handle = rn16_test;
    // read
    read[3] |= handle>>10;
    read[4]  = handle>>2;
    read[5]  = handle<<6;
    crc = ~crc16(read, 42);
    read[5] |= crc>>10;
    read[6]  = crc>>2;
    read[7]  = crc<<6;

//    rftc_rfc_tx_framesync();
//    status = rftc_rfc_tx_buffer(58, read, 0);
    if(status != 0) return status;


    /* wait for tag response */
//    status = rftc_rfc_rx_buffer(20000, 49 +16, rxData);
//    if(status != 0)
//    {
//        themacops->dbg.pr_ser("wait for tag response  %d\r\n",status);
//    }

//    status = rftc_rfc_rx_tag_response(20000, 49 + 16, rxData, handle,0);
    if(status != 0)
    {
        protsh_macops->dbg.pr_ser("rftc_rx_tag_response retval = %d\r\n", status);
        return status;
    }

    if(status == 0)
    {
        //xmitQueryRep_FS(themacops,0);
//			  themacops->dbg.pr_ser("\r\nlength = %d,  epc =",epcLength);
//        for(i=0; i<epcLength>>3; i++)
//            themacops->dbg.pr_ser("%x",pcEpcCrcSerTid[i]);
//        themacops->dbg.pr_ser("\r\n");

        protsh_macops->dbg.pr_ser("\033[0;32m\033[7m"); // \033[7m 反显

        for(i = 0; i < 2; i++)
        {
            protsh_macops->dbg.pr_ser("%02X", pcEpcCrcSerTid[i]);
        }
        protsh_macops->dbg.pr_ser("--");
        for(i = 2; i < epcLength/8-2; i++)
        {
            protsh_macops->dbg.pr_ser("%02X", pcEpcCrcSerTid[i]);
        }
        protsh_macops->dbg.pr_ser("--");
        for(i = epcLength/8-2; i < epcLength/8; i++)
        {
            protsh_macops->dbg.pr_ser("%02X", pcEpcCrcSerTid[i]);
        }
        protsh_macops->dbg.pr_ser("       \033[0m");
        protsh_macops->dbg.pr_ser("--");
        for(i = 0; i < 6; i++)
        {
            protsh_macops->dbg.pr_ser("%02X", rxData[i]);
        }
        protsh_macops->dbg.pr_ser("       \033[0m");
        protsh_macops->dbg.pr_ser("\r\n");
    }
    else
    {
        //themacops->dbg.pr_ser("status QueryRep_COUNT %d %d\r\n",status,QueryRep_COUNT);
        //xmitQueryRep_FS(themacops,0);
        return status;
    }

    return status;


}


//extern struct macops g_macops;
static int protsh_inventory_2(void)
{
    int i, rounds;
    unsigned char crcFail = 0, otherFail = 0;
    //unsigned char  pass = 0;
//    int retval;

    rounds = 100;
    protsh_macops->dbg.pr_ser("-------------- RESULT ----------------\r\n");
    for(i = 0; i < rounds; i++)
    {
//        retval = inventoryTest2(&g_macops);
//        if(retval == 0) {
//            pass++;
//        } else if(retval == -52) {
//            crcFail++;
//        } else {
//            otherFail++;
//        }
    }
    protsh_macops->dbg.pr_ser("-------------- RESULT ----------------\r\n");
    //protsh_macops->dbg.pr_ser("SUCCESS RATE: %0.2f%%\r\n", 100.0*pass/(10.0*rounds));
    protsh_macops->dbg.pr_ser("CRC FAIL:%d\r\n", crcFail);
    protsh_macops->dbg.pr_ser("Other FAIL:%d\r\n", otherFail);
    protsh_macops->dbg.pr_ser("--------------------------------------\r\n");
    return 0;
}


/* debug write command */

static int protsh_write(void)
{
    char cbuf[9];
    unsigned int size;
    int status,i;
    unsigned int data,bank,ptr,cnt;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nWrite function test\r\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nBank: ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&bank);
    bank = bank&3;
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nOffset: ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&ptr);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nNumber of words to write (1-32): ");
    size = 3;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&cnt);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, cnt);
    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, bank);
    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, ptr);


    if(cnt > 32)
        return 0;

    protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 0);
    for(i=0; i<cnt; i++) {
        if(cnt == 16)
            protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, 1);
        protsh_macops->dbg.pr_ser("\r\nWord %d: ",i);
        size = 8;
        protsh_macops->dbg.rdline_ser(cbuf,&size);
        sscanf(cbuf,"%x",&data);
        protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+(i&0xf), data);
        protsh_macops->dbg.pr_ser("\r\n");
    }

    protsh_macops->rftc.rfcomm.InitQueryParms();
    status = tagWrite(protsh_macops,1000);
    if(status != 0)
        protsh_macops->dbg.pr_ser("\r\nWrite failed, status = %d \r\n",status);
    return 0;
}

/* debug read command */

static int protsh_read(void)
{
    char cbuf[8];
    int status;
    unsigned int bank,cnt,ptr,size;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nRead function test\r\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nBank: ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&bank);
    bank = bank & 3;
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nOffset: ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&ptr);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nCount: ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&cnt);
    protsh_macops->dbg.pr_ser("\r\n");
    cnt = cnt&0xff;
    if(cnt == 0)
        return 0;

    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_BANK,bank);
    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_PTR,ptr);
    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_CNT,cnt);

    protsh_macops->rftc.rfcomm.InitQueryParms();
    //for(uint8_t i = 0; i < 100; i++)
    {
        //status = accessFixedQ(protsh_macops,1000,printInvPacket);
        status = tagRead(protsh_macops,1000);
        if(status != 0)
            protsh_macops->dbg.pr_ser("\r\nRead failed, status = %d \r\n",status);
    }

    return 0;

}

static int protsh_kill(void)
{
    char cbuf[10];
    unsigned int size;
    int status,killPass;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nKill function test.\r\n");
    protsh_macops->dbg.pr_ser("\r\nWarning:  This will kill any tag it can find.\r\n\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("Proceed? ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);

    if(cbuf[0] != 'y' && cbuf[0] != 'Y')
        return 0;

    protsh_macops->dbg.pr_ser("\r\nKill Password: ");
    size = 10;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&killPass);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_KILLPWD,killPass);

    protsh_macops->rftc.rfcomm.InitQueryParms();
    status = tagKill(protsh_macops,1000);
    protsh_macops->dbg.pr_ser("\r\nKill status = %d \r\n",status);
    return 0;
}

#define LENGTH 7
#define OFFSET 11

static int protsh_epcMatch(void)
{
    unsigned char epc[] = {0x12,0x34,0x56,0x78};

    protsh_macops->dbg.pr_ser("Sending test epc: 0x1234567890\r\n");
    protsh_macops->dbg.pr_ser("all other data taken from MAC regs\r\n");

    protsh_macops->hostif.rem_wr_reg(HST_INV_EPC_MATCH_CFG, OFFSET<<11 | LENGTH<<2 | 0x1 );
    protsh_macops->hostif.rem_wr_reg(HST_INV_EPCDAT_0_3, 0x00503402 );

    epcMatch(protsh_macops, &epc[0], LENGTH<<3);
    return 0;
}

static int protsh_lock(void)
{
    char cbuf[10];
    unsigned int size;
    int status,lockcfg,mask,action;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nLock function test.\r\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nMask (10 bits): ");
    size = 5;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&mask);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nAction (10 bits): ");
    size = 5;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%x",&action);
    protsh_macops->dbg.pr_ser("\r\n");

    lockcfg = action&0x3ff | ((mask&0x3ff)<<10);
    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_LOCKCFG,lockcfg);
    protsh_macops->rftc.rfcomm.InitQueryParms();

    status = tagLock(protsh_macops,1000);
    protsh_macops->dbg.pr_ser("\r\nLock return status = %d \r\n",status);
    return 0;
}

static int protsh_tagPer(void)
{
    unsigned int i;
    unsigned char pcEpcCrcSerTid[68];
    int status;
    unsigned short rn16,epcLength, tidLength;
    tags = 0;
    xmitQueryCmd(protsh_macops,0,0,0);//查询命令
    status = getRN16(protsh_macops,&rn16,1,0);
    if(status)
        return 0;
    /****************rev tid************/
    /* mac operations poitner for use in the shell */
    epcLength = 512;
    tidLength = 0;
    status = getPcEpcCrcSerializedTid(protsh_macops,pcEpcCrcSerTid,&epcLength,0,0, &tidLength,rn16);
    if(status == 0) {
        for(i=0; i<epcLength>>3; i++)
            protsh_macops->dbg.pr_ser("%x",pcEpcCrcSerTid[i]);
        protsh_macops->dbg.pr_ser("\r\n");
    }
    else
    {
        return status;
    }
    return 0;
}


static int protsh_blockErase(void)
{
    int status;
    unsigned int bank,cnt,ptr,size;
    char cbuf[10];

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nBlock erase function test.\r\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nBank to erase: ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&bank);
    bank = bank & 3;
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nOffset from start of bank (in words): ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&ptr);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nWords to erase: ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&cnt);
    protsh_macops->dbg.pr_ser("\r\n");
    cnt = cnt&0xff;
    if(cnt == 0)
        return 0;

    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_BANK,bank);
    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_PTR,ptr);
    protsh_macops->hostif.rem_wr_reg(HST_TAGACC_CNT,cnt);
    protsh_macops->rftc.rfcomm.InitQueryParms();

    status = tagBlockErase(protsh_macops,1000);
    protsh_macops->dbg.pr_ser("\r\nBlock Erase return status = %d \r\n",status);
    return 0;
}

/* debug write command */

static int protsh_blockWrite(void)
{
    char cbuf[8];
    unsigned int size;
    int status,i;
    unsigned int temp,bank,ptr,cnt,wData;

    //dbgops.is_rd_avail
    protsh_macops->dbg.pr_ser("\r\nBlock write function test\r\n");

    tags = 0;
    clrInvStats(1);

    protsh_macops->dbg.pr_ser("\r\nBank: ");
    size = 2;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&bank);
    bank = bank&3;
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nOffset: ");
    size = 6;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&ptr);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->dbg.pr_ser("\r\nNumber of words to write (1-256): ");
    size = 4;
    protsh_macops->dbg.rdline_ser(cbuf,&size);
    sscanf(cbuf,"%d",&cnt);
    protsh_macops->dbg.pr_ser("\r\n");

    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_CNT, cnt);
    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_BANK, bank);
    protsh_macops->hostif.loc_wr_reg(HST_TAGACC_PTR, ptr);


    if(cnt > 256 || cnt == 0)
        return 0;

    for(i=0; i<cnt; i++) {
        protsh_macops->dbg.pr_ser("\r\nWord %d: ",i);
        size = 6;
        protsh_macops->dbg.rdline_ser(cbuf,&size);
        sscanf(cbuf,"%x",&temp);
        if((i&1) == 0)
            wData = temp<<16;
        else {
            wData = wData | temp;
            if(((i>>1) & 0xf) == 0)
                protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_SEL, i>>5);
            protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+((i>>1)&0xf),wData);
        }
        protsh_macops->dbg.pr_ser("\r\n");
    }
    protsh_macops->hostif.loc_wr_reg(HST_TAGWRDAT_0+((i>>1)&0xf),wData);

    protsh_macops->rftc.rfcomm.InitQueryParms();
    status = tagBlockWrite(protsh_macops,1000);
    if(status != 0)
        protsh_macops->dbg.pr_ser("\r\nWrite failed, status = %d \r\n",status);
    protsh_macops->dbg.pr_ser("\r\nWrite succeeded\r\n");
    return 0;
}

#endif //CSM_DEBUGSHELL
