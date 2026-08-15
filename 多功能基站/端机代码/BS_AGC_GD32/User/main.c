#include "main.h"

#define MINSAMPVAL 91	//ADC采样最小值
#define MAXSAMPVAL 1120	//ADC采样最大值

#define RXPWR_10dBm -6 //接收功率-10dBm的实际功率

#define IS_BS 0 //模式切换（是否为基站）


volatile static signed int attenuation1 = 5, attenuation2 = 10;  // 三个衰减器的当前衰减值（静态变量保持状态），初始值分别为15、15
float IL = 0;  // 插入损耗变量
uint8_t count = 0;  // 循环计数器，用于限制调整次数
volatile double dRevPow;  // 接收功率计算结果（volatile防止优化）
volatile double rfin;  // 输入射频功率计算结果（volatile防止优化）
uint8_t G_all=82,G_Ten,G_Unit,G_IL;// 增益相关变量，G_all为总增益初始值82

int main(void)
{
		uint16_t usTmpSampVal = 0;
		uint16_t tem_arr[7] = {0};
	  /* configure systick */	
		systick_config();
		GPIO_Init();
	  /* system clocks configuration */
    rcu_config();
    /* ADC configuration */
    adc_config();
		delay_ms(100U);
	  vSetAttenuation(2,12); // txpower:330 att12 BS:8
		delay_ms(1U);
		vSetAttenuation(1,30); //
		//初始化ADC数组
		for(uint8_t i = 0 ; i < BSP_ADC_NUM ; i++){
			array_prepend_shift(tem_arr,Get_ADC_Value(BSP_ADC_CHANNEL),BSP_ADC_NUM);
			delay_us(50);
		}
	while(1)
	{
		if(IS_BS){
		delay_ms(1000);  // 延时2000毫秒（等待外设稳定或满足时序要求）
		//ADC采样并入队
		for(uint8_t i = 0 ; i < BSP_ADC_NUM ; i++){
			array_prepend_shift(tem_arr,Get_ADC_Value(BSP_ADC_CHANNEL),BSP_ADC_NUM);
			delay_us(10);
		}
		//ADC中值滤波
		usTmpSampVal = find_median(tem_arr,BSP_ADC_NUM);

		// 循环调整衰减器，使采样值在有效范围内[MINSAMPVAL, MAXSAMPVAL]
		while(usTmpSampVal < MINSAMPVAL || usTmpSampVal > MAXSAMPVAL){
		if(usTmpSampVal > MAXSAMPVAL){  // 采样值超过上限，需要增大衰减（降低输入信号）
			attenuation1++;  // 增加衰减器2的衰减值
			if(attenuation1 > 32) attenuation1 = 32;
			vSetAttenuation(1,attenuation1);  // 应用衰减器1的新衰减值						
		}
		else if(usTmpSampVal < MINSAMPVAL){  // 采样值低于下限，需要减小衰减（增强输入信号）
			attenuation1--;  // 减小衰减器2的衰减值
			if(attenuation1 < 0) attenuation1 = 0;  // 限制衰减器2的最小衰减值为0
			vSetAttenuation(1,attenuation1);  // 应用衰减器1的新衰减值						
		}
		// 再次从队列接收采样值，更新usTmpSampVal
		//ADC采样并入队
		for(uint8_t i = 0 ; i < BSP_ADC_NUM ; i++){
			array_prepend_shift(tem_arr,Get_ADC_Value(BSP_ADC_CHANNEL),BSP_ADC_NUM);
			delay_us(10);
		}
		//ADC中值滤波
		usTmpSampVal = find_median(tem_arr,BSP_ADC_NUM);
		if(count++ == 10){ // 最多尝试5次调整，防止无限循环（超时保护）
			count = 0;  // 重置计数器
			break;  // 退出调整循环
		}					
		} 

		// 计算接收功率（dRevPow）
		dRevPow = 0.04 * usTmpSampVal - 40; 

		// 根据接收功率与目标功率（RXPWR_10dBm）的偏差，动态调整衰减器2和3
		if(dRevPow < RXPWR_10dBm){  // 实际功率低于目标功率，需要减小衰减
			attenuation1 = attenuation1 - (RXPWR_10dBm - dRevPow);
			if(attenuation1 <= 0) attenuation1 = 0;
			vSetAttenuation(1,attenuation1);  // 应用衰减器2的新值
			}
		else{
			attenuation1 = attenuation1 - (RXPWR_10dBm - dRevPow );
			if(attenuation1 >= 30) attenuation1 = 30;  // 限制衰减器3的最小值为0
			vSetAttenuation(1,attenuation1);  // 应用衰减器3的新值
			}
		}
	}
}


void GPIO_Init()
{
		rcu_periph_clock_enable(RCU_GPIOA);
		rcu_periph_clock_enable(RCU_GPIOB);
		gpio_mode_set(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, D2 | D3 | D4 | D5 | D6 | LE1);
		gpio_mode_set(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, D0 | D1 | LE2);
		gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, D2 | D3 | D4 | D5 | D6 | LE1);
		gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, D0 | D1 | LE2);	
}

void rcu_config(void)
{
    /* enable ADC clock */
    rcu_periph_clock_enable(RCU_ADC);
    /* config ADC clock */
		rcu_adc_clock_config(RCU_ADCCK_APB2_DIV4);//ADC时钟为72MHz的4分频
		gpio_mode_set(BSP_ADC_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, BSP_ADC_GPIO_PIN); 
}

/*!
    \brief      configure the ADC peripheral
    \param[in]  none
    \param[out] none
    \retval     none
*/
void adc_config(void)
{
     //使能扫描模式
        adc_special_function_config(ADC_SCAN_MODE, ENABLE);
        
        //****** 设置为 ADC常规信道组，软件触发模式。
        adc_external_trigger_source_config(ADC_REGULAR_CHANNEL, ADC_EXTTRIG_REGULAR_NONE);
        
        //****** 常规通道配置。通道1 采样周期为55.5
        adc_regular_channel_config(0U, BSP_ADC_CHANNEL, ADC_SAMPLETIME_55POINT5);
        
        //数据右对齐     
        adc_data_alignment_config(ADC_DATAALIGN_RIGHT);
        
        //ADC设置为12位分辨率               
        adc_resolution_config(ADC_RESOLUTION_12B);
        
        //ADC设置为规则组  一共使用 1 个通道
        adc_channel_length_config(ADC_REGULAR_CHANNEL, 1);
        
        
        //ADC常规通道组
        adc_external_trigger_config(ADC_REGULAR_CHANNEL,ENABLE);
        //使能软件触发
        adc_software_trigger_enable(ADC_REGULAR_CHANNEL);
        
        //ADC使能
        adc_enable();
        delay_1ms(1U);
        
        //开启ADC自校准
        adc_calibration_enable();
}

unsigned int Get_ADC_Value(uint8_t  ADC_CHANNEL_x)
{
    unsigned int adc_value = 0;
        
    //设置采集通道
    adc_regular_channel_config(0, ADC_CHANNEL_x, ADC_SAMPLETIME_13POINT5);
    //开始软件转换
    adc_software_trigger_enable(ADC_REGULAR_CHANNEL);

    //等待 ADC 采样完成 
    while ( adc_flag_get(ADC_FLAG_EOC) == RESET ) 
    {
                
    }
    //读取采样值
    adc_value = adc_regular_data_read();
    //返回采样值
    return adc_value;
}
