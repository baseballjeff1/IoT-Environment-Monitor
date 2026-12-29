#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <secrets.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "bme280.c"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "esp_wifi.h"
#include "mqtt_client.h"

#define SENSOR_PERIOD_MS 1000 * 60 // Polling rate of one sample/minute
#define SENSOR_QUEUE_LENGTH 5
#define TASK_STACK_SIZE 2048
#define THINGNAME "ESP32_BME280"

#define WIFI_CONNECTED_BIT BIT0
#define MQTT_CONNECTED_BIT BIT1

static const char *TAG = "MAIN";

static bme280_t sensor = {0}; // BME280 object
static QueueHandle_t sensor_queue = NULL; // queue to hold sensor data readings

static EventGroupHandle_t system_events = NULL;

static esp_mqtt_client_handle_t mqtt_client = NULL;


void measure_bme280(void *pvParameters) {
    while(1) {
        bme280_ctrl_meas(&sensor);
        bme280_read_raw(&sensor);
        bme280_calibrate(&sensor, &sensor.data);

        printf("Temperature: %.2f C\n", sensor.data.temperature);
        printf("Humidity: %.2f %%\n", sensor.data.humidity);
        printf("Pressure: %.2f hPa\n", sensor.data.pressure);

        if (xQueueSend(sensor_queue, &sensor.data, 0) != pdPASS) {
            ESP_LOGW(TAG, "Sensor queue full");
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS / 6));
    }
}

void read_data(void *pvParameters) {
    bme280_data_t measured = {0};

    while(1) {
        if (xQueueReceive(sensor_queue, &measured, portMAX_DELAY) == pdPASS) {

            printf("Read Temperature: %.2f C\n", measured.temperature);
            printf("Read Humidity: %.2f %%\n", measured.humidity);
            printf("Read Pressure: %.2f hPa\n", measured.pressure);
        }
    }
}

// Application entry point
void app_main(void)
{
    ESP_LOGI(TAG, "Starting SPI sensor task");
    bme280_init(&sensor);
    bme280_configure(&sensor);
    ESP_LOGI(TAG, "BME280 sensor initialized and configured over SPI");

    // Queue handle to hold 5 data readings from bme280 sensor
    sensor_queue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(bme280_data_t));

    xTaskCreate(measure_bme280, "Sensor Task", TASK_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(read_data, "Queue Read", TASK_STACK_SIZE, NULL, 2, NULL);
}