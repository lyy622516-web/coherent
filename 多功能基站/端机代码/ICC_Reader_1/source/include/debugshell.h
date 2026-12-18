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
#ifndef H_DEBUGSHELL_H
#define H_DEBUGSHELL_H

/*
  dbgshell_cmdentry
  command entry struct - defines what a command looks like
  Pass a pointer to an array of these to debugshell_entry() to execute
  a debug shell with custom commands
*/
struct dbgsh_cmdentry
{
  /* command invocation character */
  char* cmdstr;

  /* command handler functon pointer
     special command return codes:
      1  - shell should exit without error
      -1 - shell should exit with error (commands sets macerrno)
      all other values - shell continues operation */
  int (*cmdhandler)(void);

  /* help string printed when help command is invoked */
  char* help;
};

/* entrypoint into common shell code */
int dbgsh_start(struct macops* themacops,
                 struct dbgsh_cmdentry* cmds,
                 unsigned int numcmds,
                 char* shellname);

/* common utility function prototypes */
//void dbgsh_getint(unsigned int* intbuf);
//void dbgsh_getline(char* buff, int max);

#endif //H_DEBUGSHELL_H
