#ifndef __MYUART_H
#define __MYUART_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"

#define UART_PORT       UART_NUM_1
#define UART_TX_PIN     GPIO_NUM_35
#define UART_BAUD_RATE  9600
void uart_tx_init(void);
void uart_send_bytes(const uint8_t *data, size_t len);
void uart_send_string(const char *str);
#endif
