
#ifndef __SYS_H
#define __SYS_H

#include "fm15f3xx.h"

//#define AT_VOICEDATA_SECTION_INIT(var) __attribute__((section("Voicedata.init"))) var



//以下为汇编函数
void WFI_SET(void);		//执行WFI指令
void INTX_DISABLE(void);//关闭所有中断
void INTX_ENABLE(void);	//开启所有中断
void MSR_MSP(uint32_t addr);	//设置堆栈地址

void STOP_WKUP_CFG(void);
void EnterLowpowerMode(void);

void IWDG_Configuration(void);
void IWDG_FeedDog(void);		

#endif




