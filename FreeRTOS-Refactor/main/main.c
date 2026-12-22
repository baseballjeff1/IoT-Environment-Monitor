#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <secrets.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "esp_wifi.h"
#include "mqtt_client.h"

#define SENSOR_PERIOD_MS 1000
#define SENSOR_QUEUE_LENGTH 5
#define TASK_STACK_SIZE 4096
#define THINGNAME "ESP32_BME280"

static const char *TAG = "UTILITY_MONITOR";

typedef struct { // struct holding all 3 sensor readings
    float temperature;
    float pressure;
    float humidity;
} sensor_data_t;


static QueueHandle_t sensor_queue = NULL; // queue to hold sensor data readings

static EventGroupHandle_t system_events = NULL;

static esp_mqtt_client_handle_t mqtt_client = NULL;

#define WIFI_CONNECTED_BIT BIT0
#define MQTT_CONNECTED_BIT BIT1

static void 

// Application entry point
void app_main(void)
{
    // ESP_LOGI(TAG, "Starting FreeRTOS application");
    // configure_led();

    // xTaskCreate(
    //     task1,          // Task function
    //     "Task1",        // Task name
    //     2048,           // Stack size in bytes
    //     NULL,           // Parameters
    //     5,              // Priority
    //     NULL            // Task handle
    // );

    // xTaskCreate(
    //     task2,
    //     "Task2",
    //     2048,
    //     NULL,
    //     1,
    //     NULL
    // );
}
