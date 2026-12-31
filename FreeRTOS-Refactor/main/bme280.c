#include "bme280.h"

static const char *BME_TAG = "BME280";

// Calibration parameters for BME280 as global variables
uint16_t dig_T1, dig_P1;
int16_t dig_T2, dig_T3, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
uint8_t dig_H1, dig_H3;
int16_t dig_H2, dig_H4, dig_H5;
int8_t dig_H6;

// Variable to hold fine temperature value for pressure and humidity compensation
int32_t t_fine;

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

    // initialize trimmer parameter configurations
    _init_trimmers(sensor);
    ESP_LOGI(BME_TAG, "Logged trimmer values for ADC configuration!");

    return ESP_OK;
}

static uint16_t _read_u16_le(const uint8_t *data) {
    return ((uint16_t)data[1] << 8) | data[0];
}

static int16_t _sign_extend_12(uint16_t raw) {
    raw &= 0x0FFF;

    if (raw & 0x0800) {
        return (int16_t)((int32_t)raw - 4096);
    }

    return (int16_t)raw;
}

void _init_trimmers(bme280_t *sensor) {
    // reads all compensation parameters for ADC conversion and stores them into global variables
    // This function should be called after initializing the sensor
    uint8_t calib_tp[26] = {0}; // buffer for temp and pres values and dig_H1
    uint8_t calib_h[7] = {0}; // buffer for humidity values

    bme280_read(sensor, 0x88, &calib_tp[0], 26);
    bme280_read(sensor, 0xE1, &calib_h[0], 7);

    // Temperature calibration
    dig_T1 = _read_u16_le(&calib_tp[0]);
    dig_T2 = (int16_t)_read_u16_le(&calib_tp[2]);
    dig_T3 = (int16_t)_read_u16_le(&calib_tp[4]);

    // Pressure calibration
    dig_P1 = _read_u16_le(&calib_tp[6]);
    dig_P2 = (int16_t)_read_u16_le(&calib_tp[8]);
    dig_P3 = (int16_t)_read_u16_le(&calib_tp[10]);
    dig_P4 = (int16_t)_read_u16_le(&calib_tp[12]);
    dig_P5 = (int16_t)_read_u16_le(&calib_tp[14]);
    dig_P6 = (int16_t)_read_u16_le(&calib_tp[16]);
    dig_P7 = (int16_t)_read_u16_le(&calib_tp[18]);
    dig_P8 = (int16_t)_read_u16_le(&calib_tp[20]);
    dig_P9 = (int16_t)_read_u16_le(&calib_tp[22]);

    // Humidity calibration
    dig_H1 = calib_tp[25];

    dig_H2 = (int16_t)_read_u16_le(&calib_h[0]);
    dig_H3 = calib_h[2];
    
    uint16_t raw_H4 = ((uint16_t)calib_h[3] << 4) | (calib_h[4] & 0x0F);
    uint16_t raw_H5 = ((uint16_t)calib_h[5] << 4) | (calib_h[4] >> 4);
    dig_H4 = _sign_extend_12(raw_H4);
    dig_H5 = _sign_extend_12(raw_H5);
    
    dig_H6 = (int8_t)calib_h[6];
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

    ret = bme280_write(sensor, CTRL_HUM, OSRS_H); // writes humidity sensor settings
    ESP_ERROR_CHECK(ret);

    ret = bme280_write(sensor, CONFIG, FILTER); // writes configuration settings
    ESP_ERROR_CHECK(ret);

    ret = bme280_write(sensor, CTRL_MEAS, OSRS_T | OSRS_P | MODE); // writes temperature and humidity sensor settings
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(BME_TAG, "BME280 sensor configured!");

    return ESP_OK;
}

esp_err_t bme280_ctrl_meas(bme280_t *sensor) {
    // In forced mode, a write to CTRL_MEAS is required for the sensor to take another measurement
    esp_err_t ret;

    ret = bme280_write(sensor, CTRL_MEAS, OSRS_T | OSRS_P | MODE);
    ESP_ERROR_CHECK(ret);

    return ESP_OK;
}

esp_err_t bme280_read_raw(bme280_t *sensor) {
    return bme280_read(sensor, PRESS, &sensor->reg_data[0], 8); // reads all 8 registers for temperature, humidity, and pressure
                                                         // starts from PRESS reg and reads MSB, LSB, and XLSB for all
}

esp_err_t bme280_calibrate(bme280_t *sensor, bme280_data_t *data) {
    uint32_t adc_P = (sensor->reg_data[0] << 12) | (sensor->reg_data[1] << 4) | (sensor->reg_data[2] >> 4); // 20-bit raw temperature value
    uint32_t adc_T = (sensor->reg_data[3] << 12) | (sensor->reg_data[4] << 4) | (sensor->reg_data[5] >> 4); // 20-bit raw pressure value
    uint32_t adc_H = (sensor->reg_data[6] << 8) | sensor->reg_data[7]; // 16-bit raw humidity value

    // Convert first, multiply by 100, truncate, then divide by 100
    data->temperature = _compensate_T_int32((int32_t)adc_T) / 100.0f;
    data->pressure    = _compensate_P_int64((int32_t)adc_P) / (256.0f * 100.0f);
    data->humidity    = _compensate_H_int32((int32_t)adc_H) / 1024.0f;

    return ESP_OK;
}

int32_t _compensate_T_int32(int32_t adc_T) {
    // Returns temperature in DegC, resolution is 0.01 DegC. Output value of "5123" equals 51.23 DegC.
    int32_t var1, var2, T;
    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) *
        ((int32_t)dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

uint32_t _compensate_P_int64(int32_t adc_P) {
    // Returns pressure in Pa as unsigned 32 bit integer in Q24.8 format
    int64_t var1, var2, p;
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dig_P6;
    var2 = var2 + ((var1 * (int64_t)dig_P5) << 17);
    var2 = var2 + (((int64_t)dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)dig_P3) >> 8) + ((var1 * (int64_t)dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dig_P1) >> 33;
    if (var1 == 0)
        return 0; // avoid exception caused by division by zero

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7) << 4);
    return (uint32_t)p;
}

uint32_t _compensate_H_int32(int32_t adc_H) {
    // Returns humidity in %RH as unsigned 32 bit integer in Q22.10 format
    int32_t v_x1_u32r;

    v_x1_u32r = (t_fine - ((int32_t)76800));

    v_x1_u32r = (((((adc_H << 14) - (((int32_t)dig_H4) << 20) - (((int32_t)dig_H5) *
        v_x1_u32r)) + ((int32_t)16384)) >> 15) * (((((((v_x1_u32r *
        ((int32_t)dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)dig_H3)) >> 11) +
        ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * ((int32_t)dig_H2) +
        8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) *
        ((int32_t)dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    return (uint32_t)(v_x1_u32r >> 12);
}