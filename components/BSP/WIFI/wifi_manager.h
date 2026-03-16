#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef enum {
    WIFI_MGR_STATE_IDLE = 0,
    WIFI_MGR_STATE_INITED,
    WIFI_MGR_STATE_CONNECTING,
    WIFI_MGR_STATE_CONNECTED,
    WIFI_MGR_STATE_SMARTCONFIG_RUNNING,
    WIFI_MGR_STATE_FAILED
} wifi_mgr_state_t;

typedef void (*wifi_mgr_connected_cb_t)(void *user_ctx);
typedef void (*wifi_mgr_disconnected_cb_t)(void *user_ctx);

esp_err_t wifi_manager_init(void);
esp_err_t wifi_manager_start_saved_sta(void);
esp_err_t wifi_manager_start_smartconfig(void);

bool wifi_manager_is_connected(void);
bool wifi_manager_wait_connected(uint32_t timeout_ms);
wifi_mgr_state_t wifi_manager_get_state(void);
const char *wifi_manager_get_ip_str(void);

void wifi_manager_register_connected_cb(wifi_mgr_connected_cb_t cb, void *user_ctx);
void wifi_manager_register_disconnected_cb(wifi_mgr_disconnected_cb_t cb, void *user_ctx);

#endif