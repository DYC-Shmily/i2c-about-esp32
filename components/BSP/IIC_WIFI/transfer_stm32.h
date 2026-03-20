#ifndef __TRANSFER_STM32_H
#define __TRANSFER_STM32_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

void mystm32_iic_init(void);
esp_err_t mystm32_writebyte(uint8_t data);
esp_err_t mystm32_write(const uint8_t *data, size_t len);

#endif