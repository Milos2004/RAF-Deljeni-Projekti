#include <stdio.h>
#include "DHT11.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

#define DHT11_GPIO GPIO_NUM_16

static const char *TAG = "DHT11";
static portMUX_TYPE dht_spinlock = portMUX_INITIALIZER_UNLOCKED;

static int wait_for_state(int state, int timeout_us)
{
    int us = 0;
    while (gpio_get_level(DHT11_GPIO) != state) {
        if (us >= timeout_us) {
            return -1;
        }
        ets_delay_us(1);
        us++;
    }
    return us;
}

esp_err_t dht11_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << DHT11_GPIO,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&config);
    gpio_set_level(DHT11_GPIO, 1);
    return ESP_OK;
}

esp_err_t dht11_read(int *humidity, int *temperature)
{
    uint8_t data[5] = {0};

    // Start signal (van kritične sekcije jer traje 20ms)
    gpio_set_direction(DHT11_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(DHT11_GPIO, 0);
    ets_delay_us(20000);
    gpio_set_level(DHT11_GPIO, 1);
    ets_delay_us(30);

    gpio_set_direction(DHT11_GPIO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(DHT11_GPIO, GPIO_PULLUP_ONLY);

    // Ulazak u kritičnu sekciju da FreeRTOS ne bi poremetio tajming
    portENTER_CRITICAL(&dht_spinlock);

    if (wait_for_state(0, 100) < 0) {
        portEXIT_CRITICAL(&dht_spinlock);
        ESP_LOGE(TAG, "Timeout 1: Senzor ne odgovara (proveri pin/napajanje)");
        return ESP_ERR_TIMEOUT;
    }
    if (wait_for_state(1, 100) < 0) {
        portEXIT_CRITICAL(&dht_spinlock);
        ESP_LOGE(TAG, "Timeout 2: Nema HIGH odziva senzora");
        return ESP_ERR_TIMEOUT;
    }
    if (wait_for_state(0, 100) < 0) {
        portEXIT_CRITICAL(&dht_spinlock);
        ESP_LOGE(TAG, "Timeout 3: Senzor ne zapocinje slanje podataka");
        return ESP_ERR_TIMEOUT;
    }

    for (int i = 0; i < 40; i++) {
        if (wait_for_state(1, 70) < 0) {
            portEXIT_CRITICAL(&dht_spinlock);
            ESP_LOGE(TAG, "Timeout na bitu %d (cekanje HIGH)", i);
            return ESP_ERR_TIMEOUT;
        }

        int duration = wait_for_state(0, 100);
        if (duration < 0) {
            portEXIT_CRITICAL(&dht_spinlock);
            //ESP_LOGE(TAG, "Timeout na bitu %d (cekanje LOW)", i);
            return ESP_ERR_TIMEOUT;
        }

        if (duration > 50) {
            data[i / 8] |= (1 << (7 - (i % 8)));
        }
    }

    portEXIT_CRITICAL(&dht_spinlock);

    if (data[4] != ((data[0] + data[1] + data[2] + data[3]) & 0xFF)) {
        ESP_LOGE(TAG, "Greska u Checksum-u! Primljeno: %02X %02X %02X %02X (CRC: %02X)",
                 data[0], data[1], data[2], data[3], data[4]);
        return ESP_ERR_INVALID_CRC;
    }

    *humidity = data[0];
    *temperature = data[2];

    return ESP_OK;
}
