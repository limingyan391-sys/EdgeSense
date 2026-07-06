#include "infer_engine.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

const char *CLASS_LABELS[NUM_CLASSES] = {
    "walking", "running", "stairs_up",
    "stairs_down", "standing", "cycling"
};

void infer_engine_init(infer_engine_t *ie)
{
    ie->model_id       = 0;
    ie->threshold      = 0.6f;
    ie->total_inferences  = 0;
    ie->high_conf_count   = 0;
    /* 用固定种子初始化虚拟权重 (模拟预训练模型) */
    srand(42);
    for (int i = 0; i < 128; i++) {
        ie->weights[i] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
    }
}

/*
 * 简化版推理算法:
 *   1. 对 WINDOW_SIZE × NUM_CHANNELS 做全局平均池化 → 9 维特征
 *   2. 通过虚拟全连接层 (加权和) 映射到 6 类分数
 *   3. Softmax 求置信度
 *
 *   注: 此为 demo 仿真, 真实部署会替换为 CMSIS-NN 量化模型
 */
infer_result_t infer_engine_run(infer_engine_t *ie, const window_t *w)
{
    infer_result_t res;
    memset(&res, 0, sizeof(res));

    /* --- 全局平均池化 --- */
    float pooled[NUM_CHANNELS] = {0};
    for (int i = 0; i < WINDOW_SIZE; i++) {
        for (int c = 0; c < NUM_CHANNELS; c++) {
            pooled[c] += w->data[i][c];
        }
    }
    for (int c = 0; c < NUM_CHANNELS; c++) {
        pooled[c] /= WINDOW_SIZE;
    }

    /* --- 虚拟全连接 (9 → 6) --- */
    for (int o = 0; o < NUM_CLASSES; o++) {
        float sum = 0.0f;
        for (int i = 0; i < NUM_CHANNELS; i++) {
            int idx = (o * NUM_CHANNELS + i) % 128;
            sum += pooled[i] * ie->weights[idx];
        }
        res.raw_scores[o] = sum;
    }

    /* --- Softmax --- */
    float max_score = res.raw_scores[0];
    for (int i = 1; i < NUM_CLASSES; i++) {
        if (res.raw_scores[i] > max_score) max_score = res.raw_scores[i];
    }
    float sum_exp = 0.0f;
    for (int i = 0; i < NUM_CLASSES; i++) {
        sum_exp += expf(res.raw_scores[i] - max_score);
    }
    float max_conf = 0.0f;
    for (int i = 0; i < NUM_CLASSES; i++) {
        float p = expf(res.raw_scores[i] - max_score) / sum_exp;
        if (p > max_conf) {
            max_conf = p;
            res.label = i;
        }
    }
    res.confidence = max_conf;

    /* 低于阈值 → 标记为 unknown */
    if (res.confidence < ie->threshold) {
        res.label = -1;
    }

    ie->total_inferences++;
    if (res.confidence > 0.8f) ie->high_conf_count++;

    return res;
}

void infer_engine_set_threshold(infer_engine_t *ie, float th)
{
    ie->threshold = th;
    printf("[INFER] threshold set to %.2f\n", (double)th);
}

void infer_engine_set_model(infer_engine_t *ie, int model_id)
{
    ie->model_id = model_id;
    srand(model_id * 100 + 42);
    for (int i = 0; i < 128; i++) {
        ie->weights[i] = (float)rand() / RAND_MAX * 2.0f - 1.0f;
    }
    printf("[INFER] switched to model %d\n", model_id);
}

void infer_engine_print_stats(const infer_engine_t *ie)
{
    printf("[INFER] model=%d  total=%d  high_conf=%d  threshold=%.2f\n",
           ie->model_id, ie->total_inferences,
           ie->high_conf_count, (double)ie->threshold);
}
