#include "wifi_manager.h"
#include "sdkconfig.h"

#include <string.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_smartconfig.h"
#include "nvs_flash.h"

#define WIFI_CONNECTED_BIT   BIT0
#define WIFI_SC_DONE_BIT     BIT1

static const char *TAG = "wifi_manager";

static EventGroupHandle_t s_wifi_event_group = NULL;
static esp_netif_t *s_sta_netif = NULL;

static wifi_mgr_state_t s_state = WIFI_MGR_STATE_IDLE;
static char s_ip_str[16] = "0.0.0.0";

static TaskHandle_t s_sc_task_handle = NULL;

static wifi_mgr_connected_cb_t s_connected_cb = NULL;
static void *s_connected_ctx = NULL;

static wifi_mgr_disconnected_cb_t s_disconnected_cb = NULL;
static void *s_disconnected_ctx = NULL;

static void wifi_manager_event_handler(void *arg,
                                       esp_event_base_t event_base,
                                       int32_t event_id,
                                       void *event_data);

static esp_err_t ensure_nvs_ready(void)
{
    esp_err_t ret;

    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    return ret;
}

static void smartconfig_task(void *arg)
{
    EventBits_t bits;
    smartconfig_start_config_t cfg = SMARTCONFIG_START_CONFIG_DEFAULT();

    ESP_LOGI(TAG, "smartconfig task start");

    ESP_ERROR_CHECK(esp_smartconfig_set_type(SC_TYPE_ESPTOUCH));
    ESP_ERROR_CHECK(esp_smartconfig_start(&cfg));

    s_state = WIFI_MGR_STATE_SMARTCONFIG_RUNNING;

    while (1) {
        bits = xEventGroupWaitBits(s_wifi_event_group,
                                   WIFI_CONNECTED_BIT | WIFI_SC_DONE_BIT,
                                   pdFALSE,
                                   pdFALSE,
                                   portMAX_DELAY);

        if (bits & WIFI_CONNECTED_BIT) {
            ESP_LOGI(TAG, "wifi connected during smartconfig");
        }

        if (bits & WIFI_SC_DONE_BIT) {
            ESP_LOGI(TAG, "smartconfig done");
            ESP_ERROR_CHECK(esp_smartconfig_stop());
            s_sc_task_handle = NULL;
            vTaskDelete(NULL);
        }
    }
}

esp_err_t wifi_manager_init(void)
{
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    if (s_state != WIFI_MGR_STATE_IDLE) {
        return ESP_OK;
    }

    ESP_ERROR_CHECK(ensure_nvs_ready());

    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL) {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    s_sta_netif = esp_netif_create_default_wifi_sta();
    if (s_sta_netif == NULL) {
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_manager_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_manager_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(SC_EVENT, ESP_EVENT_ANY_ID, &wifi_manager_event_handler, NULL));

    ESP_ERROR_CHECK(esp_wifi_start());

    s_state = WIFI_MGR_STATE_INITED;
    ESP_LOGI(TAG, "wifi manager init done");

    return ESP_OK;
}

esp_err_t wifi_manager_start_saved_sta(void)
{
    if (s_state == WIFI_MGR_STATE_IDLE) {
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "try connect with saved wifi config");
    s_state = WIFI_MGR_STATE_CONNECTING;

    return esp_wifi_connect();
}

esp_err_t wifi_manager_start_smartconfig(void)
{
    if (s_state == WIFI_MGR_STATE_IDLE) {
        return ESP_ERR_INVALID_STATE;
    }

    if (s_sc_task_handle != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (xTaskCreate(smartconfig_task,
                    "smartconfig_task",
                    4096,
                    NULL,
                    4,
                    &s_sc_task_handle) != pdPASS) {
        s_sc_task_handle = NULL;
        return ESP_FAIL;
    }

    return ESP_OK;
}

bool wifi_manager_is_connected(void)
{
    EventBits_t bits;

    if (s_wifi_event_group == NULL) {
        return false;
    }

    bits = xEventGroupGetBits(s_wifi_event_group);
    return (bits & WIFI_CONNECTED_BIT) != 0;
}

bool wifi_manager_wait_connected(uint32_t timeout_ms)
{
    TickType_t ticks;
    EventBits_t bits;

    if (s_wifi_event_group == NULL) {
        return false;
    }

    ticks = (timeout_ms == 0) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);

    bits = xEventGroupWaitBits(s_wifi_event_group,
                               WIFI_CONNECTED_BIT,
                               pdFALSE,
                               pdFALSE,
                               ticks);

    return (bits & WIFI_CONNECTED_BIT) != 0;
}

