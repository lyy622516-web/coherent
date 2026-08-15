/**
************************************* Copyright ******************************
* (C) Copyright 2021,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : rtc.h
* Version    : v1.0
* Author     : TuYW
* Date       : 2021-01-15
* Description:
*******************************************************************************/


#ifndef __RTC_H_
#define __RTC_H_

typedef struct
{
    u8 yy;
    u8 mm;
    u8 dd;
    u8 hh;
    u8 min;
    u8 ss;
} tClock;


extern tClock g_sSysTime;
extern u8 g_bRealTime[7];

void RTC_Configuration(void);
void RTC_SetClock(tClock time);
void RTC_GetClock(tClock *time);

void RTC_StructToData(tClock *s_time,u8 *d_time);
void RTC_DataToStruct(u8 *d_time,tClock *s_time);


#endif


