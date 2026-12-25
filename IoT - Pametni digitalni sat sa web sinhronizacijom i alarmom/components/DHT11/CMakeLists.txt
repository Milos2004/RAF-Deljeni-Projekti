idf_component_register(
    SRCS "DHT11.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_timer esp_driver_gpio esp_driver_rmt freertos log
)
