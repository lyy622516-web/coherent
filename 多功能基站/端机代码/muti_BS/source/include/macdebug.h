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
#ifndef H_MACDEBUG_H
#define H_MACDEBUG_H
#include <mac.h>
/* debug operations struct
   contains function pointer setup at runtime to access the MACs
   debug capabilities */
struct dbg_ops
{
  /* print formatted ASCII output to serial port */
  int (*pr_ser)(const char* fmt, ...);

  /* write raw bytes to debug serial port */
  int (*wr_ser)(const char* buff, int num);

#ifndef BOOT_LOADER
  /* dump buffer in ASCII + HEX format to serial port */
  int (*dmphex)(const char* buff, int len);

  /* read raw bytes from debug serial port - limited functionality here!*/
  int (*rd_ser)(char* buff, int num);

  /* non-blocking call to determine if read data is available - i.e. been recieved
     from the other end of the serial port*/
  int (*is_rd_avail)(void);

  /* enable and disable serial port output - this helps in speeding
     up code execution that uses a lot of serial port output
     and also aids
     set enable arg = 1 to enable, 0 to disable*/
  int (*output_enable)(int enable);

  /* check if serial output is enabled or disabled */
  int (*is_output_enable)(void);

  /* read a line of *text* from the serial port - used for shell and user
     input functionality */
  int (*rdline_ser)(char* linebuff, unsigned int* outlen);

  /* utility function to prompt the user for a hexadecimal integer
     over the debug serial port */
  int (*prompt_hexint_ser)(const char* prompt, unsigned int* intbuff);

  /* utility function to prompt the user for a string
     over the debug serial port */
  int (*prompt_string_ser)(const char* prompt,
                           char* stringbuff, unsigned int* num);

  /* toggle an LED based on the format string*/
  int (*tog_led)(const char* fmt, ...);

  /* indicates which leds are available on this platform
     this value is pulled in my dbg_init_oem*/
  unsigned int oem_led_avail;
#endif // BOOT_LOADER

  /* indicates that the debug shell is in use. This parameter
   * is checked to determine whether a host i/f packet needs
   *  to be sent in addition to serial debug */
  unsigned int dbgShellActive;
};

/* ****************************************************************************
  defines / macros to turn on/off debugging related stuff */

/* debug function prototypes
   - see details function docs in macdebug.c*/
extern int dbg_init(struct macops* themacops);
extern int dbg_init_oem(struct macops* themacops);


#endif /* H_MACDEBUG_H */
