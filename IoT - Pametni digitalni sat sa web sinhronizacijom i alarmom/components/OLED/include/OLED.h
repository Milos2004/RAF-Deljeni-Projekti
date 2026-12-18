#ifndef OLED_H
#define OLED_H

#include "esp_err.h"

esp_err_t oled_init(void);
esp_err_t oled_clear(void);
esp_err_t oled_display_text(int line, const char *text);
int oled_read_encoder(void);

#endif // OLED_H