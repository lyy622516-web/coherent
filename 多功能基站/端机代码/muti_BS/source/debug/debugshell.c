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

#ifdef MAC_DEBUGSHELL

/*
  dbgsh_entry

  Description:
  Main entry point into the common debug shell code
  This function will execute a debug shell with the custom
  commands passed in 'cmds'

  Returns
  0 on success
  non-zero = shell specific exit code
*/
int dbgsh_start(struct macops* themacops,
                struct dbgsh_cmdentry* cmds,
                unsigned int numcmds,
                char* shellname)
{
#define DBGSH_LINEBUFF_LEN 90
    static char linebuff[DBGSH_LINEBUFF_LEN];
    unsigned int rxlinelen = 0;
    int quitmenu = 0;
    int x = 0;
    int cmdretval = 0;
    int rancmd = 0;
    int retval = 0;

    themacops->dbg.pr_ser("\r\n%s\r\n", shellname);

    themacops->dbg.dbgShellActive = 1;
    while(quitmenu == 0)
    {
        /* reset the rxchar value */

        /* reset command return code value and ran flag*/
        cmdretval = 0;
        rancmd = 0;

        /* print the prompt */
        themacops->dbg.pr_ser("\r\n->");

        rxlinelen = DBGSH_LINEBUFF_LEN;
        themacops->dbg.rdline_ser(linebuff, &rxlinelen);

        /* loop through the command list trying to match the
           user input to a command */
        for (x = 0; x < numcmds; x++)
        {
            if(strcmp(cmds[x].cmdstr, linebuff) == 0)
            {
                /* output a new line before calling command handler
                   so that screen doesn't get goofed up */
                themacops->dbg.pr_ser("\r\n");
                /* call command handler!*/
                cmdretval = cmds[x].cmdhandler();
                rancmd = 1;
                switch(cmdretval)
                {
                case -1:
                    quitmenu = 1;
                    retval = -1;
                    break;

                case 1:
                    quitmenu = 1;
                    retval = 0;
                    break;

                case 0:
                default:
                    /* do nothing - continue running shell*/
                    break;
                }

                /* exit for loop */
                break;
            }
        }

        if(rancmd == 0)
        {
            /* unsupported command */
            themacops->dbg.pr_ser("\r\nunsupported command - try \'?\' for help\r\n");
        }
    }
    themacops->dbg.dbgShellActive = 0;
    return retval;
}

#endif //MAC_DEBUGSHELL
