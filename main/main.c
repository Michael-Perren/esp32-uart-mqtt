#include "mqtt_funcs.h"
#include "eth_funcs.h"
#include "uart_funcs.h"

//FIX the reserve issue: try lowering the uart baud rate, in stm32 app make sure reserve variable is synchronized on.



/*
ESP32 Application
Aggregates the data from the IR sensors using UART.
Sends data to the raspberry pi using Mosquitto MQTT.
*/
sensor_dev * Sensors = NULL; //define global Sensors array


/*initalizes the Sensors array
  initializes the mutexes and assigns addresses.
*/
void sensors_init(sensor_dev * sensors){
    sensors[0].lock = xSemaphoreCreateMutex();
    sensors[0].uart_tx.address = 4369; 
    sensors[1].lock = xSemaphoreCreateMutex();
    sensors[1].uart_tx.address = 8738;
}

void app_main(void)
{
    Sensors = (sensor_dev *)malloc(numsensors*sizeof(sensor_dev));
    sensors_init(Sensors);
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    //initialize ethernet
    //xTaskCreate(&eth_initialize, "eth_initialize", 4096, NULL, 5, NULL);
    //Start UART 
    xTaskCreate(uart_app, "uart_init_task", 4096, NULL, ECHO_TASK_PRIO, NULL);
    //Start MQTT 
    //xTaskCreate(mqtt_app,"mqqt_task",4096,NULL,5,NULL);
}
