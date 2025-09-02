#include "mqtt_funcs.h"

const char *TAG2 = "MQTT";
//Sends IR sensor data from the ESP32 to the MQTT data broker on the PI
const esp_mqtt_client_config_t mqtt_cfg={
    // raspberry pi Broker credentials
    //FIX: change so that password and username are more secure. needs to be able to acquire address from any location.
    //.broker.address.uri = "mqtt://10.11.151.246:1883", 169.254.227.199/16
    .broker.address.uri = "mqtt://10.42.0.1/:1883",
    .credentials.username = "user1",
    .credentials.authentication.password = "user1"
};
const esp_mqtt_topic_t rec_topic_list[numsensors] = {{"sensorrecieve/sensorA1",0},{"sensorrecieve/sensorA2",0}};
esp_mqtt_client_handle_t client = NULL;


void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data){
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t) event_data;
    if (event == NULL) {
        ESP_LOGE("MQTT", "Null event data received!");
        return;
    }
    esp_mqtt_client_handle_t client = event->client;
    if (client == NULL) {
        ESP_LOGE("MQTT", "Null client handle!");
        return;
    }

    switch(event->event_id){
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG2, "MQTT_EVENT_CONNECTED");
            //esp_mqtt_client_subscribe(client, "sensor/sensor1/ir_val", 0);
            esp_mqtt_client_subscribe_multiple(client,rec_topic_list,numsensors);
            ESP_LOGI(TAG2, "Sent Subscribe Successful");
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGI(TAG2, "MQTT_EVENT_DISCONNECTED");
            break;
        case MQTT_EVENT_SUBSCRIBED:
            ESP_LOGI(TAG2, "MQTT_EVENT_SUBSCRIBED");
            break;
        case MQTT_EVENT_UNSUBSCRIBED:
            ESP_LOGI(TAG2, "MQTT_EVENT_UNSUBSCRIBED");
            break;
        case MQTT_EVENT_DATA:
            ESP_LOGI(TAG2, "MQTT_EVENT_DATA");
            printf("Topic: %.*s\n", event->topic_len, event->topic);
            printf("Data: %.*s\n", event->data_len, event->data);
            //FIX**
            //FIX Make thread safe for better messaging. Move uart_tx.ir_msg assigning to a worker task.
            //Loads the sensor.uart_tx.ir_msg with either reserve or cancel value.
            if(strncmp(event->data,"True", 4) == 0){//if the content of the data == to True
                int sensor_index = event->topic[21] - '0'; //index of the sensor in the sensor array
                //Sensors[sensor_index-1].uart_tx.ir_msg = ((65280 & Sensors[sensor_index-1].uart_tx.address) | (reserved));
                Sensors[sensor_index-1].uart_tx.ir_msg =reserved;
                printf("sensorA%i is reserved\n", sensor_index);
            }
            if(strncmp(event->data,"False",5) == 0){
                int sensor_index = event->topic[21] - '0'; //index of the sensor in the sensor array
                //Sensors[sensor_index-1].uart_tx.ir_msg = ((65280 & Sensors[sensor_index-1].uart_tx.address) | (cancel));
                Sensors[sensor_index-1].uart_tx.ir_msg = cancel;
                printf("sensorA%i is NOT reserved\n", sensor_index);
            }
            break;     
        case MQTT_EVENT_ERROR:
            ESP_LOGI(TAG2, "MQTT_EVENT_ERROR");
            break;
        default:
            break;
    }
}


void mqtt_initialize(void){
    client=esp_mqtt_client_init(&mqtt_cfg); //sending struct as a parameter in init client function
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client); //starting the process
}



//FIX: add more data handling functions here.


//called within the uart function
//sends data to the mqtt broker
void mqtt_send(sensor_dev * sensor){
    sensor->send.ir_msg = sensor->uart_rx.ir_msg;
    if(sensor->send.ir_msg < dist_thres){ //check if spot is occupied.
        sensor->send.status = occupied;
    }
    else{
        sensor->send.status = vacant;
    }
    //FIX: change the sensor addressing to something more secure and efficient
    __uint16_t mask = 61440;
    char topic_str[16] = "sensor/sensorAx"; //Mosquitto mqtt topic string
    char digit_char = '0' + ((sensor->uart_rx.address & mask) >> 12); 
    topic_str[14] = digit_char;
    int msg_id = esp_mqtt_client_publish(client,(const char *) topic_str, (const char *) &(sensor->send),sizeof(mqtt_data),0,0);
    ESP_LOGI(TAG2,"Published Addr: %i IR val: %i Status: %i msg_id: %d",(sensor->uart_rx.address), (sensor->send.ir_msg),(sensor->send.status), msg_id);

}

