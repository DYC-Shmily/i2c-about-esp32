#ifndef __IIC_WIFI_H
#define __IIC_WIFI_H

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

#define IIC_NUM_PORT_WIFI       I2C_NUM_1        /* IIC1 */
#define IIC_SPEED_CLK_WIFI      100000           /* 速率100K */
#define IIC_SDA_GPIO_PIN_WIFI   GPIO_NUM_19      /* IIC1_SDA引脚 */
#define IIC_SCL_GPIO_PIN_WIFI   GPIO_NUM_20      /* IIC1_SCL引脚 */

extern i2c_master_bus_handle_t bus_handle_wifi;  /* 总线句柄 */
esp_err_t myiic_init_wifi(void);                 /* 初始化MYIIC */

#endif