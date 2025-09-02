#pragma once
#include "com_inc.h"
#include "mqtt_client.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
extern const char *TAG2;
/*
Function declarations and variables for MQTT thread.
*/

extern const esp_mqtt_client_config_t mqtt_cfg;

extern esp_mqtt_client_handle_t client;

void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);

void mqtt_initialize(void);

void mqtt_app(void *pvParameters);
void mqtt_send(sensor_dev * sensor);
