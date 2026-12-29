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

void read_bme280_data(void *pvParameters) {
    bme280_t *sensor = (bme280_t *)pvParameters;

    while(1) {
        bme280_ctrl_meas(sensor);
        bme280_read_raw(sensor);
        bme280_calibrate(sensor, &sensor->data);

        printf("Temperature: %.2f C\n", sensor->data.temperature);
        printf("Humidity: %.2f %%\n", sensor->data.humidity);
        printf("Pressure: %.2f hPa\n", sensor->data.pressure);

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

// Application entry point
void app_main(void)
{
    static bme280_t sensor = {0};
    ESP_LOGI(TAG, "Starting SPI sensor task");
    bme280_init(&sensor);
    bme280_configure(&sensor);
    ESP_LOGI(TAG, "BME280 sensor initialized and configured over SPI");

    xTaskCreate(read_bme280_data, "read_bme280_data", TASK_STACK_SIZE, &sensor, 1, NULL);
}