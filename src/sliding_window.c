#include "sliding_window.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

void sliding_window_init(sliding_window_t *sw)
{
    sw->count        = 0;
    sw->last_wake_ts = 0;
    sw->ready        = 0;
}

void sliding_window_feed(sliding_window_t *sw, const sensor_frame_t *frame)
{
    if (sw->ready) return; /* 等待消费 */

    sw->raw_frames[sw->count++] = *frame;

    if (sw->count >= WINDOW_SIZE) {
        sw->ready = 1;
    }
}

int sliding_window_is_ready(const sliding_window_t *sw)
{
    return sw->ready;
}

/*
 * 构建标准化窗口:
 *   - accel: 归一化到 [-1, 1] (除以 2048, ±16g 范围)
 *   - gyro:  归一化到 [-1, 1]
 *   - pressure: 减去基准值 1013.25, 归一化到 [-1, 1]
 *   - audio: 归一化到 [-1, 1] (除以 32768)
 */
window_t sliding_window_build(sliding_window_t *sw)
{
    window_t w = {0};
    if (sw->count == 0) return w;

    w.start_ts = sw->raw_frames[0].timestamp_us;

    for (size_t i = 0; i < sw->count && i < WINDOW_SIZE; i++) {
        w.data[i][0] = (float)sw->raw_frames[i].accel[0] / 2048.0f;
        w.data[i][1] = (float)sw->raw_frames[i].accel[1] / 2048.0f;
        w.data[i][2] = (float)sw->raw_frames[i].accel[2] / 2048.0f;
        w.data[i][3] = (float)sw->raw_frames[i].gyro[0]  / 2048.0f;
        w.data[i][4] = (float)sw->raw_frames[i].gyro[1]  / 2048.0f;
        w.data[i][5] = (float)sw->raw_frames[i].gyro[2]  / 2048.0f;
        w.data[i][6] = (sw->raw_frames[i].pressure - 1013.25f) / 10.0f;
        w.data[i][7] = (float)sw->raw_frames[i].audio / 32768.0f;
        w.data[i][8] = (float)sw->raw_frames[i].audio / 32768.0f; /* 第二通道 */
    }

    /* 重置窗口 */
    sw->count = 0;
    sw->ready = 0;

    return w;
}

void window_print(const window_t *w, int frame_idx)
{
    if (frame_idx < 0 || frame_idx >= WINDOW_SIZE) return;
    printf("[WINDOW frame %3d] ", frame_idx);
    for (int c = 0; c < NUM_CHANNELS; c++) {
        printf("%+.4f ", w->data[frame_idx][c]);
    }
    printf("\n");
}

void window_print_stats(const window_t *w)
{
    float mean[NUM_CHANNELS] = {0};
    float sq[NUM_CHANNELS]   = {0};

    for (int i = 0; i < WINDOW_SIZE; i++) {
        for (int c = 0; c < NUM_CHANNELS; c++) {
            mean[c] += w->data[i][c];
            sq[c]   += w->data[i][c] * w->data[i][c];
        }
    }
    printf("[WINDOW STATS] ");
    for (int c = 0; c < NUM_CHANNELS; c++) {
        mean[c] /= WINDOW_SIZE;
        float variance = sq[c] / WINDOW_SIZE - mean[c] * mean[c];
        printf("ch%d:mean=%.3f,var=%.3f  ", c, (double)mean[c], (double)variance);
    }
    printf("| start_ts=%lu\n", w->start_ts);
}
