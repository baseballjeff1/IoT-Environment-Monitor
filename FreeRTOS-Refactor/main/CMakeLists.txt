idf_component_register(
    SRCS 
    "main.c"
    "bme280.c"
    "wifi.c"
    INCLUDE_DIRS "."
    REQUIRES
        mqtt
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        esp_driver_spi
        esp_common
)