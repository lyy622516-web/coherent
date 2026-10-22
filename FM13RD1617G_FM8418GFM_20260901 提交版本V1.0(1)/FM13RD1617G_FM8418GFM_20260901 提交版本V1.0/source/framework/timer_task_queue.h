#ifndef TIMER_TASK_QUEUE
#define TIMER_TASK_QUEUE

#include "platform_interface.h"

#define CPU_ENABLE_INT_REG_NUMBER  2

#define MAX_TASK_NUM	16 // 任务数量
#define MAX_MSG_NUM		64 // 消息数量

/* 定时任务间隔 */
#define TASK_TIMER_START	0
#define TASK_TIMER_10MS		1
#define TASK_TIMER_20MS		2
#define TASK_TIMER_30MS		3
#define TASK_TIMER_40MS		4
#define TASK_TIMER_50MS		5
#define TASK_TIMER_100MS	10
#define TASK_TIMER_500MS	50
#define TASK_TIMER_1S		100

#define TASK_TYPE_MAIN		0 // 主函数内运行
#define TASK_TYPE_INT		1 // 定时器中断内运行

#define MSG_TYPE_TASK				1 // 定时任务消息
#define MSG_TYPE_ASYNC_SELFDEF		2 // 自定义消息类型


void timer_task_tick(void); // 10ms定时器中断内运行

/*
 * 功能：	添加定时任务
 * 参数：	func - void (*)(void)类型函数，定时任务在时间耗尽后执行此函数
 *			timer_cnt - 定时长度 = timer_cnt * 定时基数，定时基数由运行调度函数的定时器决定，一般使用10ms
 *			type - 任务类型
 *				TASK_TYPE_MAIN - 在主函数中运行
 *				TASK_TYPE_INT - 在定时器中断内执行
 */
int timer_task_add(void (*func)(void), uint32_t timer_cnt, uint32_t type);

/*
 * 功能：	添加定时任务，如果任务队列中已存在，则不添加
 * 参数：	func - void (*)(void)类型函数，定时任务在时间耗尽后执行此函数
 *			timer_cnt - 定时长度 = timer_cnt * 定时基数，定时基数由运行调度函数的定时器决定，一般使用10ms
 *			type - 任务类型
 *				TASK_TYPE_MAIN - 在主函数中运行
 *				TASK_TYPE_INT - 在定时器中断内执行
 */
int unique_timer_task_add(void (*func)(void), uint32_t timer_cnt, uint32_t type);

/*
 * 功能：	发送消息
 * 参数：	type - 消息类型，MSG_TYPE_TASK - 定时任务消息，其他消息值编程自定义
 *			value - 消息附加值
 */
int msg_add(uint32_t type, uint32_t value);

/*
 * 功能：	获取消息
 * 参数：	type - 消息类型
 *  		value - 消息附加值
 */
int msg_get(uint32_t *type, uint32_t *value);

#endif
