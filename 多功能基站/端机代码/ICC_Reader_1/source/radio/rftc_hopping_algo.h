/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of FMSH.  Reproduction or           *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                       *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                          *
 *                                                                           *
 *****************************************************************************
**/
#ifndef __RFTC_HOPPING_ALGO_H__
#define __RFTC_HOPPING_ALGO_H__

#include <mac.h>
#include <rftc_chanctl.h>
#include <hostregion.h>

/* 跳频算法相关常量 */
#define HOPPING_ALGO_MAX_CHANNELS     20  /* China920固定20个频道 */
#define HOPPING_ALGO_DEFAULT_DELTA_F   1.25f  /* China920相位逃离基准步进 */

/* 信道质量跟踪结构 */
typedef struct {
    unsigned int channel_index;
    unsigned int success_count;
    unsigned int fail_count;
    float avg_rssi;
    unsigned int last_update_time;
    unsigned char enabled;  /* 通道是否启用 */
} ChannelQuality_t;

/* 跳频算法参数 */
typedef struct {
    float hopping_interval;           /* 跳频间隔 (MHz) */
    float rssi_threshold;             /* RSSI阈值 */
    unsigned char lbt_enabled;         /* 是否启用LBT */
    unsigned char quality_aware;       /* 是否启用质量感知 */
} HoppingAlgoParams_t;

/* 跳频历史记录 */
typedef struct {
    float rssi_history[8];
    unsigned char history_index;
    unsigned char history_count;
} HoppingHistory_t;

/**
 * @brief 初始化跳频算法（兼容版本）
 * @param region 频段区域 (0=FCC, 1=ETSI, 2=China840, 3=China920)
 */
void hopping_algo_init(unsigned int region);

/**
 * @brief 初始化跳频算法（扩展版本）
 * @param region 频段区域
 * @param macops MAC操作结构体指针
 */
void hopping_algo_init_ex(unsigned int region, struct macops* macops);

/**
 * @brief 自适应跳频主函数 - 在协议调度中调用此函数
 * @param themacops MAC操作结构
 * @param pNextChan 输出：下一个频道索引
 * @return int 0成功, -1失败
 */
int adaptive_hop_frequency(struct macops* themacops, unsigned int* pNextChan);

/* 获取China920当前锁定信道；SURVEY或尚未锁定时返回-1。 */
int get_afh_locked_channel(unsigned int *channel);

/* 丢弃跨命令尚未结算的驻留样本，不清除锁定状态。 */
int get_afh_resume_channel(unsigned int *channel);
int is_china920_afh_enabled(void);
void preserve_afh_pending_dwell(unsigned int channel,
                                unsigned int elapsed_ms,
                                unsigned int normal_dwell_ms);

/* SURVEY使用400ms短驻留，LOCKED/PROBE保持正常周期。 */
unsigned int get_afh_dwell_limit_ms(unsigned int normal_dwell_ms);

/**
 * @brief 根据功率自检测自适应跳频算法计算下一个跳频点
 * @param current_freq 当前工作频率 (MHz)
 * @param hopping_interval 跳频间隔 (MHz)
 * @return float 下一个目标工作频率
 */
float calculate_adaptive_hop_frequency(float current_freq, float hopping_interval);

/**
 * @brief 更新信道质量统计 - 在标签读取成功后调用
 * @param chan_idx 频道索引
 * @param success 是否成功
 * @param rssi RSSI值
 */
void update_channel_quality(unsigned int chan_idx,
                            int success,
                            float rssi,
                            const unsigned char *tag_data,
                            unsigned int tag_bits,
                            unsigned int phase,
                            int phase_valid);

/**
 * @brief 获取信道质量
 * @param chan_idx 频道索引
 * @return ChannelQuality_t* 信道质量结构指针
 */
ChannelQuality_t* get_channel_quality(unsigned int chan_idx);

/**
 * @brief 根据RSSI历史计算跳频间隔
 * @return float 计算得出的跳频间隔 (MHz)
 */
float calculate_hopping_interval_from_history(void);

/**
 * @brief 重置信道质量统计
 */
void reset_channel_quality_stats(void);

/**
 * @brief 设置跳频算法参数
 * @param params 算法参数
 */
void set_hopping_algo_params(HoppingAlgoParams_t* params);

/**
 * @brief 获取跳频算法参数
 * @return HoppingAlgoParams_t* 算法参数指针
 */
HoppingAlgoParams_t* get_hopping_algo_params(void);

/**
 * @brief 获取频道对应的频率
 * @param chan_idx 频道索引
 * @return float 频率值 (MHz)
 */
float get_channel_frequency_by_idx(unsigned int chan_idx);

/**
 * @brief 获取当前工作频率
 * @param themacops MAC操作结构
 * @return float 当前频率 (MHz)
 */
float get_current_frequency(struct macops* themacops);

/**
 * @brief 获取当前频道索引
 * @param themacops MAC操作结构
 * @return unsigned int 当前频道索引
 */
unsigned int get_current_channel_index(struct macops* themacops);

/**
 * @brief 手动跳到指定频道
 * @param themacops MAC操作结构
 * @param chan_idx 目标频道索引
 * @return int 0成功, -1失败
 */
int hop_to_channel(struct macops* themacops, unsigned int chan_idx);

#endif /* __RFTC_HOPPING_ALGO_H__ */
