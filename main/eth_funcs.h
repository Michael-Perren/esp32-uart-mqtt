#pragma once
#include <stdio.h>
#include "esp_event.h"

extern const char *TAG;
void eth_event_handler(void *arg, esp_event_base_t event_base,
    int32_t event_id, void *event_data);

/** Event handler for IP_EVENT_ETH_GOT_IP */
void got_ip_event_handler(void *arg, esp_event_base_t event_base,
int32_t event_id, void *event_data);


void eth_initialize(void * pvParamters);