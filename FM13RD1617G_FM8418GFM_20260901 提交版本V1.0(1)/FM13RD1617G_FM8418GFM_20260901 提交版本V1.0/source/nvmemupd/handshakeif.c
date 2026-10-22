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

unsigned int HS_LAST_ERROR;
unsigned int HS_LAST_ERROR_INV;
unsigned int HS_RESET_CONTROL;
unsigned int HS_RESET_CONTROL_INV;
unsigned int HS_MAC_ACTIVE;

#define STAY_BOOT_LOADER_USB   (RESET_TO_BOOT_LOADER_KEY | HOST_USB)
#define STAY_BOOT_LOADER_UART  (RESET_TO_BOOT_LOADER_KEY | HOST_UART)

/*
  handshakeif_setResetToBootLoaderControls
  Description:
    This function sets the handshake interface reset control words to achieve
    a ResetToBootLoader reset.  The key argument must match the 
    RESET_TO_BOOT_LOADER_KEY, and the hostInterface argument specifies which host 
    interface should be active when the Boot Loader comes out of Reset.

  Returns:
    0  = success
    -1 = invalid parameters

*/
static int handshakeif_setResetToBootLoaderControls(unsigned int key, unsigned int hostInterface)
{
    int retval = 0;

    if ((RESET_TO_BOOT_LOADER_KEY == key) &&
        ((HOST_USB == hostInterface) || (HOST_UART == hostInterface)))
    {
        *(unsigned int *)&HS_RESET_CONTROL     =   RESET_TO_BOOT_LOADER_KEY | hostInterface;
        *(unsigned int *)&HS_RESET_CONTROL_INV = ~(RESET_TO_BOOT_LOADER_KEY | hostInterface);
    }
    else
    {
        retval = -1;
    }

    return retval;
}


/*
  handshakeif_clearResetToBootLoaderControl
  Description:
    This function clears the handshake interface reset control words.
*/
static void handshakeif_clearResetToBootLoaderControls(void)
{
    *(unsigned int *)&HS_RESET_CONTROL     = 0;
    *(unsigned int *)&HS_RESET_CONTROL_INV = 0;
}

/*
  handshakeif_setLastError
  Description:
    This function sets the handshake interface last error words to store
    the last macerrno across a reset. The key argument must match the 
    LAST_ERROR_KEY, and the lastError argument specifies the last macerrno.

  Returns:
    0  = success
    -1 = invalid parameters

*/
static int handshakeif_setLastError(unsigned int key, unsigned int lastError)
{
    int retval = 0;

    if (LAST_ERROR_KEY == key)
    {
        /* Store the key in the upper 16 bits and the lastError in the lower 16 bits */
        *(unsigned int *)&HS_LAST_ERROR     =   LAST_ERROR_KEY | (lastError & 0xFFFF);
        *(unsigned int *)&HS_LAST_ERROR_INV = ~(LAST_ERROR_KEY | (lastError & 0xFFFF));
    }
    else
    {
        retval = -1;
    }

    return retval;
}

/*
  handshakeif_getLastError
  Description:
    This function returns the handshake interface last error word
    if the last error key matches and HS_LAST_ERROR_INV is the 
    inverse of HS_LAST_ERROR, otherwise it returns MACERR_SUCCESS.
*/
static unsigned int handshakeif_getLastError(void)
{
    int retval = MACERR_SUCCESS;
    unsigned int last_error     = *(unsigned int *)&HS_LAST_ERROR;
    unsigned int last_error_inv = *(unsigned int *)&HS_LAST_ERROR_INV;

    if ((LAST_ERROR_KEY == (last_error & 0xFFFF0000)) &&
        (~last_error    == last_error_inv))
    {
        /* last error is stored in the lower 16 bits */
        retval = last_error & 0xFFFF;
    }
    
    return retval;
}

/*
  handshakeif_clearLastError
  Description:
    This function clears the handshake interface last error words.
*/
static void handshakeif_clearLastError(void)
{
    *(unsigned int *)&HS_LAST_ERROR     = 0;
    *(unsigned int *)&HS_LAST_ERROR_INV = 0;
}

/*
  handshakeif_isStayInBootLoader
  Description:
    This function returns true if the handshake interface reset control
    words indicate the Boot Loader should remain active, and returns false
    otherwise.  If it returns true, the host interface selection is returned
    in the argument.
*/
static int handshakeif_stayInBootLoader(unsigned int *pHostInterface)
{
    int retval = 1;
    if ((STAY_BOOT_LOADER_USB  == *(unsigned int *)&HS_RESET_CONTROL)  &&
        (~STAY_BOOT_LOADER_USB == *(unsigned int *)&HS_RESET_CONTROL_INV))
    {
        *pHostInterface = HOST_USB;
    }
    else if ((STAY_BOOT_LOADER_UART  == *(unsigned int *)&HS_RESET_CONTROL)  &&
             (~STAY_BOOT_LOADER_UART == *(unsigned int *)&HS_RESET_CONTROL_INV))
    {
        *pHostInterface = HOST_UART;
    }
    else
    {
        retval = 0;
    }
    return retval;
}

/*
  handshakeif_setMacActive
  Description:
    This function sets the handshake interface mac_active word to indicate the 
    MAC Firmware is now active.
*/
static void handshakeif_setMacActive(void)
{
    *(unsigned int *)&HS_MAC_ACTIVE = 1;
}


/*
  handshakeif_clearMacActive
  Description:
    This function clears the handshake interface mac_active word.
*/
static void handshakeif_clearMacActive(void)
{
    *(unsigned int *)&HS_MAC_ACTIVE = 0;
}


/*
  handshakeif_getMacActive
  Description:
    This function returns the current value of the handshake interface mac_active word.
*/
static unsigned int handshakeif_getMacActive(void)
{
    return (*(unsigned int *)&HS_MAC_ACTIVE);
}


/*
  handshakeif_init

  Description:
  Performs handshake interface initialization, which is just setting
  up the access function pointers. 

  On successful return the handshake interface is ready to
  be used by the firmware. 
  
  Returns on success:
  0

  Returns on failure:
  -1
*/
int handshakeif_init(struct macops* themacops)
{
    themacops->handshakeif.clearMacActive     = handshakeif_clearMacActive;;
    themacops->handshakeif.clearResetControls = handshakeif_clearResetToBootLoaderControls;
    themacops->handshakeif.getMacActive       = handshakeif_getMacActive;
    themacops->handshakeif.setMacActive       = handshakeif_setMacActive;
    themacops->handshakeif.setResetControls   = handshakeif_setResetToBootLoaderControls;
    themacops->handshakeif.stayInBootLoader   = handshakeif_stayInBootLoader;
    themacops->handshakeif.setLastError       = handshakeif_setLastError;
    themacops->handshakeif.getLastError       = handshakeif_getLastError;
    themacops->handshakeif.clearLastError     = handshakeif_clearLastError;

    return 0;
}

