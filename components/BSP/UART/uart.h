#ifndef __UART_H__
#define __UART_H__

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/uart_select.h"

#define UART_NUM UART_NUM_0
#define UART_TX GPIO_NUM_43
#define UART_RX GPIO_NUM_44
#define BAUD 115200
#define BUF_SIZE 1024

void uartInit();
void dataPro(void);

#endif
