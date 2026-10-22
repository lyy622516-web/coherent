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
#ifndef __MACCMDS_H__
#define __MACCMDS_H__

/* See macexec.c for Command Scheduler Table (cmd_sched_table) */

enum CMD
{
    CMD_NONE                            = 0x00, // CMD_NONE
    CMD_NV_MEM_UPDATE                   = 0x01, // NV Memory Update
    CMD_WROEM                           = 0x02, // Write OEM Configuration Area
    CMD_RDOEM                           = 0x03, // Read OEM Configuration Area
    CMD_ENGTEST                         = 0x04, // Engineering Test - Base command for following sub-commands
/*  CMD_ENGTEST_PACKETS                 = 0x04 [Sub 0x00] Engineering Test - Send All Packet Types */
/*  CMD_ENGTEST_INV_PACKETS             = 0x04 [Sub 0x01] Engineering Test - Send Inventory Packets */
/*  CMD_ENGTEST_RESERVED_02             = 0x04 [Sub 0x02] Engineering Test - Reserved 0x02 */
/*  CMD_ENGTEST_DEBUG_SHELL             = 0x04 [Sub 0x03] Engineering Test - Invoke Debug Shell */
/*  CMD_ENGTEST_POWER_CYCLE_FMSH        = 0x04 [Sub 0x04] Engineering Test - Power Cycle FMSH Reader Chip */
/*  CMD_ENGTEST_RSSI_TEST               = 0x04 [Sub 0x05] Engineering Test - RSSI Streaming Test */
/*  CMD_ENGTEST_PLL_LOCK                = 0x04 [Sub 0x06] Engineering Test - PLL Lock */
/*  CMD_ENGTEST_IFFILTER_TUNE           = 0x04 [Sub 0x07] Engineering Test - TX RX IF Filter Tuning */
/*  CMD_ENGTEST_RESERVED_08             = 0x04 [Sub 0x08] Engineering Test - Reserved 0x08 */
/*  CMD_ENGTEST_SSP_CONTROL             = 0x04 [Sub 0x09] Engineering Test - SSP On/Off Control */
/*  CMD_ENGTEST_BER_PER_TEST            = 0x04 [Sub 0x0A] Engineering Test - BER/PER Test */
/*  CMD_ENGTEST_READ_SENSORS            = 0x04 [Sub 0x0B] Engineering Test - Read Sensors */
/*  CMD_ENGTEST_ANTENNA                 = 0x04 [Sub 0x0C] Engineering Test - Activate Antenna */
/*  CMD_ENGTEST_SIR_TEST                = 0x04 [Sub 0x0D] Engineering Test - SIR Test */
/*  CMD_ENGTEST_TX_COMMAND              = 0x04 [Sub 0x0E] Engineering Test - Tx Command */
/*  CMD_ENGTEST_DEBUG_PACKET            = 0x04 [Sub 0x0F] Engineering Test - Test Debug Packet */
/*  CMD_ENGTEST_MEMORY_DUMP             = 0x04 [Sub 0x10] Engineering Test - Memory Dump */
/*  CMD_ENGTEST_SENSOR_INTERPOLATE      = 0x04 [Sub 0x11] Engineering Test - Calculate Sensor Interpolations */
/*  CMD_ENGTEST_LBT_TEST                = 0x04 [Sub 0x12] Engineering Test - LBT Test */
/*  CMD_ENGTEST_UART_TEST               = 0x04 [Sub 0x13] Engineering Test - UART Test String */
/*  CMD_ENGTEST_LED_TEST                = 0x04 [Sub 0x14] Engineering Test - LED Test */
/*  CMD_ENGTEST_GPIO_CONTROL            = 0x04 [Sub 0x15] Engineering Test - Generic GPIO Control */
/*  CMD_ENGTEST_TX_CONTROL              = 0x04 [Sub 0x16] Engineering Test - Generic Transmitter Control */
/*  CMD_ENGTEST_DAC_CONTROL             = 0x04 [Sub 0x17] Engineering Test - Generic DAC Control */
/*  CMD_ENGTEST_DRM_FILTER              = 0x04 [Sub 0x18] Engineering Test - DRM Filter */
/*  CMD_ENGTEST_RECEIVER_TEST           = 0x04 [Sub 0x19] Engineering Test - Receiver Test */
/*  CMD_ENGTEST_RSSI_MEASUREMENT        = 0x04 [Sub 0x1A] Engineering Test - RSSI Measurement */
/*  CMD_ENGTEST_SSP_STRESS              = 0x04 [Sub 0x1B] Engineering Test - SSP Stress Test */
    CMD_MBPRDREG                        = 0x05, // MAC Bypass Register Read
    CMD_MBPWRREG                        = 0x06, // MAC Bypass Register Write
    CMD_FIRMWARE_UPDATE                 = 0x07, // CMD_FIRMWARE_UPDATE
    CMD_DEPTH_TEST                      = 0x08, // CMD_RESERVED_08 - Command not supported
    CMD_POWER_CAL                       = 0x09, // CMD_RESERVED_09 - Command not supported
    CMD_RESERVED_0A                     = 0x0A, // CMD_RESERVED_0A - Command not supported
    CMD_RESERVED_0B                     = 0x0B, // CMD_RESERVED_0B - Command not supported
    CMD_RDGPIO                          = 0x0C, // Read GPIO
    CMD_WRGPIO                          = 0x0D, // Write GPIO
    CMD_CFGGPIO                         = 0x0E, // Configure GPIO
    CMD_18K6CINV                        = 0x0F, // ISO 18000-6C Inventory
    CMD_18K6CREAD                       = 0x10, // ISO 18000-6C Read
    CMD_18K6CWRITE                      = 0x11, // ISO 18000-6C Write
    CMD_18K6CLOCK                       = 0x12, // ISO 18000-6C Lock
    CMD_18K6CKILL                       = 0x13, // ISO 18000-6C Kill
    CMD_SETPWRMGMTCFG                   = 0x14, // Set Power Management Configuration
    CMD_CLRERR                          = 0x15, // Clear Error
    CMD_RESERVED_16                     = 0x16, // CMD_RESERVED_16 - Command not supported
    CMD_CWON                            = 0x17, // Turn Carrie Wave On
    CMD_CWOFF                           = 0x18, // Turn Carrier Wave Off
    CMD_UPDATELINKPROFILE               = 0x19, // Update Link Profile
    CMD_LBT                             = 0x1A, // CMD_RESERVED_1A - Command not supported
    CMD_CALIBRATE_GG                    = 0x1B, // Calibrate Gross Gains
    CMD_LPROF_RDXCVRREG                 = 0x1C, // Link Profile Transceiver Register Read
    CMD_LPROF_WRXCVRREG                 = 0x1D, // Link Profile Transceiver Register Write
    CMD_18K6CBLOCKERASE                 = 0x1E, // ISO 18000-6C Block Erase
    CMD_18K6CBLOCKWRITE                 = 0x1F, // ISO 18000-6C Block Write
    CMD_POP_SPURWATABLE                 = 0x20, // Populate Spur Workaround Table
    CMD_UPDATESENSORCOEFF               = 0x21, // Update Sensor Coefficients
    CMD_RESERVED_22                     = 0x22, // Transmit Random Data
    CMD_RESERVED_23                     = 0x23, // ISO 18000-6C QT
    CMD_RESERVED_24                     = 0x24, // DC Offset Calibration
    CMD_OEM_STRING_READ                 = 0x25, // OEM String Read
    CMD_OEM_STRING_WRITE                = 0x26, // OEM String Write
    CMD_SET_FREQUENCY                   = 0x27, // Set Frequency
    CMD_FLUSH_OEM                       = 0x28, // Flush OEM
    CMD_KEY_GEN                         = 0x29, // Key Generator
    CMD_FORMAT_OEM                      = 0x2A, // Format OEM
    CMD_RESERVED_2B                     = 0x2B, // LBT RSSI Threshold Calibration
    CMD_RESERVED_2C                     = 0x2C, // PA Bias Calibration
    CMD_RESERVED_2D                     = 0x2D, // Inject Random Tx Data
    CMD_18K6C_MEAS                      = 0x2E, // ISO 18000-6C Measurment
    CMD_18K6C_START_TLOGGER             = 0x2F, // ISO 18000-6C Start Tlogger
    CMD_18K6C_STOP_TLOGGER              = 0x30, // ISO 18000-6C Stop Tlogger
    CMD_18K6C_READMEM                   = 0x31, // ISO 18000-6C Read Memory
    CMD_18K6C_WRITEMEM                  = 0x32, // ISO 18000-6C Write Memory
    CMD_18K6C_REDREG                    = 0x33, // ISO 18000-6C Read Reg
    CMD_18K6C_LOADREGS                  = 0x34, // ISO 18000-6C Load Regs
    CMD_18K6C_LEDCTRL                   = 0x35, // ISO 18000-6C Led Ctrl
    CMD_18K6C_STATECHECK                = 0x36, // ISO 18000-6C State Check
#ifdef SUPPORT_29K					
    CMD_29KINV                          = 0x37,
    CMD_29KREAD                         = 0x38,
    CMD_29KWRITE                        = 0x39,
    CMD_29KLOCK                         = 0x3A,
    CMD_29KKILL                         = 0x3B,
    CMD_29KERASE                        = 0x3C,
#endif
    CMD_RESERVED_3D                     = 0x3D,
    CMD_RESERVED_3E                     = 0x3E,
    CMD_RESERVED_3F                     = 0x3F,
    CMD_RESERVED_40                     = 0x40,
    CMD_RESERVED_41                     = 0x41,
    CMD_RESERVED_42                     = 0x42,
    CMD_RESERVED_43                     = 0x43,
    CMD_RESERVED_44                     = 0x44,    
#ifdef SUPPORT_29K					
    CMD_29K_LEDCTRL                     = 0x45,  //Led Ctrl
	  CMD_RESERVED_46                     = 0x46, //
    CMD_RESERVED_47                     = 0x47, //
    CMD_RESERVED_48                     = 0x48, //
	  CMD_RESERVED_49                     = 0x49, //
    CMD_RESERVED_4A                     = 0x4A, //
    CMD_RESERVED_4B                     = 0x4B, //
    CMD_RESERVED_4C                     = 0x4C, //
    CMD_RESERVED_4D                     = 0x4D, //		
#endif
    CMD_RESERVED_4E                     = 0x4E, //
		CMD_RESERVED_4F                     = 0x4F, //
    CMD_RESERVED_50                     = 0x50, //
    CMD_RESERVED_51                     = 0x51, //
	  CMD_RESERVED_52                     = 0x52, //
    CMD_RESERVED_53                     = 0x53, //
    CMD_RESERVED_54                     = 0x54, //
    CMD_RESERVED_55                     = 0x55, //
    CMD_RESERVED_56                     = 0x56, //		
#ifdef SUPPORT_6B					
    CMD_6BINV                           = 0x57,
    CMD_6BREAD                          = 0x58,
	  CMD_6BWRITE                         = 0x59,
	  CMD_6BLOCK                          = 0x5A,
	  CMD_6BQUERYLOCK                     = 0x5B,
#endif
    CMD_18K6C_DEEPSLEEP                 = 0x5C, // ISO 18000-6C Deep Sleep
    CMD_18K6C_WAKEUP                    = 0x5D,
    CMD_18K6CTESTREAD                   = 0x5E, // ISO 18000-6C Test Read
    CMD_18K6CTESTWRITE		              = 0x5F  // ISO 18000-6C Test Write
};

#define NUM_CMDS                       96//69
#define CMD_INVALIDVAL                 0xFFFFFFFF

/* Constants - CMD_MBPRDREG, CMD_MBPWRREG */
#define MBP_FIRST_ADDR      0x0C01
#define MBP_LAST_ADDR       0x0EFF

/* Control Channel Commands */
#define CTLCMD_CANCEL             0x4001
#define CTLCMD_SOFTRESET          0x4002
#define CTLCMD_ABORT              0x4003
#define CTLCMD_PAUSE              0x4004
#define CTLCMD_RESUME             0x4005
#define CTLCMD_GETSERIALNUMBER    0x4006
#define CTLCMD_RESETTOBOOTLOADER  0x4007

#endif

