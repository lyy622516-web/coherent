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
#ifndef H_HANDSHAKEIF_H
#define H_HANDSHAKEIF_H

#include <mac.h>

#define HOST_USB   OEMCFG_PHYS_HOST_IF_USB
#define HOST_UART  OEMCFG_PHYS_HOST_IF_UART
#define HOST_AUTO  OEMCFG_PHYS_HOST_IF_AUTO
#define HOST_NONE  OEMCFG_PHYS_HOST_IF_NONE

#define RESET_TO_BOOT_LOADER_KEY 0xA5A5A500
#define LAST_ERROR_KEY           0xA5A50000


/* handshake interface struct
   contains function pointers setup at runtime to access
   the handshake interface functions
*/

struct handshakeif_ops
{
  /* sets the handshake interface reset control words */
  int (*setResetControls)(unsigned int key, unsigned int hostInterface);

  /* clears the handshake interface reset control words */
  void (*clearResetControls)(void);

  /* returns true if the handshake interface reset control words indicate the 
     Boot Loader should remain active, and returns false otherwise */
  int (*stayInBootLoader)(unsigned int *pHostInterface);

  /* sets the handshake interface mac_active word */
  void (*setMacActive)(void);

  /* clears the handshake interface mac_active word */
  void (*clearMacActive)(void);

  /* returns the current value of the handshake interface mac_active word */
  unsigned int (*getMacActive)(void);

  /* sets the handshake interface last error words */
  int (*setLastError)(unsigned int key, unsigned int lastError);

  /* returns the current value of the handshake interface last error */
  unsigned int (*getLastError)(void);

  /* clears the handshake interface last error words */
  void (*clearLastError)(void);
};


/* Initialization function - called at power up */
int handshakeif_init(struct macops* themacops);

#endif /* H_HANDSHAKEIF_H -- way at the top*/
