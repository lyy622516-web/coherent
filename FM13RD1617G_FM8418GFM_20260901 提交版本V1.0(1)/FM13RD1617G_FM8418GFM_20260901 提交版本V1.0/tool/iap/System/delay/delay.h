/**
************************************* Copyright ****************************** 
* (C) Copyright 2019,TuYW,FMSH,China.
* All Rights Reserved                            
* By(Shanghai Fudan MicroeleCardTyperonics Group Company Limited)
* https://www.fmsh.com
*    
* FileName   : delay.h   
* Version    : v1.0		
* Author     : TuYW	
* Date       : 2019-11-20         
* Description:    
*******************************************************************************/


#ifndef __DELAY_H_
#define __DELAY_H_

#include "function.h"


void DelayInit(u32 SYSCLK);
void DelayMs(u16 nms);
void DelayUs(u32 nus);

#endif





























