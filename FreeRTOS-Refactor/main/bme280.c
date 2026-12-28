#include "bme280.h"

static const char *BME_TAG = "BME280";

// Calibration parameters for BME280 as global variables
uint16_t dig_T1;
int16_t dig_T2;
int16_t dig_T3;
uint16_t dig_P1;
int16_t dig_P2;
int16_t dig_P3;
int16_t dig_P4;
int16_t dig_P5;
int16_t dig_P6;
int16_t dig_P7;
int16_t dig_P8;
int16_t dig_P9;
uint8_t dig_H1;
int16_t dig_H2;
uint8_t dig_H3;
int16_t dig_H4;
int16_t dig_H5;
int8_t dig_H6;

esp_err_t bme280_init(bme280_t *sensor)
{
    esp_err_t ret;

    // Configure SPI bus
    ESP_LOGI(BME_TAG, "Initializing SPI bus for BME280");
    spi_bus_config_t bus_config = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32,
    };

    // Initialize SPI bus
    ret = spi_bus_initialize(SPI_HOST_USED, &bus_config, SPI_DMA_DISABLED);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(BME_TAG, "SPI bus initialized!");

    // Configure BME280 SPI device
    spi_device_interface_config_t device_config = {
        .clock_speed_hz = 1000 * 1000, // 1 MHz clock speed
        .mode = 0,
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 5,
    };

    // Attach BME280 to SPI bus
    ret = spi_bus_add_device(SPI_HOST_USED, &device_config, &sensor->spi);
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(BME_TAG, "SPI device attached!");

    return ESP_OK;
}

static uint16_t read_u16_le(const uint8_t *data)
{
    return ((uint16_t)data[1] << 8) | data[0];
}

void init_trimmers(bme280_t *sensor) {
    // reads all compensation parameters for ADC conversion and stores them into global variables
    // This function should be called after initializing the sensor
    uint8_t callib_tp[26] = {0}; // buffer for temp and pres values and dig_H1
    uint8_t callib_h[7] = {0}; // buffer for humidity values

    bme280_read(sensor, 0x88, &callib_tp, 26);
    bme280_read(sensor, 0xE1, &callib_h, 7);

    // Temperature calibration
    dig_T1 = read_u16_le(&calib_tp[0]);
    dig_T2 = (int16_t)read_u16_le(&calib_tp[2]);
    dig_T3 = (int16_t)read_u16_le(&calib_tp[4]);

    // Pressure calibration
    dig_P1 = read_u16_le(&calib_tp[6]);
    dig_P2 = (int16_t)read_u16_le(&calib_tp[8]);
    dig_P3 = (int16_t)read_u16_le(&calib_tp[10]);
    dig_P4 = (int16_t)read_u16_le(&calib_tp[12]);
    dig_P5 = (int16_t)read_u16_le(&calib_tp[14]);
    dig_P6 = (int16_t)read_u16_le(&calib_tp[16]);
    dig_P7 = (int16_t)read_u16_le(&calib_tp[18]);
    dig_P8 = (int16_t)read_u16_le(&calib_tp[20]);
    dig_P9 = (int16_t)read_u16_le(&calib_tp[22]);

    // Humidity calibration
    dig_H1 = calib_tp[25];
    
    dig_H2 = (int16_t)read_u16_le(&calib_h[0]);
    dig_H3 = calib_h[2];
    dig_H4 = (int16_t)((callib_h[3] << 4) | (callib_h[4] & 0x0F));
    dig_H5 = (int16_t)((callib_h[5] << 4) | (callib_h[4] & 0xF0));
    dig_H6 = (int8_t)callib_h[6];
}

esp_err_t bme280_write(bme280_t *sensor, uint8_t reg, uint8_t value) {
    uint8_t tx_data[2];

    // Mask MSB with 0 for writing
    tx_data[0] = reg & 0x7F;
    tx_data[1] = value;

    spi_transaction_t transaction = {
        .length = 16,
        .tx_buffer = tx_data,
    };

    return spi_device_transmit(
        sensor->spi,
        &transaction
    );
}

esp_err_t bme280_read(bme280_t *sensor, uint8_t reg, uint8_t *data, size_t len) {
    if (sensor == NULL || data == NULL ||
        len == 0 || len > 32) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx_data[33] = {0};
    uint8_t rx_data[33] = {0};

    // control byte masks MSB with 1 for reading
    tx_data[0] = reg | 0x80;

    spi_transaction_t transaction = {
        .length = (len + 1) * 8,
        .rxlength = (len + 1) * 8,
        .tx_buffer = &tx_data,
        .rx_buffer = &rx_data,
    };

    esp_err_t err = spi_device_transmit(sensor->spi, &transaction);

    if (err != ESP_OK) {
        return err;
    }

    // First byte in rx is a dummy value; second byte is real data
    memcpy(data, &rx_data[1], len);

    return ESP_OK;
}

esp_err_t bme280_configure(bme280_t *sensor) {
    esp_err_t ret;

    ret = bme280_write(sensor, CTRL_MEAS, OSRS_T | OSRS_P | MODE); // writes temperature and humidity sensor settings
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(BME_TAG, "BME280 configured with CTRL_MEAS: 0x%02X", OSRS_T | OSRS_P | MODE);

    ret = bme280_write(sensor, CTRL_HUM, OSRS_H); // writes humidity sensor settings
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(BME_TAG, "BME280 configured with CTRL_HUM: 0x%02X", OSRS_H);

    ret = bme280_write(sensor, CONFIG, FILTER); // writes configuration settings
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(BME_TAG, "BME280 configured with CONFIG: 0x%02X", FILTER);

    return ESP_OK;
}

esp_err_t bme280_read_raw(bme280_t *sensor) {
    bme280_read(sensor, PRESS, &sensor->reg_data[0], 8); // reads all 8 registers for temperature, humidity, and pressure
                                                         // starts from PRESS reg and reads MSB, LSB, and XLSB for all
    return ESP_OK;
}

esp_err_t bme280_callibrate(bme280_t *sensor, bme280_data_t *data) {
    uint32_t adc_T = (sensor->reg_data[0] << 12) | (sensor->reg_data[1] << 4) | (sensor->reg_data[2] >> 4); // 20-bit raw temperature value
    uint32_t adc_P = (sensor->reg_data[3] << 12) | (sensor->reg_data[4] << 4) | (sensor->reg_data[5] >> 4); // 20-bit raw pressure value
    uint32_t adc_H = (sensor->reg_data[6] << 8) | sensor->reg_data[7]; // 16-bit raw humidity value


}