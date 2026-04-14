#ifndef _S_SPI__H
#define _S_SPI__H

#include <unistd.h>
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_err.h"

#define SPI_SCLK_PIN        GPIO_NUM_35
#define SPI_MOSI_PIN        GPIO_NUM_36
#define SPI_MISO_PIN        GPIO_NUM_37
/* 总线设备引脚定义 */
#define SD_CS_PIN           GPIO_NUM_19

extern spi_device_handle_t MY_STM32_Handle;   /* SD卡句柄 */

#endif
