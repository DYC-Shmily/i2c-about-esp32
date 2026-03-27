#ifndef __TRANSFER_STM32_H
#define __TRANSFER_STM32_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

void mystm32_iic_init(void);
esp_err_t mystm32_writebyte(uint8_t data);
esp_err_t mystm32_readbyte(uint8_t *stauts);
esp_err_t mystm32_writebyte_readstatus(uint8_t cmd, uint8_t *status);
#endif