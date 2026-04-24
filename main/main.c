#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "my_spi.h"
#include "spilcd.h"
#include "myiic.h"
#include "xl9555.h"
#include "rmt_nec_rx.h"
#include <stdio.h>
#include "myuart.h"
#include "soft_spi.h"
#include "wifi_manager.h"
#include "cmd_led.h"

#include "iic_init.h"
#include "transfer_stm32.h"
static uint8_t send_buff=0x00;
static uint8_t LED_status=0x04;
uint8_t send_buff_wifi=0x00;
const char *TAG = "rmt_rx";
esp_err_t x_send_tag;
esp_err_t x_read_tag;
const char *LED_MODE[] = {
    "LED_MODE_ON     ",
    "LED_MODE_BREATH ",
    "LED_MODE_OFF    ",
    "LED_MODE_WARN   ",
    "LED_MODE_defalut"
};	
/**
 * @brief       根据NEC编码解析红外协议并打印指令结果
 * @param       rmt_nec_symbols : 数据帧
 * @param       symbol_num      : 数据帧大小
 * @retval      无
 */
void rmt_rx_scan(rmt_symbol_word_t *rmt_nec_symbols, size_t symbol_num)
{
    uint8_t commend=0;
    uint8_t rmt_data = 0;
    uint8_t tbuf[40];
    char *str = "UNKNOWN";

    switch (symbol_num)         /* 解码RMT接收数据 */
    {
        case 34:                /* 正常NEC数据帧 */
        {
            if (rmt_nec_parse_frame(rmt_nec_symbols) )
            {
                rmt_data = (s_nec_code_command >> 8);

                switch (rmt_data)
                {
                    case 0xBA:
                    {
                        str = "POWER";
                        send_buff=0x04;
                        commend=1;
                        break;
                    }
                    
                    case 0xB9:
                    {
                        str = "UP";
                        break;
                    }
                    
                    case 0xB8:
                    {
                        str = "ALIENTEK";
                        break;
                    }
                    
                    case 0xBB:
                    {
                        str = "BACK";
                        send_buff=0x01;
                        commend=1;
                        break;
                    }
                    
                    case 0xBF:
                    {
                        send_buff=0x03;
                        commend=1;
                        str = "PLAY/PAUSE";
                        break;
                    }
                    
                    case 0xBC:
                    {
                        str = "FORWARD";
                        send_buff=0x02;
                        commend=1;
                        break;
                    }
                    
                    case 0xF8:
                    {
                        str = "vol-";
                        break;
                    }
                    
                    case 0xEA:
                    {
                        str = "DOWN";
                        break;
                    }
                    
                    case 0xF6:
                    {
                        str = "VOL+";
                        break;
                    }
                    
                    case 0xE9:
                    {
                        str = "1";
                        break;
                    }
                    
                    case 0xE6:
                    {
                        str = "2";
                        break;
                    }
                    
                    case 0xF2:
                    {
                        str = "3";
                        break;
                    }
                    
                    case 0xF3:
                    {
                        str = "4";
                        break;
                    }
                    
                    case 0xE7:
                    {
                        str = "5";
                        break;
                    }
                    
                    case 0xA1:
                    {
                        str = "6";
                        break;
                    }
                    
                    case 0xF7:
                    {
                        str = "7";
                        break;
                    }
                    
                    case 0xE3:
                    {
                        str = "8";
                        break;
                    }
                    
                    case 0xA5:
                    {
                        str = "9";
                        break;
                    }
                    
                    case 0xBD:
                    {
                        str = "0";
                        break;
                    }

                    case 0xB5:
                    {
                        str = "DELETE";
                        break;
                    }
                        
                }
                if(commend==1)
                {
                    ESP_LOGI(TAG, "start to send");
                    // x_send_tag=mystm32_writebyte(send_buff);
                    x_send_tag=soft_spi_transfer_byte(send_buff,&LED_status);
                    for(int test_num=0;(test_num<3)&(x_send_tag!=ESP_OK);test_num++)
                        // x_send_tag=mystm32_writebyte(send_buff);
                        x_send_tag=soft_spi_transfer_byte(send_buff,&LED_status);
                    // ESP_LOGI(TAG, "start to read");
                    // vTaskDelay(pdMS_TO_TICKS(50));
                    // x_read_tag=mystm32_readbyte(&LED_status);
                    // for(int test_num=0;(test_num<3)&(x_read_tag!=ESP_OK);test_num++)
                    //     x_read_tag=mystm32_readbyte(&LED_status);
                    // ESP_LOGI(TAG, "end");
                }
                // uart_send_bytes(&send_buff,1);
                sprintf((char *)tbuf, "%d", rmt_data);
                ESP_LOGI(TAG, "A");
                spilcd_show_string(86, 50, 200, 16, 16, (char *)tbuf, BLUE);
                ESP_LOGI(TAG, "B");
                sprintf((char *)tbuf, "%s", str);
                ESP_LOGI(TAG, "C");
                spilcd_show_string(86, 70, 200, 16, 16, (char *)tbuf, BLUE);
                ESP_LOGI(TAG, "D");
                if(LED_status>0x04)
                    LED_status=0x04;
                ESP_LOGI(TAG, "E");
                spilcd_show_string(86, 90, 200, 16, 16, LED_MODE[LED_status], GREEN);
                ESP_LOGI(TAG, "F");
                // send_buff=0x00;
            }
            break;
        }
        
        case 2:     /* 重复NEC数据帧 */
        {
            if (rmt_nec_parse_frame_repeat(rmt_nec_symbols))
            {
                ESP_LOGI(TAG,"KEYVAL = %d, Command = %04X, repeat", rmt_data, s_nec_code_command);
            }
            break;
        }

        default:    /* 未知NEC数据帧 */
        {
            ESP_LOGI(TAG, "Unknown NEC frame");
            break;
        }
    }
}
//wifi function
static void phone_cmd_rx(const char *cmd, size_t len, void *user_ctx)
{
    char buf[128];
    size_t copy_len;
    int i;

    (void)user_ctx;

    memset(buf, 0, sizeof(buf));

    copy_len = len;
    if (copy_len > sizeof(buf) - 1) {
        copy_len = sizeof(buf) - 1;
    }

    memcpy(buf, cmd, copy_len);
    buf[copy_len] = '\0';

    for (i = (int)strlen(buf) - 1; i >= 0; --i) {
        if (buf[i] == '\r' || buf[i] == '\n' || buf[i] == ' ' || buf[i] == '\t') {
            buf[i] = '\0';
        } else {
            break;
        }
    }

    ESP_LOGI(TAG, "phone cmd = [%s]", buf);

    /* 先只打印，不做业务动作 */
    if (strcmp(buf, "left") == 0) {
        ESP_LOGI(TAG, "CMD => LEFT");
        send_buff_wifi=0x01;
    } else if (strcmp(buf, "right") == 0) {
        ESP_LOGI(TAG, "CMD => RIGHT");
        send_buff_wifi=0x02;
    } else if (strcmp(buf, "breath") == 0) {
        send_buff_wifi=0x03;
        ESP_LOGI(TAG, "CMD => BREATH");
    } else if (strcmp(buf, "close") == 0) {
        send_buff_wifi=0x04;
        ESP_LOGI(TAG, "CMD => CLOSE");
    } else {
        ESP_LOGW(TAG, "unknown cmd: %s", buf);
    }
    ESP_LOGI(TAG, "wifi_continue");
    x_send_tag=mystm32_writebyte(send_buff_wifi);
    for(int test_num=0;(test_num<3)&(x_send_tag!=ESP_OK);test_num++)
        x_send_tag=mystm32_writebyte(send_buff_wifi);
    // uart_send_bytes(&send_buff_wifi,1);
}
static void on_wifi_connected(void *user_ctx)
{
    cmd_server_config_t cfg;
    esp_err_t ret;

    (void)user_ctx;

    ESP_LOGI(TAG, "wifi connected, ip=%s", wifi_manager_get_ip_str());

    if (cmd_server_is_running()) {
        ESP_LOGI(TAG, "cmd server already running");
        return;
    }

    memset(&cfg, 0, sizeof(cfg));
    cfg.port = 5000;
    cfg.rx_buf_size = 128;
    cfg.rx_cb = phone_cmd_rx;
    cfg.user_ctx = NULL;

    ret = cmd_server_start(&cfg);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "cmd server started, ip=%s port=%d",
                 wifi_manager_get_ip_str(), cfg.port);
    } else {
        ESP_LOGE(TAG, "cmd_server_start failed");
    }
}

