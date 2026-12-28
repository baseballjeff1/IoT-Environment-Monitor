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

#define SENSOR_PERIOD_MS 5000
#define SENSOR_QUEUE_LENGTH 5
#define TASK_STACK_SIZE 2048
#define THINGNAME "ESP32_BME280"

static const char *TAG = "MAIN";

static QueueHandle_t sensor_queue = NULL; // queue to hold sensor data readings

static EventGroupHandle_t system_events = NULL;

static esp_mqtt_client_handle_t mqtt_client = NULL;

static spi_device_handle_t bme280_spi;


#define WIFI_CONNECTED_BIT BIT0
#define MQTT_CONNECTED_BIT BIT1

// void sensor_task(void *pvParameters)
// {
//     ESP_LOGI(TAG, "Starting SPI sensor task");

//     // Initialize sensor using SPI
//     esp_err_t ret = init_sensor_spi();

//     if (ret != ESP_OK) {
//         ESP_LOGE(TAG, "Failed to initialize SPI sensor");
//         vTaskDelete(NULL);
//     }

//     sensor_data_t sensor_data;

//     while (1)
//     {
//         // Read sensor measurements over SPI
//         ret = read_sensor_spi(&sensor_data);

//         if (ret == ESP_OK) {
//             ESP_LOGI(TAG,
//                      "Temperature: %.2f C | Humidity: %.2f %% | Pressure: %.2f hPa",
//                      sensor_data.temperature,
//                      sensor_data.humidity,
//                      sensor_data.pressure);
//         }
//         else {
//             ESP_LOGE(TAG, "Failed to read sensor over SPI");
//         }

//         vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
//     }
// }

// Application entry point
void app_main(void)
{
    bme280_t sensor = {0};
    bme280_init(&sensor);
    bme280_configure(&sensor);

    uint8_t chip_id = 0;
    bme280_read(&sensor, 0xD0, &chip_id, 1);
    ESP_LOGI(TAG, "BME280 Chip ID: 0x%02X", chip_id);

    bme280_read_raw(&sensor);
    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "Temperature Raw Data[%d]: 0x%02X", i, sensor.temp[i]);
    }

    for (int i = 0; i < 2; i++) {
        ESP_LOGI(TAG, "Humidity Raw Data[%d]: 0x%02X", i, sensor.hum[i]);
    }

    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "Pressure Raw Data[%d]: 0x%02X", i, sensor.pres[i]);
    }

    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "Reg Pressure Raw Data[%d]: 0x%02X", i, sensor.reg_data[i]);
    }

    for (int i = 3; i < 6; i++) {
        ESP_LOGI(TAG, "Reg Temperature Raw Data[%d]: 0x%02X", i, sensor.reg_data[i]);
    }

    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "Pressure Raw Data[%d]: 0x%02X", i, sensor.pres[i]);
    }
}
