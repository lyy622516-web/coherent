#include "main.h"
#include <stdlib.h>

//D2 | D3 | D4 | D5 | D6
//1    2     4    8    16
const uint16_t attValArryA[] = {0, D2, D3, D2 | D3, D4, D2 | D4, D3 | D4, 
	D2 | D3 | D4, D5, D2 | D5, D3 | D5, D2 | D3 | D5, D4 | D5, D2 | D4 | D5, D3 | D4 | D5, 
	D2 | D3 | D4 | D5, D6, D2 | D6, D3 | D6, D2 | D3 | D6, D4 | D6, D2 | D4 | D6, D3 | D4 | D6, 
	D2 | D3 | D4 | D6, D5 | D6, D2 | D5 | D6, D3 | D5 | D6, D2 | D3 | D5 | D6, D4 | D5 | D6, 
D2 | D4 | D5 | D6, D3 | D4 | D5 | D6, D2 | D3 | D4 | D5 | D6, D3 | D4 | D2 | D5 | D6};
//D0 D1
const uint16_t attValArryB[] = {0, 0 , 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 , 0 , 0 , D1 | D0};
void vSetAttenuation(const uint8_t attrSeq, const uint8_t attenuation){
    // 重置所有衰减控制引脚（D0~D6）为低电平，初始化状态
		gpio_bit_reset(GPIOA,D2 | D3 | D4 | D5 | D6);
		gpio_bit_reset(GPIOB,D0 | D1);
    // 重置所有锁存使能引脚（LE1~LE3）为低电平，禁止数据锁存
    gpio_bit_reset(GPIOA, LE1);
    gpio_bit_reset(GPIOB, LE2);

    // 根据传入的衰减值（attenuation）设置对应的控制引脚组合
    // attValArry[]数组存储了每个衰减等级对应的引脚状态组合
    gpio_bit_set(GPIOA, attValArryA[attenuation]);
		gpio_bit_set(GPIOB, attValArryB[attenuation]);

    // 根据衰减器序号（attrSeq）选择对应的锁存使能引脚
    switch (attrSeq)
    {
    case 1:
        gpio_bit_set(GPIOA, LE1);  // 选择衰减器1，触发数据锁存
        break;
    case 2:
        gpio_bit_set(GPIOB, LE2);  // 选择衰减器2，触发数据锁存
        break;
    default:
        break;  // 默认不做任何操作（无效的衰减器序号）
    }
    
    // 延时200微秒（根据硬件时序要求，确保锁存信号有效）
    delay_us(500U);
    
    // 再次将所有锁存使能引脚置低，结束当前操作周期
    gpio_bit_reset(GPIOA, LE1);
    gpio_bit_reset(GPIOB, LE2);
}



// 冒泡排序优化版（带提前终止）
void bubbleSort(uint16_t arr[], uint8_t n) {
    uint16_t i, j, temp;
    uint8_t swapped;  // 优化标志位
    for (i = 0; i < n-1; i++) {
        swapped = 0;
        for (j = 0; j < n-i-1; j++) {
            if (arr[j] > arr[j+1]) {
                // 元素交换
                temp = arr[j];
                arr[j] = arr[j+1];
                arr[j+1] = temp;
                swapped = 1;
            }
        }
    }
}

uint16_t sorted_arr[7]={0};  // 静态临时数组
// 计算中间值的函数
uint16_t find_median(uint16_t original_arr[], uint8_t length) {
    // 静态工作区声明（需确保足够大）
    static uint8_t max_static_size = 10;

    
    // 复制原始数组到静态工作区
    for (uint8_t i = 0; i < length; i++) {
        sorted_arr[i] = original_arr[i];
    }
    
    // 执行排序
    bubbleSort(sorted_arr, length);
    
    // 计算中位数
    return sorted_arr[length/2];

}

void array_prepend_shift(uint16_t arr[], uint16_t new_value, uint16_t arr_size) {
    
    // 从尾部开始循环右移元素
    for (int16_t i = arr_size - 1; i > 0; i--) {
        arr[i] = arr[i - 1];
    } 
    // 插入新值到头部
    arr[0] = new_value;
    
}
