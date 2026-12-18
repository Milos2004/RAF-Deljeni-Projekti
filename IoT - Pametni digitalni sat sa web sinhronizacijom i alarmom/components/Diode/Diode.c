#include <stdio.h>
#include "Diode.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define LED_RED     GPIO_NUM_6
#define LED_BLUE    GPIO_NUM_15
#define LED_GREEN   GPIO_NUM_7

static const char *TAG = "DIODE";

esp_err_t diode_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << LED_RED) |
                        (1ULL << LED_GREEN) |
                        (1ULL << LED_BLUE),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&config);
    diode_off(); // Početno stanje: Isključeno (0)
    return ESP_OK;
}

esp_err_t diode_set_color(bool red, bool green, bool blue)
{
    gpio_set_level(LED_RED, red ? 1 : 0);
    gpio_set_level(LED_GREEN, green ? 1 : 0);
    gpio_set_level(LED_BLUE, blue ? 1 : 0);

    return ESP_OK;
}

esp_err_t diode_off(void)
{
    return diode_set_color(false, false, false); // Gasi sve diode (0)
}