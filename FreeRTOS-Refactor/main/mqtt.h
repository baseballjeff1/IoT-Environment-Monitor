#ifndef MQTT_H
#define MQTT_H

#include "esp_log.h"
#include "mqtt_client.h"

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define THING_NAME "ESP32_BME280"

esp_err_t mqtt_app_start(esp_mqtt_client_handle_t *client);

#endif