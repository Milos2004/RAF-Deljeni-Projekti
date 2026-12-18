#ifndef DIODE_H
#define DIODE_H

#include <stdbool.h>
#include "esp_err.h"

esp_err_t diode_init(void);
esp_err_t diode_set_color(bool red, bool green, bool blue);
esp_err_t diode_off(void);

#endif // DIODE_H
