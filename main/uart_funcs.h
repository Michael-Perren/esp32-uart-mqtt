#pragma once
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "driver/uart.h"
#include "freertos/queue.h"
#include "stdint.h"
#include <stdlib.h>


#define TAG3 "RS485_APP"
#define ECHO_TEST_TXD           (GPIO_NUM_4)
#define ECHO_TEST_RXD           (GPIO_NUM_36)

// RTS for RS485 Half-Duplex Mode manages DE/~RE
#define ECHO_TEST_RTS           (GPIO_NUM_5)

// CTS is not used in RS485 Half-Duplex Mode
#define ECHO_TEST_CTS           (UART_PIN_NO_CHANGE)

#define BUF_SIZE                (127)
#define BAUD_RATE               (115200)

// Read packet timeout
#define PACKET_READ_TICS        (100 / portTICK_PERIOD_MS)
#define ECHO_TASK_STACK_SIZE    (4096)
#define ECHO_TASK_PRIO          (10)
#define ECHO_UART_PORT          (UART_NUM_1)

// Timeout threshold for UART = number of symbols (~10 tics) with unchanged state on receive pin
#define ECHO_READ_TOUT          (3) // 3.5T * 8 = 28 ticks, TOUT=3 -> ~24..33 ticks



void echo_send(const int port, const uint8_t * str, uint8_t length);
void uart_init(void);
void uart_app(void *pvParameters);

