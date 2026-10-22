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


#ifndef __FUNCTION_H_
#define __FUNCTION_H_

#include  <stdio.h>
#include  <string.h>
#include  <ctype.h>
#include  <stdlib.h>
#include  <stdarg.h>
#include "stdint.h"

/* Includes ------------------------------------------------------------------*/

#include "fm15f3xx.h"
#include "fm15f3xx_conf.h"
#include "system_fm15f3xx.h"
#include "core_cm3.h"
#include "sys.h"

//返回状态值
//#define FM_OK				0x00
//#define ERR_FM_CMD_ERR		0x1C
//#define ERR_FM_ERASEFLASH	0x20
//#define ERR_FM_WRITEFLASH 	0x21


#if	APP_NO_IAP==1
#define APP_ADDR	1
#endif

/* Exported types ------------------------------------------------------------*/
#define REG_T(X)		    (*(volatile unsigned long *)(X))
#define REG32(addr)     (*(( volatile unsigned long *)(addr)))

//#define assert_param(expr) ((void)0)

typedef unsigned char  BOOLEAN;
typedef unsigned char  INT8U;                    /* Unsigned  8 bit quantity                           */
typedef signed   char  INT8S;                    /* Signed    8 bit quantity                           */
typedef unsigned short INT16U;                   /* Unsigned 16 bit quantity                           */
typedef signed   short INT16S;                   /* Signed   16 bit quantity                           */
typedef unsigned int   INT32U;                   /* Unsigned 32 bit quantity                           */
typedef signed   int   INT32S;                   /* Signed   32 bit quantity                           */
typedef float          FP32;                     /* Single precision floating point                    */
typedef double         FP64;                     /* Double precision floating point                    */

#define BIT0  0x00000001
#define BIT1  0x00000002
#define BIT2  0x00000004
#define BIT3  0x00000008
#define BIT4  0x00000010
#define BIT5  0x00000020
#define BIT6  0x00000040
#define BIT7  0x00000080
#define BIT8  0x00000100
#define BIT9  0x00000200
#define BIT10 0x00000400
#define BIT11 0x00000800
#define BIT12 0x00001000
#define BIT13 0x00002000
#define BIT14 0x00004000
#define BIT15 0x00008000
#define BIT16 0x00010000
#define BIT17 0x00020000
#define BIT18 0x00040000
#define BIT19 0x00080000
#define BIT20 0x00100000
#define BIT21 0x00200000
#define BIT22 0x00400000
#define BIT23 0x00800000
#define BIT24 0x01000000
#define BIT25 0x02000000
#define BIT26 0x04000000
#define BIT27 0x08000000
#define BIT28 0x10000000
#define BIT29 0x20000000
#define BIT30 0x40000000
#define BIT31 0x80000000


/*********************************************************************************************************
  通用宏定义
*********************************************************************************************************/
#define PROGRAM_IAP_BASE       FLASH_IAP_ADDR
#define PROGRAM_IAP_LENGTH     0X6000

#define PROGRAM_APP_BASE       FLASH_APP1_ADDR
#define PROGRAM_APP_LENGTH     0X50000

#ifndef HIGH
#define	HIGH      		1
#endif

#ifndef LOW
#define	LOW       		0
#endif

#ifndef TRUE
#define TRUE        	1
#endif										//TRUE

#ifndef FALSE
#define FALSE       	0
#endif										//FALSE

#ifndef ON
#define ON        		1
#endif										//ON

#ifndef OFF
#define OFF		       	0
#endif										//OFF

#ifndef NULL
#define NULL    		((void *)0)
//地址为0的指针,void*类型的指针可以默认转换成任何类型的指针。因此我们的空指针就定义成上述
#endif

//初始化缓存数组,所有内容清零
//#define ClrLongBuf(buf) 		memset(buf, 0x00, sizeof(buf));


/** The upper 8 bits of a 32 bit value */
//lint -emacro(572,MSB) // Suppress warning 572 "Excessive shift value"
#define MSB_32(a) (((a) & 0xFF000000) >> 24)
/** The lower 8 bits (of a 32 bit value) */
#define LSB_32(a) ((a) & 0x000000FF)

/** The upper 8 bits of a 16 bit value */
//lint -emacro(572,MSB_16) // Suppress warning 572 "Excessive shift value"
#define MSB_16(a) (((a) & 0xFF00) >> 8)
/** The lower 8 bits (of a 16 bit value) */
#define LSB_16(a) ((a) & 0x00FF)

