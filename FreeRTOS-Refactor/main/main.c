#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "bme280.h"
#include "wifi.h"
#include "mqtt.h"

#define SENSOR_PERIOD_MS 1000 * 60 // Polling rate of one sample/minute
#define SENSOR_QUEUE_LENGTH 5
#define TASK_STACK_SIZE 2048

static const char *TAG = "MAIN";

static bme280_t sensor = {0}; // BME280 object

static QueueHandle_t sensor_queue; // Queue handle to hold 5 data readings from bme280 sensor

static esp_mqtt_client_handle_t client; // MQTT client handle for IoT connection

// FreeRTOS event group to handle task requirements for starting polling and cloud sharing. 4 bits for different functions
static EventGroupHandle_t system_events;
#define WIFI_CONNECT_BIT BIT0
#define MQTT_BIT BIT1
#define SPI_CONFIG_BIT BIT2
#define SYSTEM_READY_BIT BIT3


void wifi_connect(void *pvParameters) {
    //Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    if (CONFIG_LOG_MAXIMUM_LEVEL > CONFIG_LOG_DEFAULT_LEVEL) {
        /* If you only want to open more logs in the wifi module, you need to make the max level greater than the default level,
         * and call esp_log_level_set() before esp_wifi_init() to improve the log level of the wifi module. */
        esp_log_level_set("wifi", CONFIG_LOG_MAXIMUM_LEVEL);
    }

    ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");

    esp_log_level_set("wifi", ESP_LOG_WARN);
    esp_log_level_set("wifi_init", ESP_LOG_WARN);
    wifi_init_sta();

    xEventGroupSetBits(system_events, WIFI_CONNECT_BIT);
    vTaskDelete(NULL); // Ending one-shot tasks with vTaskDelete to delete all allocated resource memory
}

void bme280_spi_init(void *pvParameters) {
    // task to initialize spi bus and add bme280 sensor device
    esp_err_t ret;

    ret = bme280_init(&sensor);
    ESP_ERROR_CHECK(ret);

    ret = bme280_configure(&sensor);
    ESP_ERROR_CHECK(ret);

    xEventGroupSetBits(system_events, SPI_CONFIG_BIT);
    vTaskDelete(NULL);
}

void mqtt_connect(void *pvParameters) {
    // task to establish MQTT connection to AWS IoT Core. Waits for WiFi event to complete first
    EventBits_t bits = xEventGroupWaitBits(system_events, WIFI_CONNECT_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    esp_err_t ret;
    ret = mqtt_app_start(&client);
    ESP_ERROR_CHECK(ret);

    xEventGroupSetBits(system_events, MQTT_BIT);
    vTaskDelete(NULL);
}

void bme280_measure(void *pvParameters) {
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

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

void read_data(void *pvParameters) {
    while(1) {
        if (xQueueReceive(sensor_queue, &sensor.data, portMAX_DELAY) == pdPASS) {

            printf("Read Temperature: %.2f C\n", sensor.data.temperature);
            printf("Read Humidity: %.2f %%\n", sensor.data.humidity);
            printf("Read Pressure: %.2f hPa\n", sensor.data.pressure);
        }
    }
}

// Application entry point
void app_main(void)
{
    sensor_queue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(bme280_data_t));
    system_events = xEventGroupCreate();

    // xTaskCreate(measure_bme280, "Sensor Task", TASK_STACK_SIZE, NULL, 1, NULL);
    // xTaskCreate(read_data, "Queue Read", TASK_STACK_SIZE, NULL, 2, NULL);

    xTaskCreate(wifi_connect, "WiFi connect", TASK_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(mqtt_connect, "MQTT connect", TASK_STACK_SIZE, NULL, 1, NULL);
}