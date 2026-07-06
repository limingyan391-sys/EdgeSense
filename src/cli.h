#ifndef CLI_H
#define CLI_H

#include "infer_engine.h"

/* 最大命令长度 */
#define CLI_BUFFER_SIZE 64

/* CLI 上下文 (模拟串口终端) */
typedef struct {
    char   buffer[CLI_BUFFER_SIZE];
    size_t pos;
    int    echo_on;
} cli_t;

void cli_init(cli_t *cli);
void cli_feed_char(cli_t *cli, char c, infer_engine_t *ie);
void cli_process_line(cli_t *cli, infer_engine_t *ie);

#endif /* CLI_H */
