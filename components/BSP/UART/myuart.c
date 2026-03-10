#include "myuart.h"
#include "esp_err.h"
#include "string.h"
void uart_tx_init(void)
{
    const uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_param_config(UART_PORT, &uart_config));

    // 仅配置 TX
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT,
                                 UART_TX_PIN,
                                 UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));

    // 只要驱动稳定即可，保留一个 RX buffer 也可以
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT, 256, 0, 0, NULL, 0));
}

void uart_send_bytes(const uint8_t *data, size_t len)
{
    uart_write_bytes(UART_PORT, (const char *)data, len);
}

void uart_send_string(const char *str)
{
    uart_write_bytes(UART_PORT, str, strlen(str));
}
