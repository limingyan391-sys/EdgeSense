/*
 * EdgeSense — 多传感器实时采集与边缘推理节点 (Demo)
 *
 * 本程序在主机平台模拟 STM32 FreeRTOS 的四任务流水线:
 *   SensorTask  →  ProcessTask  →  InferTask  →  CommTask
 *
 * 编译: mkdir build && cd build && cmake .. && cmake --build .
 * 运行: ./build/EdgeSense
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include "ring_buffer.h"
#include "sensor_fusion.h"
#include "sliding_window.h"
#include "infer_engine.h"
#include "cli.h"

/* 系统参数 */
#define RING_BUFFER_CAPACITY    1024
#define INFERENCE_INTERVAL      128     /* 每 128 帧推理一次 */
#define DEMO_DURATION_SEC       15      /* demo 运行秒数 */
#define FRAME_INTERVAL_US       152     /* 6.6 kHz 对应 ~152 μs/帧 */

/* 全局模块实例 (模拟 FreeRTOS 全局对象) */
static sensor_frame_t   rb_pool[RING_BUFFER_CAPACITY];
static ring_buffer_t    rb;
static sensor_fusion_t  sf;
static sliding_window_t sw;
static infer_engine_t   ie;
static cli_t            cli;

/* 模拟任务运行时间统计 */
static struct {
    unsigned long sensor_ticks;
    unsigned long process_ticks;
    unsigned long infer_ticks;
    unsigned long comm_ticks;
    unsigned long sensor_ns;
    unsigned long process_ns;
    unsigned long infer_ns;
    unsigned long comm_ns;
} perf;

static unsigned long ns_now(void)
{
    LARGE_INTEGER freq, cnt;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cnt);
    return (unsigned long)(cnt.QuadPart * 1000000000ULL / freq.QuadPart);
}

/* SensorTask: 模拟 1 kHz 定时器中断触发 */
static void task_sensor(void)
{
    unsigned long t0 = ns_now();

    sensor_frame_t frame;
    sensor_fusion_gen_frame(&sf, &frame);
    int ok = ring_buffer_push(&rb, &frame);
    if (!ok) {
        /* 缓冲区满 — 已覆盖旧数据 */
    }

    perf.sensor_ns += ns_now() - t0;
    perf.sensor_ticks++;
}

/* ProcessTask: 从缓冲区读取帧, 填充滑动窗口 */
static int task_process(void)
{
    unsigned long t0 = ns_now();

    size_t batch = 32; /* 每次批量处理 32 帧 */
    sensor_frame_t frames[32];
    size_t n = ring_buffer_pop_batch(&rb, frames, batch);

    for (size_t i = 0; i < n; i++) {
        sliding_window_feed(&sw, &frames[i]);
    }

    perf.process_ns += ns_now() - t0;
    perf.process_ticks++;
    return sliding_window_is_ready(&sw);
}

/* InferTask: 当窗口就绪时运行推理 */
static void task_infer(void)
{
    unsigned long t0 = ns_now();

    window_t w = sliding_window_build(&sw);
    infer_result_t result = infer_engine_run(&ie, &w);

    /* 模拟 CommTask 输出 */
    if (result.label >= 0) {
        printf("[INFER] ts=%lu  label=%s  conf=%.2f%%\n",
               w.start_ts,
               CLASS_LABELS[result.label],
               (double)(result.confidence * 100.0f));
    } else {
        printf("[INFER] ts=%lu  label=unknown  conf=%.2f%% (below threshold)\n",
               w.start_ts,
               (double)(result.confidence * 100.0f));
    }

    perf.infer_ns += ns_now() - t0;
    perf.infer_ticks++;
}

/*
 * CommTask: 检查键盘输入 (模拟串口 CLI)
 * 在 Windows 上使用 _kbhit / _getch 实现非阻塞输入
 */
static void task_comm(void)
{
    unsigned long t0 = ns_now();

    if (_kbhit()) {
        char c = (char)_getch();
        cli_feed_char(&cli, c, &ie);
    }

    perf.comm_ns += ns_now() - t0;
    perf.comm_ticks++;
}

/* 打印性能统计 */
static void print_perf_stats(void)
{
    printf("\n=== Performance Stats ===\n");
    printf("SensorTask:  calls=%lu  avg_ns=%lu\n",
           perf.sensor_ticks,
           perf.sensor_ticks ? perf.sensor_ns / perf.sensor_ticks : 0);
    printf("ProcessTask: calls=%lu  avg_ns=%lu\n",
           perf.process_ticks,
           perf.process_ticks ? perf.process_ns / perf.process_ticks : 0);
    printf("InferTask:   calls=%lu  avg_ns=%lu\n",
           perf.infer_ticks,
           perf.infer_ticks ? perf.infer_ns / perf.infer_ticks : 0);
    printf("CommTask:    calls=%lu  avg_ns=%lu\n",
           perf.comm_ticks,
           perf.comm_ticks ? perf.comm_ns / perf.comm_ticks : 0);
    printf("Ring buffer usage: %.1f%%\n",
           (double)(ring_buffer_usage(&rb) * 100.0f));
    sensor_fusion_print_stats(&sf);
    infer_engine_print_stats(&ie);
    printf("=========================\n");
}

int main(void)
{
    printf("=== EdgeSense Demo ===\n");
    printf("Simulating STM32H743 + FreeRTOS multi-sensor edge inference node\n");
    printf("System clock: ~6.6 kHz sensor rate, %d second demo\n\n", DEMO_DURATION_SEC);

    /* 初始化所有模块 */
    ring_buffer_init(&rb, rb_pool, RING_BUFFER_CAPACITY);
    sensor_fusion_init(&sf);
    sliding_window_init(&sw);
    infer_engine_init(&ie);
    cli_init(&cli);
    memset(&perf, 0, sizeof(perf));

    printf("Demo running... Press 'h' + Enter for CLI, 'q' + Enter to quit.\n\n");

    /* 模拟主循环 (代替 FreeRTOS 调度器) */
    DWORD start_ms = GetTickCount();
    int frame_count = 0;
    int infer_count = 0;

    while (1) {
        DWORD elapsed_ms = GetTickCount() - start_ms;
        if (elapsed_ms >= DEMO_DURATION_SEC * 1000) break;

        /* --- SensorTask: 每次循环产生一帧 (6.6 kHz) --- */
        task_sensor();
        frame_count++;

        /* --- ProcessTask: 批量消费 --- */
        int window_ready = task_process();

        /* --- InferTask: 窗口就绪时推理 --- */
        if (window_ready) {
            task_infer();
            infer_count++;

            /* 每 3 次推理打印一次缓冲区状态 */
            if (infer_count % 3 == 0) {
                ring_buffer_print_status(&rb);
            }
        }

        /* --- CommTask: 检查键盘 --- */
        task_comm();

        /* 模拟 6.6 kHz 帧间隔 (~152 μs) */
        /* 在主机上我们缩小模拟速度, 以 ~10 kHz 运行, 便于观察 */
        Sleep(1);  /* 1 ms 近似模拟, 实际嵌入式中是忙等待 */
    }

    printf("\n=== Demo Complete ===\n");
    printf("Total frames generated: %d\n", frame_count);
    printf("Total inferences:       %d\n", infer_count);
    print_perf_stats();

    return 0;
}
