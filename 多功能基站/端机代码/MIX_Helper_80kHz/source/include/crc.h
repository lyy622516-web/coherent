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

#ifndef __CRC_H__
#define __CRC_H__

#define CRC_SEED   0xFFFF
#define CRC_RESULT 0x1D0F

extern unsigned char crc5_table[2048];

unsigned char crc5(unsigned char *ptr,unsigned char len);
short crc16(unsigned char *buf,unsigned short length);
void crc16_part(unsigned char *buf,unsigned short length,unsigned short *crcReg);
int check_crc16(unsigned char *pcEpcCrc,unsigned int length);
int check_crc5(unsigned char *buf, unsigned int length);
int check_crc16_withsecmode(unsigned char secmode, unsigned char *pcEpcCrc, unsigned int length);
unsigned long fast_crc32(unsigned long sum, unsigned char *p, unsigned long len);

void b_crc16(unsigned short *shift,unsigned char in,short bitcnt);
void b8_crc16(unsigned short *shift,unsigned char in);

unsigned short hwcrc16(unsigned short *buf, int size);


#endif

