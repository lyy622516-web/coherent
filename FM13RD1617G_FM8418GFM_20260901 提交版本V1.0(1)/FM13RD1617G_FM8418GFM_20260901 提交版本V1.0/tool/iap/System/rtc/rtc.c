/**
************************************* Copyright ******************************
* (C) Copyright 2021,TuYW,FMSH,China.
* All Rights Reserved
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*
* FileName   : rtc.c
* Version    : v1.0
* Author     : TuYW
* Date       : 2021-01-15
* Description:
*******************************************************************************/

#include <time.h>

#include "function.h"
#include "rtc.h"
#include "delay.h"

#define BKP_DR0                           (0)
#define BKP_DR1                           (1)

tClock g_sSysTime= {0};
u8 g_bRealTime[7]= {0};

//平年的月份日期表
const u8 mon_table[12]= {31,28,31,30,31,30,31,31,30,31,30,31};


//判断是否是闰年函数
//输出:该年份是不是闰年.1,是.0,不是
u8 IsLeapYear(u16 year)
{
    year += 2000;
    if(year%4 == 0) //必须能被4整除
    {
        if(year%100 == 0)
        {
            if(year%400 == 0)return 1;//如果以00结尾,还要能被400整除
            else return 0;
        } else return 1;
    } else return 0;
}

//设置时钟
//把输入的时钟转换为秒钟
//以2000年1月1日为基准
//2000~2136年为合法年份
//返回值:0,输入年份非法;>0,秒时间戳;
u32 Time2TimeStamp(tClock time)
{
    u8 t;
    u32 seccount=0;
    if(time.yy > 136)return 0;
    for(t=0 ; t<time.yy ; t++)	//把所有年份的秒钟相加
    {
        if(IsLeapYear(t))seccount += 31622400;	//闰年的秒钟数
        else seccount += 31536000;	//平年的秒钟数
    }
    time.mm -= 1;
    for(t=0 ; t<time.mm ; t++)	//把前面月份的秒钟数相加
    {
        seccount += (u32)mon_table[t]*86400;	//月份秒钟数相加
        if(IsLeapYear(time.yy) && t == 1)	seccount += 86400;	//闰年2月份增加一天的秒钟数
    }
    seccount += (u32)(time.dd-1)*86400;	//把前面日期的秒钟数相加
    seccount += (u32)time.hh*3600;	//小时秒钟数
    seccount += (u32)time.min*60;	//分钟秒钟数
    seccount += time.ss;	//最后的秒钟加上去
    return seccount;
}

//得到当前的时间
//返回值:0,成功;其他:错误代码.
void TimeStamp2Time(tClock *time)
{
    u32 seccount=0;
    u32 daycount=0;
    u8 count=0;
    seccount = LL_RTC_GetSecondTimerValue();
    daycount = seccount/86400;	//得到天数(秒钟数对应的)
    if(daycount != 0)	//超过一天了
    {
        count=00;	//从2000年开始
        while(daycount >= 365)
        {
            if(IsLeapYear(count))	//是闰年
            {
                if(daycount >= 366) daycount -= 366;	//闰年的秒钟数
                else {
                    count++;
                    break;
                }
            }
            else daycount -= 365;	  //平年
            count++;
        }
        time->yy = count;	//得到年份
        count=0;
        while(daycount >= 28)	//超过了一个月
        {
            if(IsLeapYear(time->yy) && count == 1)	//当年是不是闰年/2月份
            {
                if(daycount >= 29) daycount -= 29;	//闰年的秒钟数
                else break;
            }
            else
            {
                if(daycount >= mon_table[count]) daycount -= mon_table[count];	//平年
                else break;
            }
            count++;
        }
        time->mm = count+1;	//得到月份
        time->dd = daycount+1;	//得到日期
    }
    daycount = seccount%86400;	//得到秒钟数
    time->hh = daycount/3600;		//小时
    time->min = (daycount%3600)/60;	//分钟
    time->ss = (daycount%3600)%60;	//秒钟
}


/*
 * 函数名：RTC_Configuration
 * 描述  ：配置RTC
 * 输入  ：无
 * 输出  ：无
 * 调用  ：外部调用
 */
