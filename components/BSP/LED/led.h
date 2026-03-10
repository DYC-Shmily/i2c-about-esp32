#ifndef _LED__H
#define _LED__H
#include "driver/gpio.h"
#define LED_GPIO_PIN GPIO_NUM_1
enum GPIO_Output_State{
	PIN_RESET,
	PIN_SET
};
#define LED(X) do{X ? gpio_set_level(LED_GPIO_PIN,PIN_SET):gpio_set_level(LED_GPIO_PIN,PIN_RESET);}while(0)
void led_init();
void led_tragger();
#endif