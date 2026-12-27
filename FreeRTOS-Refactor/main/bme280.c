#include "bme280.h"

static const char *BME_TAG = "BME280";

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
    // reads MSB, LSB, and XLSB for temperature, humidity, and pressure from the BME280 sensor
    bme280_read(sensor, TEMP, &sensor->temp[0], 3);
    bme280_read(sensor, HUM, &sensor->hum[0], 2);
    bme280_read(sensor, PRESS, &sensor->pres[0], 3);
    return ESP_OK;
}