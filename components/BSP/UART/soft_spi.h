#ifndef _SOFT_SPI_H_
#define _SOFT_SPI_H_

#include <stdint.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===== 根据你的板级连接修改 ===== */
#define SOFT_SPI_SCLK_PIN          GPIO_NUM_4
#define SOFT_SPI_MOSI_PIN          GPIO_NUM_5
#define SOFT_SPI_MISO_PIN          GPIO_NUM_6
#define SOFT_SPI_CS_PIN            GPIO_NUM_7

/* STM32 从机配置是 Mode0，所以这里按 Mode0 打时序 */
#define SOFT_SPI_HALF_PERIOD_US    5U     /* 先保守一点，5us 半周期 */
#define SOFT_SPI_MUTEX_TIMEOUT_MS  20U

esp_err_t soft_spi_init(void);

/* 基础：单字节全双工传输 */
esp_err_t soft_spi_transfer_byte(uint8_t tx, uint8_t *rx);

/* 面向 STM32 协议的封装 */
esp_err_t soft_stm32_writebyte(uint8_t tx);
esp_err_t soft_stm32_readbyte(uint8_t *rx);
esp_err_t soft_stm32_write_then_read(uint8_t tx, uint8_t *rx, TickType_t wait_ticks);

#ifdef __cplusplus
}
#endif

#endif