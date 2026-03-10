#ifndef _EXIT__
#define _EXIT__

#include "LED.h"
#include "driver/gpio.h"
#include "esp_system.h"


#define BOOT_INT_GPIO_PIN  GPIO_NUM_0
#define BOOT gpio_get_level(BOOT_INT_GPIO_PIN)
void EXIT_Init(void);


#endif