void RTC_Configuration(void)
{
    tClock time= {19,1,1,0,0,0};	//初始化时间
    u32 timestamp;
    uint32_t retval;

    /* Allow access to BKP And RTC Domain */
    /* Enable VMAIN_ISO_OPEN and BAT_ISO_N */
	LL_BKP_DisableVmain2Vbat(BKP_VMAIN);
    LL_BKP_EnableVmain2Vbat(BKP_VMAIN);
    /* Loop until BAT_CONNECT_READY flag is set */
    while(1)
    {
        retval = LL_BKP_IsReady(BKP_VMAIN);
        if(retval) break;
    }
    /* Enable LSE */

    if(!LL_RTC_IsEnable())//判定RTC是否已经初始化过了
    {
        timestamp=Time2TimeStamp(time);

		/* Enable LSE */
        LL_RTC_Enable32kXtalClk();
		
        /* 关闭所有RTC 计数器*/
        LL_RTC_DisableAllTimer();
        LL_RTC_SetSecondTimerValue(timestamp);
        LL_RTC_SetCycleTimerValue(0);
        LL_RTC_SetTimerPrescaler(32768U);//(1/32768)s
        LL_RTC_SetSecondTimerAlarm(0xffffffff);

//        LL_RTC_EnableFallCompensation();
        LL_RTC_SetCompensationInterval(0);
        LL_RTC_SetCompensationValue(0);
		
        LL_RTC_EnableUtc();
    }
}

/*********************************************************************************************************
** 函数名称:	RTC_SetClock
** 函数功能:
** 输入参数:time	时间戳
** 输出参数:
** 返回值:
** 备注:
*********************************************************************************************************/
void RTC_SetClock(tClock time)
{
    u32 timestamp;
    timestamp = Time2TimeStamp(time);

    LL_RTC_DisableAllTimer();
    LL_RTC_SetSecondTimerValue(timestamp);

    LL_RTC_EnableUtc();
}

/*********************************************************************************************************
** 函数名称:	RTC_GetClock
** 函数功能:
** 输入参数:
** 输出参数:
** 返回值:时间戳
** 备注:
*********************************************************************************************************/
void RTC_GetClock(tClock *time)
{
    TimeStamp2Time(time);
}

/*********************************************************************************************************
** 函数名称:	RTC_StructToData
** 函数功能:	结构体数据转数组
** 输入参数:  	TIME_STAMP *s_time
** 输出参数:  	u8 *d_time
** 返回值:		无
*********************************************************************************************************/
void RTC_StructToData(tClock *s_time,u8 *d_time)
{
    int year = s_time->yy+2000;
    int mon = s_time->mm;
    int day = s_time->dd;
    int hour = s_time->hh;
    int min = s_time->min;
    int sec = s_time->ss;

    //year
    d_time[0] = (year/1000)<<4 | (year/100%10);
    d_time[1] = (year/10%10)<<4 | (year%10);

    //month--sec
    d_time[2] = (mon/10)<<4 | mon%10;
    d_time[3] = (day/10)<<4 | day%10;
    d_time[4] = (hour/10)<<4 | hour%10;
    d_time[5] = (min/10)<<4 | min%10;
    d_time[6] = (sec/10)<<4 | sec%10;
}

/*********************************************************************************************************
** 函数名称:	RTC_StructToData
** 函数功能:	数组转结构体数据
** 输入参数:  	u8 *d_time
** 输出参数:  	TIME_STAMP *s_time
** 返回值:		无
*********************************************************************************************************/
void RTC_DataToStruct(u8 *d_time,tClock *s_time)
{
    s_time->yy = (d_time[0]>>4)*1000 + (d_time[0]&0x0F)*100 + (d_time[1]>>4)*10 + (d_time[1]&0x0F) -2000;
    s_time->mm = (d_time[2]>>4)*10 + (d_time[2]&0x0F);
    s_time->dd = (d_time[3]>>4)*10 + (d_time[3]&0x0F);
    s_time->hh = (d_time[4]>>4)*10 + (d_time[4]&0x0F);
    s_time->min = (d_time[5]>>4)*10 + (d_time[5]&0x0F);
    s_time->ss = (d_time[6]>>4)*10 + (d_time[6]&0x0F);
}


