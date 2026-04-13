#include "iic_init.h"

#include "esp_log.h"
i2c_master_bus_handle_t bus_handle_wifi=NULL;     /* 总线句柄 */

esp_err_t myiic_init_wifi(void)
{
    if (bus_handle_wifi != NULL) {
        return ESP_OK;
    }
    i2c_master_bus_config_t i2c_bus_config = {
        .clk_source                     = I2C_CLK_SRC_DEFAULT,  /* 时钟源 */
        .i2c_port                       = IIC_NUM_PORT_WIFI,         /* I2C端口 */
        .scl_io_num                     = IIC_SCL_GPIO_PIN_WIFI,     /* SCL管脚 */
        .sda_io_num                     = IIC_SDA_GPIO_PIN_WIFI,     /* SDA管脚 */
        .glitch_ignore_cnt              = 7,                    /* 故障周期 */
        .intr_priority = 0,
        .flags.enable_internal_pullup   = true,                 /* 内部上拉 */
    };
    /* 新建I2C总线 */
    esp_err_t ret = i2c_new_master_bus(&i2c_bus_config, &bus_handle_wifi);

    return ret;
  
}