static void on_wifi_disconnected(void *user_ctx)
{
    (void)user_ctx;

    ESP_LOGW(TAG, "wifi disconnected");
    cmd_server_stop();
}

//end 
void app_main(void)
{
    //this is add for wifi content
    esp_err_t ret;
    ret = wifi_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi_manager_init failed");
        return;
    }

    wifi_manager_register_connected_cb(on_wifi_connected, NULL);
    wifi_manager_register_disconnected_cb(on_wifi_disconnected, NULL);

    ret = wifi_manager_start_saved_sta();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "start saved sta failed, start smartconfig");
        wifi_manager_start_smartconfig();
        return;
    }

    if (!wifi_manager_wait_connected(8000)) {
        ESP_LOGW(TAG, "saved wifi connect timeout, start smartconfig");
        wifi_manager_start_smartconfig();
    }
    //end
    rmt_rx_done_event_data_t rx_data;
    

    my_spi_init();              /* SPI初始化 */
    myiic_init();               /* IIC初始化 */
    xl9555_init();              /* 初始化按键 */
    spilcd_init();              /* LCD屏初始化 */
    rmt_nec_rx_init();          /* 红外接收初始化 */
    soft_spi_init();            /*软件spi_stm32通信初始化*/
    mystm32_iic_init();         /*stm32链接初始化*/
    // uart_tx_init();

    spilcd_show_string(30, 50, 200, 16, 16, "KEYVAL:", RED);
    spilcd_show_string(30, 70, 200, 16, 16, "SYMBOL:", RED);
    spilcd_show_string(30, 90, 200, 16, 16, "MODE:", BLUE);
    while (1)
    {
        if (xQueueReceive(receive_queue, &rx_data, pdMS_TO_TICKS(1000)) == pdPASS)  
        {
            rmt_rx_scan(rx_data.received_symbols, rx_data.num_symbols);                                    /* 解析接收符号并打印结果 */
            ESP_ERROR_CHECK(rmt_receive(rx_channel, raw_symbols, sizeof(raw_symbols), &receive_config));    /* 重新开始接收 */
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
