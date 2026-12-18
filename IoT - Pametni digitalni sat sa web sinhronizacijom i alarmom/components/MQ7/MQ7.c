#include "MQ7.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define MQ7_ADC_CHANNEL ADC_CHANNEL_0 // GPIO_NUM_1 na ESP32-S3

static const char *TAG = "MQ7";
static adc_oneshot_unit_handle_t adc1_handle = NULL;

void mq7_init(void)
{
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };
    if (adc_oneshot_new_unit(&init_config, &adc1_handle) != ESP_OK) {
        ESP_LOGE(TAG, "Greska pri inicijalizaciji ADC jedinice!");
        return;
    }

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12, // Pun opseg 0 - 3.3V
    };
    if (adc_oneshot_config_channel(adc1_handle, MQ7_ADC_CHANNEL, &config) == ESP_OK) {
        ESP_LOGI(TAG, "MQ7 (A0) uspesno inicijalizovan!");
    }
}

int mq7_read(void)
{
    if (adc1_handle == NULL) return -1;

    int sum = 0;
    int valid_samples = 0;

    // Uzimanje 10 uzoraka radi stabilnijeg očitavanja
    for (int i = 0; i < 10; i++) {
        int raw = 0;
        if (adc_oneshot_read(adc1_handle, MQ7_ADC_CHANNEL, &raw) == ESP_OK) {
            sum += raw;
            valid_samples++;
        }
    }

    if (valid_samples == 0) return -1;

    int avg_raw = sum / valid_samples;

    // Mapiranje 12-bitne ADC vrednosti (0 - 4095) u okvirni ppm opseg (20 - 2000 ppm)
    int ppm = 20 + (avg_raw * 1980) / 4095;
    return ppm;
}