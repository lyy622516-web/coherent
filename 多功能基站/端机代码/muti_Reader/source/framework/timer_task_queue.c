#include "stdio.h"
#include "fm15f3xx.h"
#include "timer_task_queue.h"

struct timer_task {
	uint8_t is_valid;
	uint32_t timer_count;
	uint32_t function;
	uint32_t task_type;
};

struct message {
	uint32_t msg_type;
	uint32_t msg_value;
};

static struct timer_task task_list[MAX_TASK_NUM] = {0};
static uint32_t task_num = 0;

/*
 * 功能：	添加定时任务，如果任务队列中已存在，则不添加
 * 参数：	func - void (*)(void)类型函数，定时任务在时间耗尽后执行此函数
 *			timer_cnt - 定时长度 = timer_cnt * 定时基数，定时基数由运行调度函数的定时器决定，一般使用10ms
 *			type - 任务类型
 *				TASK_TYPE_LOOP - 在主函数中运行
 *				TASK_TYPE_INT - 在定时器中断内执行
 */
int unique_timer_task_add(void (*func)(void), uint32_t timer_cnt, uint32_t type)
{
	uint32_t i = 0;
	uint32_t enable_bits[CPU_ENABLE_INT_REG_NUMBER] = {0};
	
	__disable_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	if (task_num >= MAX_TASK_NUM) {
        __restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		return -1;
	}
	
	for (i = 0; i < MAX_TASK_NUM; i++) {
		if (task_list[i].is_valid == 1 && (uint32_t)func == task_list[i].function) {					
            __restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
			return -1;
		}
	}
	
	for (i = 0; i < MAX_TASK_NUM; i++) {
		if (task_list[i].is_valid == 0) {					
			task_list[i].function = (uint32_t)func;
			task_list[i].timer_count = timer_cnt;
			task_list[i].task_type = type;
			task_list[i].is_valid = 1;
			break;
		}
	}
	
	task_num++;	
	
	__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	return 0;
}

/*
 * 功能：	添加定时任务
 * 参数：	func - void (*)(void)类型函数，定时任务在时间耗尽后执行此函数
 *			timer_cnt - 定时长度 = timer_cnt * 定时基数，定时基数由运行调度函数的定时器决定，一般使用10ms
 *			type - 任务类型
 *				TASK_TYPE_LOOP - 在主函数中运行
 *				TASK_TYPE_INT - 在定时器中断内执行
 */
int timer_task_add(void (*func)(void), uint32_t timer_cnt, uint32_t type)
{
	uint32_t i = 0;
	uint32_t enable_bits[CPU_ENABLE_INT_REG_NUMBER] = {0};
	
	__disable_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);

	if (timer_cnt ==  TASK_TIMER_START) {
		msg_add(MSG_TYPE_TASK, (uint32_t)func);
		__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		return 0;
	}

	if (task_num >= MAX_TASK_NUM) {
        __restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		return -1;
	}
	
	for (i = 0; i < MAX_TASK_NUM; i++) {
		if (task_list[i].is_valid == 0) {					
			task_list[i].function = (uint32_t)func;
			task_list[i].timer_count = timer_cnt;
			task_list[i].task_type = type;
			task_list[i].is_valid = 1;
			break;
		}
	}
	
	task_num++;	
	
	__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	return 0;
}

static struct message msg_list[MAX_MSG_NUM] = {0};
static uint32_t msg_num = 0;
static uint32_t msg_list_head = 0;
static uint32_t msg_list_end = 0;

/*
 * 功能：	发送消息
 * 参数：	type - 消息类型，MSG_TYPE_TASK - 定时任务消息，其他消息值编程自定义
 *			value - 消息附加值
 */
int msg_add(uint32_t type, uint32_t value)
{
	uint32_t enable_bits[CPU_ENABLE_INT_REG_NUMBER] = {0};
	
	__disable_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	if (msg_num >= MAX_MSG_NUM) {	
        __restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		return -1;
	}
	
	msg_list[msg_list_end].msg_type = type;
	msg_list[msg_list_end].msg_value = value;
	
	msg_list_end = (msg_list_end + 1) % MAX_MSG_NUM;
	msg_num++;
	
	__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	return 0;
}

/*
 * 功能：	获取消息
 * 参数：	type - 消息类型
 *  		value - 消息附加值
 */
int msg_get(uint32_t *type, uint32_t *value)
{
	uint32_t enable_bits[CPU_ENABLE_INT_REG_NUMBER] = {0};
		
	if (type == NULL || value == NULL)
		return -1;
	
	__disable_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	if (!msg_num) {
        __restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		return -1;
	}
	
	*type = msg_list[msg_list_head].msg_type;
	*value = msg_list[msg_list_head].msg_value;
	
	msg_list_head = (msg_list_head + 1) % MAX_MSG_NUM;
	msg_num--;
	
	__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
	
	return 0;
}

void timer_task_tick(void)
{
	uint32_t enable_bits[CPU_ENABLE_INT_REG_NUMBER] = {0};
	uint32_t i = 0;
	void (*func)(void) = NULL;
	
	__disable_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
		
	if (task_num) {
		for (i = 0; i < MAX_TASK_NUM && task_num != 0; i++) {
			if (task_list[i].is_valid) {		
				if (task_list[i].timer_count) {
					task_list[i].timer_count--;
				} else {
					if (task_list[i].task_type == TASK_TYPE_INT) {
						func = (void (*)(void))task_list[i].function;
						func(); // run in interrupt
					} else {
						msg_add(MSG_TYPE_TASK, task_list[i].function); // run in main
					}
					
					task_list[i].is_valid = 0;
					task_num--;
				}
			}
		}
	}
	
	__restore_interrupt(enable_bits, CPU_ENABLE_INT_REG_NUMBER);
}
