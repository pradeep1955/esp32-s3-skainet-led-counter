#pragma once
#include "esp_err.h"

// Call once at startup
esp_err_t led_driver_init(void);

// Light up exactly `count` LEDs (0 = light off / all off), max 5 for phase 1
esp_err_t led_set_count(int count);