wifi_mgr_state_t wifi_manager_get_state(void)
{
    return s_state;
}

const char *wifi_manager_get_ip_str(void)
{
    return s_ip_str;
}

void wifi_manager_register_connected_cb(wifi_mgr_connected_cb_t cb, void *user_ctx)
{
    s_connected_cb = cb;
    s_connected_ctx = user_ctx;
}

void wifi_manager_register_disconnected_cb(wifi_mgr_disconnected_cb_t cb, void *user_ctx)
{
    s_disconnected_cb = cb;
    s_disconnected_ctx = user_ctx;
}

static void wifi_manager_event_handler(void *arg,
                                       esp_event_base_t event_base,
                                       int32_t event_id,
                                       void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
        case WIFI_EVENT_STA_START:
            ESP_LOGI(TAG, "WIFI_EVENT_STA_START");
            break;

        case WIFI_EVENT_STA_DISCONNECTED:
            ESP_LOGW(TAG, "WIFI_EVENT_STA_DISCONNECTED");
            xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
            strcpy(s_ip_str, "0.0.0.0");
            s_state = WIFI_MGR_STATE_FAILED;

            if (s_disconnected_cb != NULL) {
                s_disconnected_cb(s_disconnected_ctx);
            }

            ESP_LOGI(TAG, "try reconnect");
            esp_wifi_connect();
            s_state = WIFI_MGR_STATE_CONNECTING;
            break;

        default:
            break;
        }
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *evt = (ip_event_got_ip_t *)event_data;

        snprintf(s_ip_str, sizeof(s_ip_str), IPSTR, IP2STR(&evt->ip_info.ip));

        ESP_LOGI(TAG, "got ip: %s", s_ip_str);

        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        s_state = WIFI_MGR_STATE_CONNECTED;

        if (s_connected_cb != NULL) {
            s_connected_cb(s_connected_ctx);
        }
    }

    if (event_base == SC_EVENT) {
        switch (event_id) {
        case SC_EVENT_SCAN_DONE:
            ESP_LOGI(TAG, "SC_EVENT_SCAN_DONE");
            break;

        case SC_EVENT_FOUND_CHANNEL:
            ESP_LOGI(TAG, "SC_EVENT_FOUND_CHANNEL");
            break;

        case SC_EVENT_GOT_SSID_PSWD:
        {
            wifi_config_t wifi_config;
            smartconfig_event_got_ssid_pswd_t *evt;

            memset(&wifi_config, 0, sizeof(wifi_config));
            evt = (smartconfig_event_got_ssid_pswd_t *)event_data;

            memcpy(wifi_config.sta.ssid, evt->ssid, sizeof(wifi_config.sta.ssid));
            memcpy(wifi_config.sta.password, evt->password, sizeof(wifi_config.sta.password));

            wifi_config.sta.pmf_cfg.capable = true;
            wifi_config.sta.pmf_cfg.required = false;

            ESP_LOGI(TAG, "SC_EVENT_GOT_SSID_PSWD");
            ESP_LOGI(TAG, "SSID: %s", (char *)wifi_config.sta.ssid);
            ESP_LOGI(TAG, "PASSWORD: %s", (char *)wifi_config.sta.password);

            ESP_ERROR_CHECK(esp_wifi_disconnect());
            ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
            ESP_ERROR_CHECK(esp_wifi_connect());

            s_state = WIFI_MGR_STATE_CONNECTING;
            break;
        }

        case SC_EVENT_SEND_ACK_DONE:
            ESP_LOGI(TAG, "SC_EVENT_SEND_ACK_DONE");
            xEventGroupSetBits(s_wifi_event_group, WIFI_SC_DONE_BIT);
            break;

        default:
            break;
        }
    }
}