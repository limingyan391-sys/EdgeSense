#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* 单帧传感器数据 */
typedef struct {
    int16_t accel[3];        /* 加速度计 X,Y,Z */
    int16_t gyro[3];         /* 陀螺仪 X,Y,Z  */
    float   pressure;        /* 气压计 (hPa)   */
    int16_t audio;           /* 音频 PCM 样本   */
    uint64_t timestamp_us;   /* 硬件时间戳 (μs) */
} sensor_frame_t;

/* 环形缓冲区 (无锁, 单生产者-单消费者) */
typedef struct {
    sensor_frame_t *buffer;
    size_t          capacity;
    size_t          head;    /* 生产者写入位置 */
    size_t          tail;    /* 消费者读取位置 */
    size_t          count;   /* 当前元素个数   */
} ring_buffer_t;

/* 初始化缓冲区 */
void ring_buffer_init(ring_buffer_t *rb, sensor_frame_t *buf, size_t capacity);

/* 生产者写入一帧 (返回 false 表示覆盖了旧数据) */
bool ring_buffer_push(ring_buffer_t *rb, const sensor_frame_t *frame);

/* 消费者读取一帧 (返回 false 表示缓冲区为空) */
bool ring_buffer_pop(ring_buffer_t *rb, sensor_frame_t *out);

/* 批量读取 (读取 n 帧, 返回实际读取的帧数) */
size_t ring_buffer_pop_batch(ring_buffer_t *rb, sensor_frame_t *out, size_t n);

/* 当前使用量 (0 ~ capacity) */
size_t ring_buffer_count(const ring_buffer_t *rb);

/* 使用率 (0.0 ~ 1.0) */
float ring_buffer_usage(const ring_buffer_t *rb);

/* 清空 */
void ring_buffer_clear(ring_buffer_t *rb);

/* 打印状态 */
void ring_buffer_print_status(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
