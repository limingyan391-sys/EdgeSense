#ifndef SLIDING_WINDOW_H
#define SLIDING_WINDOW_H

#include "ring_buffer.h"
#include <stdint.h>

#define WINDOW_SIZE     128     /* 滑动窗口帧数 */
#define NUM_CHANNELS    9       /* accel[3] + gyro[3] + pressure[1] + audio[2] */

/* 标准化后的窗口数据 (float), 可直接送入推理引擎 */
typedef struct {
    float data[WINDOW_SIZE][NUM_CHANNELS];
    uint64_t start_ts;          /* 窗口起始时间戳 */
} window_t;

/* 滑动窗口构建器 */
typedef struct {
    sensor_frame_t raw_frames[WINDOW_SIZE];
    size_t         count;        /* 已收集帧数 */
    uint64_t       last_wake_ts; /* 上次唤醒时间 */
    int            ready;        /* 窗口准备好了 */
} sliding_window_t;

void   sliding_window_init(sliding_window_t *sw);
void   sliding_window_feed(sliding_window_t *sw, const sensor_frame_t *frame);
int    sliding_window_is_ready(const sliding_window_t *sw);
window_t sliding_window_build(sliding_window_t *sw);

/* 打印单帧通道值 (调试用) */
void window_print(const window_t *w, int frame_idx);

/* 打印窗口统计 (均值 / 方差) */
void window_print_stats(const window_t *w);

#endif /* SLIDING_WINDOW_H */
