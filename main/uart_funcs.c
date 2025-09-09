#include "uart_funcs.h"
#include "mqtt_funcs.h"
ESP_EVENT_DEFINE_BASE(UART_EVENT_BASE);

//UART event loop configuration
typedef enum{
    UART_EVENT_SEND = 2,
    UART_EVENT_RECEIVE = 1,
    UART_EVENT_ERROR = 0
} uart_event_id_t;

const int uart_num = ECHO_UART_PORT;
uart_config_t uart_config = {
    .baud_rate = BAUD_RATE,
    .data_bits = UART_DATA_8_BITS,
    .parity = UART_PARITY_DISABLE,
    .stop_bits = UART_STOP_BITS_1,
    .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    .rx_flow_ctrl_thresh = 122,
    .source_clk = UART_SCLK_DEFAULT,
};

esp_event_loop_args_t uartloopargs={
    .queue_size=10,
    .task_name="uart_task",
    .task_priority=ECHO_TASK_PRIO,
    .task_stack_size=ECHO_TASK_STACK_SIZE,
};

esp_event_loop_handle_t uartloophandle;

void echo_send(const int port, const uint8_t * data, uint8_t length)
{   
    uart_data * test = (uart_data *) data;
    ESP_LOGI(TAG3, ":\nAddress: 0x%04X Distance: %i", test->address, test->ir_msg);
    if (uart_write_bytes(port, data, length) != length) {
        ESP_LOGE(TAG3, "Send data critical failure.");
        //Uninstall and reinstall the uart driver.
        ESP_ERROR_CHECK(esp_event_post_to(
            uartloophandle,      
            UART_EVENT_BASE,    
            UART_EVENT_ERROR,   
            NULL,                 
            0,                    
            portMAX_DELAY));      
        abort();
    }
}

//FIX: delete later, binary for a:01100001 b:01100010 
void get_sensor_data(sensor_dev * sensor){
     //allocate the buffer for receiving uart data
    uint8_t* rxbuffer = (uint8_t*) malloc(BUF_SIZE);
    //wait until the sensor is free.
    while(!xSemaphoreTake(sensor->lock,portMAX_DELAY)){
        vTaskDelay(5/portTICK_PERIOD_MS);
    }
    //buffer struct
    uart_data rxstruct;
    //begin transmission by sending the data containing the sensors address
    echo_send(uart_num,(uint8_t *)&(sensor->uart_tx), 4);
    for(int i = 0; i < 20; ++i) {
        //receive the sensor data
        int len = uart_read_bytes(uart_num, rxbuffer, BUF_SIZE, PACKET_READ_TICS);
        //unpack the sensor data into the the buffer struct rxstruct.
        memcpy(&rxstruct, rxbuffer, sizeof(uart_data)); 
        if ((len == 4) && (rxstruct.ir_msg < 4000)) {
            //copy the struct in the sensor device.
            sensor->uart_rx = rxstruct;
            ESP_LOGI(TAG3, "Received %u bytes:\nAddress: 0x%04X Distance: %i", len,sensor->uart_rx.address, sensor->uart_rx.ir_msg);
            //mqtt_send(sensor);//TEST: comment for uart only.
            break;
        } 
        else{
            //If no data is received try again.
            echo_send(uart_num, (uint8_t *)&(sensor->uart_tx), 4);
            ESP_ERROR_CHECK(uart_wait_tx_done(uart_num, 10));
            vTaskDelay(10 / portTICK_PERIOD_MS);
        }
    }
    xSemaphoreGive(sensor->lock); 
    free(rxbuffer);
}


