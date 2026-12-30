#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "esp_log.h"
#include "esp_sntp.h"
#include "nvs_flash.h"

#include "wifi_manager.h"
#include "OLED.h"
#include "LightSensor.h"
#include "Buzzer.h"
#include "DHT11.h"
#include "Diode.h"
#include "MQ7.h"

#include "http_client.h"
#include "services.h"
#include "mqtt_manager.h"

static const char *TAG = "SMART_CLOCK";

#define TEMP_THRESHOLD 30.0f
#define ENCODER_STEPS_PER_REV 20

// Struktura za deljene podatke između taskova
typedef struct {
    float temperature;
    int humidity;
    bool dht_valid;
    int light_val;
    int mq7_val;
} system_state_t;

static system_state_t sys_state = {
    .temperature = 0.0f,
    .humidity = 0,
    .dht_valid = false,
    .light_val = 0,
    .mq7_val = 1
};

static SemaphoreHandle_t state_mutex = NULL;

const char *menu_titles[] = {
    "Vreme",
    "Temperatura",
    "Vlaznost",
    "Osvetljenje",
    "CO2"
};
const int total_items = 5;

static void init_sntp_time(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();

    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_setservername(1, "time.google.com");
    esp_sntp_init();
}

// 1. TASK: Čitanje DHT11 senzora i kontrola alarma (svake 3 sekunde)
void dht_task(void *pvParameters)
{
    (void)pvParameters;
    int fail_count = 0;

    // Kratak mir posle napajanja/reseta pre prvog start impulsa
    vTaskDelay(pdMS_TO_TICKS(1500));

    while (1) {
        int hum = 0, temp = 0;

        esp_err_t res = dht11_read(&hum, &temp);
        if (res == ESP_ERR_TIMEOUT) {
            vTaskDelay(pdMS_TO_TICKS(1500));
            res = dht11_read(&hum, &temp);
        }

        if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            if (res == ESP_OK) {
                fail_count = 0;
                sys_state.temperature = (float)temp;
                sys_state.humidity = hum;
                sys_state.dht_valid = true;

                ESP_LOGI(TAG, "DHT11 -> Temperatura: %.1f C, Vlaznost: %d%%",
                         sys_state.temperature, sys_state.humidity);
            } else {
                fail_count++;
                if (fail_count >= 3) {
                    sys_state.dht_valid = false;
                    ESP_LOGW(TAG, "DHT11 ne odgovara (%d uzastopnih gresaka)", fail_count);
                }
            }

            if (sys_state.dht_valid && sys_state.temperature >= TEMP_THRESHOLD) {
                buzzer_on();
                ESP_LOGW(TAG, "ALARM! Temperatura: %.1f C", sys_state.temperature);
            } else {
                buzzer_off();
            }

            xSemaphoreGive(state_mutex);
        } else {
            ESP_LOGW(TAG, "dht_task nije uspeo da uzme state_mutex");
        }

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

// 2. TASK: Čitanje senzora svetlosti, MQ7 i kontrola LED dioda (svakih 200 ms)
void light_task(void *pvParameters)
{
    while (1) {
        int light = light_sensor_read();
        int mq7 = mq7_read();

        if (xSemaphoreTake(state_mutex, portMAX_DELAY) == pdTRUE) {
            sys_state.light_val = light;
            sys_state.mq7_val = mq7;
            xSemaphoreGive(state_mutex);
        }

        if (light == 0) {
            diode_set_color(false, true, false); // Zelena
        } else {
            diode_set_color(false, false, true); // Plava
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

// 3. TASK: Enkoder i osvežavanje OLED ekrana (svakih 20 ms)
void ui_task(void *pvParameters)
{
    int current_index = 0;
    int last_index = -1;
    int encoder_steps = 0; // Ukupna pozicija u koracima (0 do 19)
    char buffer[30];

    // Koliko koraka enkodera pripada jednoj opciji (20 / 5 = 4 koraka = 72 stepena)
    const int steps_per_item = ENCODER_STEPS_PER_REV / total_items;

    oled_clear();
    oled_display_text(0, "SMART SAT");

    while (1) {
        int enc = oled_read_encoder();

        if (enc != 0) {
            // Održavamo poziciju unutar jednog punog kruga (0 .. ENCODER_STEPS_PER_REV - 1)
            encoder_steps = (encoder_steps + enc + ENCODER_STEPS_PER_REV) % ENCODER_STEPS_PER_REV;

            // Svaka opcija zauzima jednak ugao kruga (360° / 5 = 72°)
            current_index = encoder_steps / steps_per_item;

            if (current_index != last_index) {
                ESP_LOGI(TAG, "Izabran meni: %s (korak %d/%d)",
                         menu_titles[current_index], encoder_steps, ENCODER_STEPS_PER_REV);
            }
        }

        if (current_index != last_index) {
            oled_clear();
            oled_display_text(0, "SMART SAT");
            last_index = current_index;
        }

        oled_display_text(2, menu_titles[current_index]);

        // Preuzimanje trenutnih vrednosti senzora pod mutex-om
        system_state_t local_state;
        if (xSemaphoreTake(state_mutex, portMAX_DELAY) == pdTRUE) {
            local_state = sys_state;
            xSemaphoreGive(state_mutex);
        }

        if (current_index == 0) {
            time_t now = 0;
            struct tm timeinfo = {0};
            time(&now);
            localtime_r(&now, &timeinfo);

            if (timeinfo.tm_year >= (2025 - 1900)) {
                snprintf(buffer, sizeof(buffer), "Vreme: %02d:%02d:%02d",
                         timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
            } else {
                snprintf(buffer, sizeof(buffer), "Vreme: SYNC... ");
            }
        } else if (current_index == 1) {
            if (local_state.dht_valid) {
                snprintf(buffer, sizeof(buffer), "Temp: %.1f C", local_state.temperature);
            } else {
                snprintf(buffer, sizeof(buffer), "DHT11 ERROR   ");
            }
        } else if (current_index == 2) {
            if (local_state.dht_valid) {
                snprintf(buffer, sizeof(buffer), "Vlaznost: %d%%", local_state.humidity);
            } else {
                snprintf(buffer, sizeof(buffer), "DHT11 ERROR   ");
            }
        } else if (current_index == 3) {
            if (local_state.light_val == 0) {
                snprintf(buffer, sizeof(buffer), "Svetlo: Visoko ");
            } else {
                snprintf(buffer, sizeof(buffer), "Svetlo: Nisko");
            }
        } else if (current_index == 4) {
            if (local_state.mq7_val >= 0) {
                snprintf(buffer, sizeof(buffer), "CO2: %d ppm   ", local_state.mq7_val);
            } else {
                snprintf(buffer, sizeof(buffer), "MQ7 ERROR     ");
            }
        }

        oled_display_text(4, buffer);

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// 4. TASK: Slanje podataka na backend svakih 1 sekundu
void http_task(void *pvParameters)
{
    (void)pvParameters;

    while (1) {

        if (wifi_manager_is_connected()) {

            system_state_t local_state;

            if (xSemaphoreTake(state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {

                local_state = sys_state;
                xSemaphoreGive(state_mutex);

                esp_err_t err = send_data(
                    local_state.temperature,
                    local_state.humidity,
                    local_state.dht_valid,
                    local_state.light_val,
                    local_state.mq7_val
                );

                if (err == ESP_OK) {
                    ESP_LOGI(TAG, "Podaci su uspesno poslati na server.");
                } else {
                    ESP_LOGE(TAG, "Slanje podataka nije uspelo: %s",
                             esp_err_to_name(err));
                }

            } else {
                ESP_LOGW(TAG, "http_task nije uspeo da uzme state_mutex");
            }

        } else {
            ESP_LOGW(TAG, "Wi-Fi nije povezan. Podaci nisu poslati.");
        }

        // Cekanje 1 sekundu nakon zavrsetka slanja
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    // 1. NVS inicijalizacija
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Mutex
    state_mutex = xSemaphoreCreateMutex();
    if (state_mutex == NULL) {
        ESP_LOGE(TAG, "Greska pri kreiranju mutex-a!");
        return;
    }

    // 3. Drajveri
    oled_init();
    oled_clear();
    light_sensor_init();
    buzzer_init();
    dht11_init();
    diode_init();
    mq7_init();

    // 4. Wi-Fi + SNTP + MQTT sa ispisom tačne greške
    esp_err_t w_init = wifi_manager_init();
    esp_err_t w_start = (w_init == ESP_OK) ? wifi_manager_start() : w_init;
    if (w_init == ESP_OK && w_start == ESP_OK) {
        if (wifi_manager_wait_connected(15000) == ESP_OK) {
            init_sntp_time();
        } else {
            ESP_LOGW(TAG, "Hotspot nije povezan za 15s; pokrecem SNTP u pozadini");
            init_sntp_time();
        }
    } else {
        ESP_LOGE(TAG, "wifi_manager greska: init=%s, start=%s",
                 esp_err_to_name(w_init), esp_err_to_name(w_start));
    }

    // Pokretanje MQTT klijenta
    esp_err_t m_init = mqtt_manager_init();
    if (m_init == ESP_OK) {
        esp_err_t m_start = mqtt_manager_start();
        if (m_start == ESP_OK) {
            ESP_LOGI(TAG, "MQTT klijent je pokrenut.");
        } else {
            ESP_LOGE(TAG, "mqtt_manager_start greska: %s", esp_err_to_name(m_start));
        }
    } else {
        ESP_LOGE(TAG, "mqtt_manager_init greska: %s", esp_err_to_name(m_init));
    }

    // 5. Tek na kraju taskovi (i dht_task zakucan na core 1)
    xTaskCreatePinnedToCore(dht_task,   "dht_task",   4096, NULL, 2, NULL, 1);
    xTaskCreatePinnedToCore(light_task, "light_task", 2048, NULL, 3, NULL, 0);
    xTaskCreatePinnedToCore(ui_task,    "ui_task",    4096, NULL, 5, NULL, 0);
    xTaskCreatePinnedToCore(http_task,  "http_task",  8192, NULL, 4, NULL, 0);
}