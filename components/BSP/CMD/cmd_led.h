#ifndef CMD_SERVER_H
#define CMD_SERVER_H

#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

typedef void (*cmd_server_rx_cb_t)(const char *cmd, size_t len, void *user_ctx);

typedef struct {
    int port;                   /* TCP监听端口 */
    int rx_buf_size;            /* 接收缓冲区大小 */
    cmd_server_rx_cb_t rx_cb;   /* 收到命令后的回调 */
    void *user_ctx;             /* 透传给回调的参数 */
} cmd_server_config_t;

esp_err_t cmd_server_start(const cmd_server_config_t *cfg);
esp_err_t cmd_server_stop(void);
bool cmd_server_is_running(void);

#endif