//FIX: add more event to handle reserve spot function.
void uart_event_handler(void *arg, esp_event_base_t event_base,
                              int32_t event_id, void *event_data)
{
    sensor_dev * sensor = (sensor_dev *)event_data; 

    switch (event_id) {
    case UART_EVENT_SEND:
        uart_data data = sensor->uart_tx; 
        echo_send(uart_num, (uint8_t *)&data, 4);
        ESP_LOGI(TAG3, "Sent msg");
        break;
    case UART_EVENT_RECEIVE:
        //pull sensor device struct from event_data
        get_sensor_data(sensor);
        ESP_LOGI(TAG3, "Received msg");
        break;
    case UART_EVENT_ERROR:
        ESP_LOGI(TAG3, "Error: restarting UART");
        if(uart_is_driver_installed(uart_num)){
            ESP_ERROR_CHECK(uart_driver_delete(uart_num));
        }
        uart_init();
        break;
    default:
        break;
    }
}

// An example of echo test with hardware flow control on UART
//FIX: change name to initialize function. delete unecessary lines.
void uart_init(void)
{
    // Set UART log level
    esp_log_level_set(TAG3, ESP_LOG_INFO);

    ESP_LOGI(TAG3, "Start RS485 application test and configure UART.");

    // Install UART driver (we don't need an event queue here)
    // In this example we don't even use a buffer for sending data.
    ESP_ERROR_CHECK(uart_driver_install(uart_num, BUF_SIZE * 2, 0, 0, NULL, 0));

    // Configure UART parameters
    ESP_ERROR_CHECK(uart_param_config(uart_num, &uart_config));

    ESP_LOGI(TAG3, "UART set pins, mode and install driver.");

    // Set UART pins as per settings
    ESP_ERROR_CHECK(uart_set_pin(uart_num, ECHO_TEST_TXD, ECHO_TEST_RXD, ECHO_TEST_RTS, ECHO_TEST_CTS));

    // Set RS485 half duplex mode
    ESP_ERROR_CHECK(uart_set_mode(uart_num, UART_MODE_RS485_HALF_DUPLEX));

    // Set read timeout of UART TOUT feature
    ESP_ERROR_CHECK(uart_set_rx_timeout(uart_num, ECHO_READ_TOUT));

    ESP_LOGI(TAG3, "UART start receive loop.\r");
    ESP_ERROR_CHECK(esp_event_loop_create(&uartloopargs,&uartloophandle));
    ESP_ERROR_CHECK(esp_event_handler_register_with(uartloophandle,UART_EVENT_BASE,ESP_EVENT_ANY_ID,uart_event_handler,NULL));
}


/*
Sends data to each sensor using a esp event loop.
*/
void uart_app(void *pvParameters){
    // while (!has_ip) {
    //      vTaskDelay(100 / portTICK_PERIOD_MS);
    // }
    //mqtt_initialize();
    int count = 0;
    uart_init();
    while(1){
        // echo_send(uart_num,(uint8_t *)&(Sensors[0].uart_tx), 4);
        
        if(count < 100){
            Sensors[0].uart_tx.ir_msg = reserved;
        }
        else if((count > 100) && (count < 200)){
            Sensors[0].uart_tx.ir_msg = cancel;
        }
        if(count > 200){
            count = 0;
        }
        count = count + 1;
        ESP_ERROR_CHECK(esp_event_post_to(
            uartloophandle,      
            UART_EVENT_BASE,    
            UART_EVENT_SEND,   
            &Sensors[0],                 
            sizeof(sensor_dev),                    
            portMAX_DELAY));  
        // for(int i = 0; i < numsensors; ++i){ //sensor device send loop
        //     ESP_ERROR_CHECK(esp_event_post_to(
        //         uartloophandle,      
        //         UART_EVENT_BASE,    
        //         UART_EVENT_RECEIVE,   
        //         &Sensors[i],                 
        //         sizeof(sensor_dev),                    
        //         portMAX_DELAY));  
        // }
        // vTaskDelay(100/portTICK_PERIOD_MS);
        ESP_LOGI(TAG3, "count : %i", count);
        vTaskDelay(100/portTICK_PERIOD_MS);
    }
}



