#include "cmd_led.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"
#include "esp_log.h"

static const char *TAG = "cmd_server";

static TaskHandle_t s_server_task = NULL;
static cmd_server_config_t s_cfg;
static volatile bool s_running = false;
static volatile bool s_stop_requested = false;

static void tcp_server_task(void *arg);

esp_err_t cmd_server_start(const cmd_server_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->port <= 0) {
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->rx_buf_size <= 1) {
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->rx_cb == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_server_task != NULL || s_running) {
        return ESP_ERR_INVALID_STATE;
    }

    memset(&s_cfg, 0, sizeof(s_cfg));
    s_cfg = *cfg;
    s_stop_requested = false;

    if (xTaskCreate(tcp_server_task,
                    "tcp_server_task",
                    4096,
                    NULL,
                    4,
                    &s_server_task) != pdPASS) {
        s_server_task = NULL;
        return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t cmd_server_stop(void)
{
    if (s_server_task == NULL && !s_running) {
        return ESP_OK;
    }

    s_stop_requested = true;
    return ESP_OK;
}

bool cmd_server_is_running(void)
{
    return s_running;
}

static void tcp_server_task(void *arg)
{
    int listen_sock = -1;
    int client_sock = -1;
    int err;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char *rx_buf = NULL;

    (void)arg;

    rx_buf = (char *)malloc((size_t)s_cfg.rx_buf_size);
    if (rx_buf == NULL) {
        ESP_LOGE(TAG, "malloc rx_buf failed");
        goto EXIT;
    }

    listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (listen_sock < 0) {
        ESP_LOGE(TAG, "socket create failed, errno=%d", errno);
        goto EXIT;
    }

    {
        int opt = 1;
        err = setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        if (err < 0) {
            ESP_LOGW(TAG, "setsockopt SO_REUSEADDR failed, errno=%d", errno);
        }
    }

    {
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        err = setsockopt(listen_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        if (err < 0) {
            ESP_LOGW(TAG, "setsockopt listen SO_RCVTIMEO failed, errno=%d", errno);
        }
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons((uint16_t)s_cfg.port);

    err = bind(listen_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (err < 0) {
        ESP_LOGE(TAG, "bind failed, errno=%d", errno);
        goto EXIT;
    }

    err = listen(listen_sock, 2);
    if (err < 0) {
        ESP_LOGE(TAG, "listen failed, errno=%d", errno);
        goto EXIT;
    }

    s_running = true;
    ESP_LOGI(TAG, "TCP server started, port=%d", s_cfg.port);

    while (!s_stop_requested) {
        client_addr_len = sizeof(client_addr);
        client_sock = accept(listen_sock, (struct sockaddr *)&client_addr, &client_addr_len);

        if (client_sock < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                continue;
            }

            ESP_LOGW(TAG, "accept failed, errno=%d", errno);
            continue;
        }

        ESP_LOGI(TAG, "client connected: %s", inet_ntoa(client_addr.sin_addr));

        {
            struct timeval timeout;
            timeout.tv_sec = 1;
            timeout.tv_usec = 0;

            err = setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
            if (err < 0) {
                ESP_LOGW(TAG, "setsockopt client SO_RCVTIMEO failed, errno=%d", errno);
            }
        }

        while (!s_stop_requested) {
            int len = recv(client_sock, rx_buf, s_cfg.rx_buf_size - 1, 0);

            if (len < 0) {
                if (errno == EWOULDBLOCK || errno == EAGAIN) {
                    continue;
                }

                ESP_LOGW(TAG, "recv failed, errno=%d", errno);
                break;
            }

            if (len == 0) {
                ESP_LOGI(TAG, "client disconnected");
                break;
            }

            rx_buf[len] = '\0';
            ESP_LOGI(TAG, "rx: %s", rx_buf);

            s_cfg.rx_cb(rx_buf, (size_t)len, s_cfg.user_ctx);

            {
                const char *ack = "OK\n";
                send(client_sock, ack, strlen(ack), 0);
            }
        }

        shutdown(client_sock, 0);
        close(client_sock);
        client_sock = -1;
    }

EXIT:
    if (client_sock >= 0) {
        shutdown(client_sock, 0);
        close(client_sock);
    }

    if (listen_sock >= 0) {
        shutdown(listen_sock, 0);
        close(listen_sock);
    }

    if (rx_buf != NULL) {
        free(rx_buf);
    }

    s_running = false;
    s_stop_requested = false;
    s_server_task = NULL;

    ESP_LOGI(TAG, "TCP server stopped");
    vTaskDelete(NULL);
}