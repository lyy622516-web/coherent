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
#ifndef __MACVERSION_H__
#define __MACVERSION_H__

/* MAC Firmware Version Numbers, using the version specification:
 *   major.minor.maintenance.release number
 *
 * major version:       up to 2 decimal digits
 * minor version:       up to 2 decimal digits
 * maintenance version: up to 2 decimal digits
 * release version:     up to 3 decimal digits
 */
#define MAC_VERSION_MAJOR_NUMBER         0
#define MAC_VERSION_MINOR_NUMBER         2
#define MAC_VERSION_MAINTENANCE_NUMBER   8
#define MAC_VERSION_RELEASE_NUMBER       27

/* MAC Firmware Version formatted as defined for MAC register MAC_VER */
#define MAC_VERSION   ((MAC_VERSION_MAJOR_NUMBER       << 24)  | \
                       (MAC_VERSION_MINOR_NUMBER       << 16)  | \
                       (MAC_VERSION_MAINTENANCE_NUMBER <<  8)  | \
                       (MAC_VERSION_RELEASE_NUMBER     <<  0))


/* Support macros for representing the MAC Firmware version numbers as strings */
#define STR(_X_) #_X_
#define MACRONAMETOVALUE(NAME) STR(NAME)

#define MAC_VERSION_MAJOR_NUMBER_STRING        MACRONAMETOVALUE(MAC_VERSION_MAJOR_NUMBER)
#define MAC_VERSION_MINOR_NUMBER_STRING        MACRONAMETOVALUE(MAC_VERSION_MINOR_NUMBER)
#define MAC_VERSION_MAINTENANCE_NUMBER_STRING  MACRONAMETOVALUE(MAC_VERSION_MAINTENANCE_NUMBER)
#define MAC_VERSION_RELEASE_NUMBER_STRING      MACRONAMETOVALUE(MAC_VERSION_RELEASE_NUMBER)

#endif

