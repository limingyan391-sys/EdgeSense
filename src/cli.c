#include "cli.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void print_help(void)
{
    printf("\n=== EdgeSense CLI ===\n");
    printf("  help              显示帮助\n");
    printf("  model list        列出可用模型\n");
    printf("  model load <id>   切换模型\n");
    printf("  threshold set <v> 设置置信度阈值 (0.0 ~ 1.0)\n");
    printf("  stats             显示系统统计\n");
    printf("  quit              退出\n");
    printf("=====================\n");
}

void cli_init(cli_t *cli)
{
    cli->pos     = 0;
    cli->echo_on = 1;
    memset(cli->buffer, 0, CLI_BUFFER_SIZE);
    print_help();
}

void cli_feed_char(cli_t *cli, char c, infer_engine_t *ie)
{
    if (c == '\n' || c == '\r') {
        cli_process_line(cli, ie);
        cli->pos = 0;
        memset(cli->buffer, 0, CLI_BUFFER_SIZE);
    } else if (c == '\b' || c == 127) {
        if (cli->pos > 0) {
            cli->pos--;
            cli->buffer[cli->pos] = '\0';
        }
    } else if (cli->pos < CLI_BUFFER_SIZE - 1) {
        cli->buffer[cli->pos++] = c;
    }
}

void cli_process_line(cli_t *cli, infer_engine_t *ie)
{
    char *line = cli->buffer;
    /* 去除两端空白 (简单处理) */
    while (*line == ' ') line++;

    if (strlen(line) == 0) return;

    if (strcmp(line, "help") == 0) {
        print_help();
    } else if (strcmp(line, "model list") == 0) {
        printf("  [0] gait_v1 (42 KB) - 当前激活\n");
        printf("  [1] fall_det_v2 (38 KB)\n");
        printf("  [2] activity_v3 (45 KB)\n");
    } else if (strncmp(line, "model load", 10) == 0) {
        int id = atoi(line + 10);
        if (id >= 0 && id <= 2) {
            infer_engine_set_model(ie, id);
        } else {
            printf("  Invalid model ID. Use 0, 1, or 2.\n");
        }
    } else if (strncmp(line, "threshold set", 13) == 0) {
        float th = atof(line + 13);
        if (th >= 0.0f && th <= 1.0f) {
            infer_engine_set_threshold(ie, th);
        } else {
            printf("  Invalid threshold. Use 0.0 ~ 1.0.\n");
        }
    } else if (strcmp(line, "stats") == 0) {
        infer_engine_print_stats(ie);
    } else if (strcmp(line, "quit") == 0) {
        printf("  Bye!\n");
        exit(0);
    } else {
        printf("  Unknown command: '%s'. Type 'help'.\n", line);
    }
}