/** Leaves the minimum of the two 32-bit arguments */
/*lint -emacro(506, MIN) */ /* Suppress "Constant value Boolean */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
/** Leaves the maximum of the two 32-bit arguments */
/*lint -emacro(506, MAX) */ /* Suppress "Constant value Boolean */
#define MAX(a, b) ((a) < (b) ? (b) : (a))

/** Concatenates two parameters. Useful as a second level of indirection,
 *  when a parameter can be macro itself. */
#define CONCAT_2(p1, p2)      p1##p2
/** Concatenates three parameters. Useful as a second level of indirection,
 *  when a parameter can be macro itself. */
#define CONCAT_3(p1, p2, p3)  p1##p2##p3

/**@brief Set a bit in the uint32 word.
 *
 * @param[in] W  Word whose bit is being set.
 * @param[in] B  Bit number in the word to be set.
 */
#ifndef SET_BIT
#define SET_BIT(W,B)  ((W) |= (uint32_t)(1U << (B)))
#endif

/**@brief Clears a bit in the uint32 word.
 *
 * @param[in] W   Word whose bit is to be cleared.
 * @param[in] B   Bit number in the word to be cleared.
 */
#ifndef SET_BIT
#define CLR_BIT(W, B) ((W) &= (~((uint32_t)1 << (B))))
#endif

typedef unsigned char BOOLEAN;

typedef unsigned char  UINT8, U8, BYTE, u8,uint8_t;
typedef unsigned short UINT16, U16, WORD, u16,uint16_t;
typedef unsigned int   UINT32, U32, DWORD, u32,uint32_t;

typedef int32_t  s32;
typedef int16_t s16;
typedef int8_t  s8;

typedef const int32_t sc32;  /*!< Read Only */
typedef const int16_t sc16;  /*!< Read Only */
typedef const int8_t sc8;   /*!< Read Only */

typedef __IO int32_t  vs32;
typedef __IO int16_t  vs16;
typedef __IO int8_t   vs8;

typedef __I int32_t vsc32;  /*!< Read Only */
typedef __I int16_t vsc16;  /*!< Read Only */
typedef __I int8_t vsc8;   /*!< Read Only */

typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;

typedef const uint32_t uc32;  /*!< Read Only */
typedef const uint16_t uc16;  /*!< Read Only */
typedef const uint8_t uc8;   /*!< Read Only */

typedef __IO uint32_t  vu32;
typedef __IO uint16_t vu16;
typedef __IO uint8_t  vu8;

typedef __I uint32_t vuc32;  /*!< Read Only */
typedef __I uint16_t vuc16;  /*!< Read Only */
typedef __I uint8_t vuc8;   /*!< Read Only */

typedef  void (*pFunction)(void);

void IntToUnicode (uint32_t value, uint8_t *pbuf, uint8_t len);
u8 uitoa(u16 n,u8* s);
u32 power(u8 n);
u32 calpow(u8 m,u8 n);
u16 ComputeCrc(const u16 InitCRC, const u8 *Data, const u32 Length);
u16 CalculateAppCrc(void);
u16 CalculateIapCrc(void);
u8 CalcBCC(u8 *ibuf,u16 ilen);
u32 CalcSum(u8 *ibuf, u16 ilen); 

u16 CRC16_CCITT(u8* pchMsg, u16 wDataLen);
u16 CRC16_CCITT_CalculateBuf(u8 *ptr, u16 len);


void StrToHex(BYTE *pbDest, BYTE *pbSrc, int nLen);
void HexToStr(BYTE *pbDest, BYTE *pbSrc, int nLen);

U32 le32p_to_cpu(U8*p);
U32 be32p_to_cpu(const U8*p);
void cpu_to_le32p(U8*p, U32 n);
void cpu_to_be32p(U8*p, U32 n);
U32 le16p_to_cpu(const U8*p);
U32 be16p_to_cpu(U8*p);
U32 le24p_to_cpu(U8*p);
void cpu_to_le16p(U8*p, U32 n);
void cpu_to_be16p(U8*p, U32 n);

int atoi_b(u8 *s, u32 sl);
int htoi(char s[]);
char* itoa(int64_t num,char* str,int radix);

int base64_encode(const char *buf, const long size, char *base64Char);
char *base64_decode(const char *base64Char, const long base64CharSize, char *originChar, long originCharSize);

int AesFill(unsigned char *d, int len, unsigned char *buf);
int CheckAesFill(unsigned char *d, int len, unsigned char *buf);

void ClrLongBuf(void* buf, u32 n);
char* month_to_num(char* month);

#endif


