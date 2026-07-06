#ifndef INFER_ENGINE_H
#define INFER_ENGINE_H

#include "sliding_window.h"

#define NUM_CLASSES     6
#define CLASS_LABEL_MAX 16

/* 分类标签 */
extern const char *CLASS_LABELS[NUM_CLASSES];

/* 推理结果 */
typedef struct {
    int    label;            /* 预测类别 0~5 */
    float  confidence;       /* 置信度 0.0~1.0 */
    float  raw_scores[NUM_CLASSES];
} infer_result_t;

/* 推理引擎上下文 */
typedef struct {
    float weights[128];      /* 简化版权重缓存 (模拟模型参数) */
    int   model_id;          /* 当前模型 ID */
    float threshold;         /* 置信度阈值, 低于此值标为 unknown */
    int   total_inferences;
    int   high_conf_count;
} infer_engine_t;

/* 初始化推理引擎 (加载默认阈值) */
void infer_engine_init(infer_engine_t *ie);

/* 前向推理: 输入窗口, 输出分类结果 */
infer_result_t infer_engine_run(infer_engine_t *ie, const window_t *w);

/* CLI 动态配置 */
void infer_engine_set_threshold(infer_engine_t *ie, float th);
void infer_engine_set_model(infer_engine_t *ie, int model_id);

/* 打印引擎统计 */
void infer_engine_print_stats(const infer_engine_t *ie);

#endif /* INFER_ENGINE_H */
