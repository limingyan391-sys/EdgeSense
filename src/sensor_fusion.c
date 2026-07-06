#include "sensor_fusion.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * 仿真传感器数据:
 * - IMU (6.6 kHz):   正弦波 + 噪声模拟步态加速度
 * - 气压计 (200 Hz): 缓慢变化模拟高度漂移
 * - 音频 (16 kHz):   简单白噪声
 *
 * 每调用一次 gen_frame 产生一帧 6.6 kHz 的 IMU 数据,
 * 气压计按比例降采样, 音频按比例升采样后混入。
 */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void sensor_fusion_init(sensor_fusion_t *sf)
{
    sf->sim_imu_count    = 0;
    sf->sim_baro_count   = 0;
    sf->sim_audio_count  = 0;
    sf->sim_frame_count  = 0;
    sf->last_baro_ts     = 0;
    sf->last_baro_pressure = 1013.25f; /* 标准大气压 hPa */
    sf->baro_slope       = 0.0f;
}

/*
 * 仿真步态信号:
 *   行走时 accel Z 轴 ~ ±2g 正弦变化 + 噪声
 *   静止时   accel Z 轴 ~ 1g (重力)
 */
static double gait_walk_signal(uint64_t t)
{
    /* 步频 ~1.8 Hz, 混入二次谐波使波形更真实 */
    double base = sin(2.0 * M_PI * 1.8 * t / 1000000.0);
    double harm = 0.3 * sin(2.0 * M_PI * 3.6 * t / 1000000.0);
    double noise = ((double)rand() / RAND_MAX - 0.5) * 0.4;
    return 1.0 + base + harm + noise; /* 偏移 1g */
}

void sensor_fusion_gen_frame(sensor_fusion_t *sf, sensor_frame_t *out)
{
    uint64_t ts = sf->sim_frame_count * (1000000 / SENSOR_RATE_IMU_HZ);

    /* --- IMU --- */
    double g = gait_walk_signal(ts);
    out->accel[0] = (int16_t)(g * 2000);      /* 缩放为 int16 */
    out->accel[1] = (int16_t)((double)rand() / RAND_MAX * 200 - 100);
    out->accel[2] = (int16_t)(g * 2000);
    out->gyro[0]  = (int16_t)((double)rand() / RAND_MAX * 200 - 100);
    out->gyro[1]  = (int16_t)((double)rand() / RAND_MAX * 200 - 100);
    out->gyro[2]  = (int16_t)((double)rand() / RAND_MAX * 200 - 100);
    sf->sim_imu_count++;

    /* --- 气压计 (200 Hz) —— 仅每 33 帧产生一次新值 --- */
    if (sf->sim_baro_count == 0 ||
        (sf->sim_frame_count % (SENSOR_RATE_IMU_HZ / SENSOR_RATE_BARO_HZ) == 0)) {
        sf->last_baro_pressure = 1013.25f + sin(2.0 * M_PI * ts / 5000000.0) * 2.0f;
        sf->last_baro_ts       = ts;
        sf->baro_slope         = 0.0f;  /* 新值, 无插值 */
        sf->sim_baro_count++;
    }
    out->pressure = sf->last_baro_pressure;

    /* --- 音频 (16 kHz) —— 每帧的音频样本来自过采样模拟 --- */
    sf->sim_audio_count++;
    out->audio = (int16_t)((double)rand() / RAND_MAX * 400 - 200);

    out->timestamp_us = ts;
    sf->sim_frame_count++;
}

void sensor_fusion_print_stats(const sensor_fusion_t *sf)
{
    printf("[SENSOR] imu=%lu  baro=%lu  audio=%lu  total=%lu\n",
           sf->sim_imu_count, sf->sim_baro_count,
           sf->sim_audio_count, sf->sim_frame_count);
}
