#ifndef SENSOR_FUSION_H
#define SENSOR_FUSION_H

#include "ring_buffer.h"
#include <stdint.h>

/* 多传感器配置 */
#define SENSOR_RATE_IMU_HZ      6600    /* IMU 采样率 */
#define SENSOR_RATE_BARO_HZ     200     /* 气压计采样率 */
#define SENSOR_RATE_AUDIO_HZ    16000   /* 音频采样率 */
#define TIMER_TICK_HZ           1000    /* 系统调度时钟 */

/* 传感器融合上下文 */
typedef struct {
    uint64_t    sim_imu_count;
    uint64_t    sim_baro_count;
    uint64_t    sim_audio_count;
    uint64_t    sim_frame_count;
    uint64_t    last_baro_ts;
    float       last_baro_pressure;
    float       baro_slope;          /* 线性插值斜率 */
} sensor_fusion_t;

/* 初始化融合引擎 */
void sensor_fusion_init(sensor_fusion_t *sf);

/* 仿真产生一帧样本 (模拟 Timer ISR 触发) */
void sensor_fusion_gen_frame(sensor_fusion_t *sf, sensor_frame_t *out);

/* 打印统计数据 */
void sensor_fusion_print_stats(const sensor_fusion_t *sf);

#endif /* SENSOR_FUSION_H */
