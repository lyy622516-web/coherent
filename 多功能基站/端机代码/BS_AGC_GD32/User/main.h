#ifndef MAIN_H
#define MAIN_H

#include "gd32e23x.h"
#include "systick.h"
#include <stdio.h>
#include "gd32e23x_rcu.h"

//衰减器控制引脚定义 
//GPIOB
#define D0						GPIO_PIN_1
#define D1						GPIO_PIN_2
//GPIOA
#define D2						GPIO_PIN_8
#define D3						GPIO_PIN_9
#define D4						GPIO_PIN_10
#define D5						GPIO_PIN_11
#define D6						GPIO_PIN_12

//锁存使能引脚定义
//GPIOA
#define LE1						GPIO_PIN_7
//GPIOB
#define LE2						GPIO_PIN_0

//ADC引脚定义
#define BSP_ADC_GPIO_PORT    GPIOA
#define BSP_ADC_GPIO_PIN     GPIO_PIN_0
#define BSP_ADC_CHANNEL     ADC_CHANNEL_0
#define BSP_ADC_NUM     7

void GPIO_Init();		//引脚初始化
void vSetAttenuation(const uint8_t attrSeq, const uint8_t attenuation);  // 设置衰减器参数，attrSeq为衰减器序号，attenuation为衰减值
void rcu_config(void);
void adc_config(void);	
unsigned int Get_ADC_Value(uint8_t  ADC_CHANNEL_x);
uint16_t find_median(uint16_t original_arr[], uint8_t length);
void array_prepend_shift(uint16_t arr[], uint16_t new_value, uint16_t arr_size);

#endif /* MAIN_H */
