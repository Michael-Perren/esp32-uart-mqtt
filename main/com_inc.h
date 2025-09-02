#pragma once
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_log.h"
#include "sdkconfig.h"
#define addr_start 4369 // 0001000100010001
#define occupied 28515 // 'o' 'c'
#define vacant 30305// 'v' 'a'
#define reserved 114// 'r'
#define cancel 99 // 'c'
#define numsensors 2
#define dist_thres 2000
#define sensor_start_address 97 //ascii for 'a', one byte of 2 byte start address
//#define statusbuffer 10
extern bool has_ip; 

//UART data packet
typedef struct uart_data {
    uint16_t  address;
    uint16_t ir_msg;
} PACKED_ATTR uart_data;

//MQTT data packet
// typedef struct mqtt_data{
//     int ir_msg;
//     char status[statusbuffer];
// } PACKED_ATTR mqtt_data;

typedef struct mqtt_data {
    uint16_t  ir_msg;
    uint16_t status;
} PACKED_ATTR mqtt_data;

//Sensor device type
typedef struct sensor_dev{
    //data sent to the sensor
    uart_data uart_tx;
    //data received from the sensor 
    uart_data uart_rx; 
    //data sent to the pi.
    mqtt_data send;
    //Sensor datastructure lock.    
    SemaphoreHandle_t lock;
} sensor_dev;

extern sensor_dev *Sensors; //sensor array
