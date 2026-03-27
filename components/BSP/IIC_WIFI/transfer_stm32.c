#include "transfer_stm32.h"
#include "iic_wifi.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STM32_IIC_ADDR       0x42
#define STM32_IIC_ADDR_LEN   I2C_ADDR_BIT_LEN_7

#include "esp_log.h"

static i2c_master_dev_handle_t stm32_dev_handle = NULL;
static const char *TAG1="transfer";
void mystm32_iic_init(void)
{

    if (stm32_dev_handle != NULL) {
        return;
    }

    if (bus_handle_wifi == NULL) {
        myiic_init_wifi();
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = STM32_IIC_ADDR,
        .scl_speed_hz = IIC_SPEED_CLK_WIFI,
    };
    esp_err_t ret = i2c_master_bus_add_device(bus_handle_wifi, &dev_cfg, &stm32_dev_handle);
}
esp_err_t mystm32_writebyte(uint8_t data)
{
    if (stm32_dev_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    ESP_LOGI(TAG1,"data is ok");
    return i2c_master_transmit(stm32_dev_handle, &data, 1, -1);
}
esp_err_t mystm32_readbyte(uint8_t *status){
    if (stm32_dev_handle == NULL || status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return i2c_master_receive(stm32_dev_handle, status, 1, -1);
}
esp_err_t mystm32_writebyte_readstatus(uint8_t cmd, uint8_t *status)
{
    if (stm32_dev_handle == NULL || status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit_receive(
        stm32_dev_handle,
        &cmd,
        1,
        status,
        1,
        -1
    );
}
