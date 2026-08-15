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

const lbt_formatoemdata_t  rftc_lbt_profile_FM13RD[] = {
    { 0x000003C3, 0x00000001 }, // LBT Configuration
    { 0x000000B6, 0x00002710 }, // Listen Time Us
    { 0x0000009C, 0x00000038 }, // LBT Threshold
    { 0x00000152, 0x00002222 }, // Cordic Setting 0 (+0.200 mhz offset)
    { 0x00000153, 0x00000000 }, // Cordic Setting 1 (Disbaled)
    { 0x00000154, 0x00000000 }, // Cordic Setting 2 (Disbaled)
    { 0x00000155, 0x00000000 }, // Cordic Setting 3 (Disbaled)
    { 0x00000156, 0x00000000 }, // Cordic Setting 4 (Disbaled)
    { 0x0000015C, 0x80BF0000 }, // Xcvr Setting 0
    { 0x0000015D, 0x80C00028 }, // Xcvr Setting 1
    { 0x0000015E, 0x80C10009 }, // Xcvr Setting 2
    { 0x0000015F, 0x80C20017 }, // Xcvr Setting 3
    { 0x00000160, 0x80C30031 }, // Xcvr Setting 4
    { 0x00000161, 0x80C4005F }, // Xcvr Setting 5
    { 0x00000162, 0x80C500C2 }, // Xcvr Setting 6
    { 0x00000163, 0x80C60284 }, // Xcvr Setting 7
    { 0x00000164, 0x80C70000 }, // Xcvr Setting 8
    { 0x00000165, 0x80C80000 }, // Xcvr Setting 9
    { 0x00000166, 0x80C90078 }, // Xcvr Setting 10
    { 0x00000167, 0x80CA01FE }, // Xcvr Setting 11
    { 0x00000168, 0x80CB07F8 }, // Xcvr Setting 12
    { 0x00000169, 0x80CD0000 }, // Xcvr Setting 13
    { 0x0000016A, 0x80CE0200 }, // Xcvr Setting 14
    { 0x0000016B, 0x80CF0000 }, // Xcvr Setting 15
    { 0x0000016C, 0x80D00000 }, // Xcvr Setting 16
    { 0x0000016D, 0x80D10000 }, // Xcvr Setting 17
    { 0x0000016E, 0x80D20000 }, // Xcvr Setting 18
    { 0x0000016F, 0x80D30000 }, // Xcvr Setting 19
    { 0x00000170, 0x80D40000 }, // Xcvr Setting 20
    { 0x00000171, 0x80D50000 }, // Xcvr Setting 21
    { 0x00000172, 0x80D60000 }, // Xcvr Setting 22
    { 0x00000173, 0x80E11400 }, // Xcvr Setting 23
    { 0x00000174, 0x80E31400 }, // Xcvr Setting 24
    { 0x00000175, 0x80E50000 }, // Xcvr Setting 25
    { 0x00000176, 0x80E70000 }, // Xcvr Setting 26
    { 0x00000177, 0x80E90000 }, // Xcvr Setting 27
    { 0x00000178, 0x80EB0000 }, // Xcvr Setting 28
    { 0x00000179, 0x80ED0000 }, // Xcvr Setting 29
    { 0x0000017A, 0x80EF0000 }, // Xcvr Setting 30
    { 0x0000017B, 0x80F1000B }, // Xcvr Setting 31
    { 0x0000017C, 0x80F30003 }, // Xcvr Setting 32
    { 0x0000017D, 0x80FA0400 }, // Xcvr Setting 33
    { 0x0000017E, 0x80FB0400 }, // Xcvr Setting 34
    { 0x0000017F, 0x81000003 }, // Xcvr Setting 35
    { 0x00000180, 0x8101FFFF }, // Xcvr Setting 36
    { 0x00000181, 0x81030004 }, // Xcvr Setting 37
    { 0x00000182, 0x810D0000 }, // Xcvr Setting 38
    { 0x00000183, 0x810E0006 }, // Xcvr Setting 39
    { 0x00000184, 0x810F0000 }, // Xcvr Setting 40
    { 0x00000185, 0x81190000 }, // Xcvr Setting 41
    { 0x00000186, 0x811B00F4 }, // Xcvr Setting 42
    { 0x00000187, 0x82100003 }, // Xcvr Setting 43
    { 0x00000188, 0x82110003 }, // Xcvr Setting 44
    { 0x00000189, 0x82130000 }, // Xcvr Setting 45
    { 0x0000018A, 0x82150000 }, // Xcvr Setting 46
    { 0x0000018B, 0x82200000 }, // Xcvr Setting 47
    { 0x0000018C, 0x82212222 }, // Xcvr Setting 48
    { 0x0000018D, 0x82220000 }, // Xcvr Setting 49
    { 0x0000018E, 0x82230000 }, // Xcvr Setting 50
    { 0x0000018F, 0x82600000 }, // Xcvr Setting 51
    { 0x00000190, 0x82620000 }, // Xcvr Setting 52
    { 0x00000191, 0x82640000 }, // Xcvr Setting 53
    { 0x00000192, 0x82660000 }, // Xcvr Setting 54
    { 0x00000193, 0x82800000 }, // Xcvr Setting 55
    { 0x00000194, 0x8281000F }, // Xcvr Setting 56
    { 0x00000195, 0x8282FFFF }, // Xcvr Setting 57
    { 0x00000196, 0x82830000 }, // Xcvr Setting 58
    { 0x00000197, 0x82910003 }, // Xcvr Setting 59
    { 0x00000198, 0x829B0000 }, // Xcvr Setting 60
    { 0x00000199, 0x829C0000 }, // Xcvr Setting 61
    { 0x0000019A, 0x82A00003 }, // Xcvr Setting 62
    { 0x0000019B, 0x83000B81 }, // Xcvr Setting 63
    { 0x0000019C, 0x83010020 }, // Xcvr Setting 64
    { 0x0000019D, 0x83020051 }, // Xcvr Setting 65
    { 0x0000019E, 0x83030018 }, // Xcvr Setting 66
    { 0x0000019F, 0x8304FFC1 }, // Xcvr Setting 67
    { 0x000001A0, 0x8305FFE2 }, // Xcvr Setting 68
    { 0x000001A1, 0x83060046 }, // Xcvr Setting 69
    { 0x000001A2, 0x8307000F }, // Xcvr Setting 70
    { 0x000001A3, 0x8308FFB7 }, // Xcvr Setting 71
    { 0x000001A4, 0x83090004 }, // Xcvr Setting 72
    { 0x000001A5, 0x830A004E }, // Xcvr Setting 73
    { 0x000001A6, 0x830BFFDB }, // Xcvr Setting 74
    { 0x000001A7, 0x830CFFBD }, // Xcvr Setting 75
    { 0x000001A8, 0x830D0044 }, // Xcvr Setting 76
    { 0x000001A9, 0x830E0030 }, // Xcvr Setting 77
    { 0x000001AA, 0x830FFF9A }, // Xcvr Setting 78
    { 0x000001AB, 0x8310FFFA }, // Xcvr Setting 79
    { 0x000001AC, 0x83110078 }, // Xcvr Setting 80
    { 0x000001AD, 0x8312FFD4 }, // Xcvr Setting 81
    { 0x000001AE, 0x8313FF85 }, // Xcvr Setting 82
    { 0x000001AF, 0x8314006F }, // Xcvr Setting 83
    { 0x000001B0, 0x8315005E }, // Xcvr Setting 84
    { 0x000001B1, 0x8316FF56 }, // Xcvr Setting 85
    { 0x000001B2, 0x8317FFDC }, // Xcvr Setting 86
    { 0x000001B3, 0x831800DB }, // Xcvr Setting 87
    { 0x000001B4, 0x8319FFC6 }, // Xcvr Setting 88
    { 0x000001B5, 0x831AFF18 }, // Xcvr Setting 89
    { 0x000001B6, 0x831B00AB }, // Xcvr Setting 90
    { 0x000001B7, 0x831C00C8 }, // Xcvr Setting 91
    { 0x000001B8, 0x831DFED6 }, // Xcvr Setting 92
    { 0x000001B9, 0x831EFF98 }, // Xcvr Setting 93
    { 0x000001BA, 0x831F019A }, // Xcvr Setting 94
    { 0x000001BB, 0x8320FFC3 }, // Xcvr Setting 95
    { 0x000001BC, 0x8321FE1D }, // Xcvr Setting 96
    { 0x000001BD, 0x83220135 }, // Xcvr Setting 97
    { 0x000001BE, 0x832301DE }, // Xcvr Setting 98
    { 0x000001BF, 0x8324FD7A }, // Xcvr Setting 99
    { 0x000001C0, 0x8325FEA9 }, // Xcvr Setting 100
    { 0x000001C1, 0x83260466 }, // Xcvr Setting 101
    { 0x000001C2, 0x8327FFBE }, // Xcvr Setting 102
    { 0x000001C3, 0x8328F828 }, // Xcvr Setting 103
    { 0x000001C4, 0x8329061D }, // Xcvr Setting 104
    { 0x000001C5, 0x832A1FAF }, // Xcvr Setting 105
    { 0x000001C6, 0x832B0000 }, // Xcvr Setting 106
    { 0x000001C7, 0x832C0000 }, // Xcvr Setting 107
    { 0x000001C8, 0x832D0000 }, // Xcvr Setting 108
    { 0x000001C9, 0x832E0000 }, // Xcvr Setting 109
    { 0x000001CA, 0x84001FFF }, // Xcvr Setting 110
    { 0x000001CB, 0x8401003C }, // Xcvr Setting 111
    { 0x000001CC, 0x8402007F }, // Xcvr Setting 112
    { 0x000001CD, 0x84100003 }, // Xcvr Setting 113
    { 0x000001CE, 0x84110001 }, // Xcvr Setting 114
    { 0x000001CF, 0x8412000E }, // Xcvr Setting 115
    { 0x000001D0, 0x84130003 }, // Xcvr Setting 116
    { 0x000001D1, 0x84140DDA }, // Xcvr Setting 117
    { 0x000001D2, 0x84151EFB }, // Xcvr Setting 118
    { 0x000001D3, 0x84167EA8 }, // Xcvr Setting 119
    { 0x000001D4, 0x841A0000 }, // Xcvr Setting 120
    { 0x000001D5, 0x841B0000 }, // Xcvr Setting 121
    { 0x000001D6, 0x845000C7 }, // Xcvr Setting 122
    { 0xFFFFFFFF, 0xFFFFFFFF }  /* Table Terminator */
};

/* End of generated file */

