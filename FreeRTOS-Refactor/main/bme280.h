#ifndef BME280_H
#define BME280_H

#include "esp_err.h"
#include <stdint.h>
#include "esp_log.h"
#include <string.h>

#include "driver/spi_master.h"
#include "driver/spi_slave.h"

#define PIN_NUM_MOSI 23
#define PIN_NUM_MISO 19
#define PIN_NUM_CLK 18
#define PIN_NUM_CS 5

#define CTRL_HUM 0xF2 // Humidity control register
#define OSRS_H 0x01 // Humidity oversampling x1

#define CTRL_MEAS 0xF4 // Measurement control register
#define OSRS_T 0x20 // Temperature oversampling x1
#define OSRS_P 0x04 // Pressure oversampling x1
#define MODE 0x01 // Forced mode

#define CONFIG 0xF5 // Configuration register
#define FILTER 0x00 // Filter off

#define PRESS 0xF7 // Pressure register
#define TEMP 0xFA // Temperature register
#define HUM 0xFD // Humidity register

#define SPI_HOST_USED   SPI2_HOST

typedef struct { // struct to hold sensor data readings
    float temperature;
    float humidity;
    float pressure;
} bme280_data_t;

typedef struct { // struct to hold bme280 SPI handle and raw data readings
    spi_device_handle_t spi;
    uint8_t reg_data[8]; // buffer to hold register data for temperature, humidity, and pressure
                         // [0-3] = temperature, [3-5] = pressure, [6-7] = humidity
    bme280_data_t data; // struct to hold calibrated sensor readings
} bme280_t;

// Initialize the BME280 sensor
esp_err_t bme280_init(bme280_t *sensor);
void _init_trimmers(bme280_t *sensor);
static uint16_t _read_u16_le(const uint8_t *data);
static int16_t _sign_extend_12(uint16_t raw);

// Read sensor measurements
esp_err_t bme280_read(bme280_t *sensor, uint8_t reg, uint8_t *data, size_t len);

// Write to a BME280 register
esp_err_t bme280_write(bme280_t *sensor, uint8_t reg, uint8_t value);

// Configure the BME280 sensor and CTRL_MEAS write
esp_err_t bme280_configure(bme280_t *sensor);
esp_err_t bme280_ctrl_meas(bme280_t *sensor);

// Read raw sensor data (temperature, humidity, pressure)
esp_err_t bme280_read_raw(bme280_t *sensor);

// Callibrate the register readings into ADC values and convert to float
esp_err_t bme280_calibrate(bme280_t *sensor, bme280_data_t *data);

// Compensation helper functions for ADC conversion to float values
int32_t _compensate_T_int32(int32_t adc_T);
uint32_t _compensate_P_int64(int32_t adc_P);
uint32_t _compensate_H_int32(int32_t adc_H);

#endif