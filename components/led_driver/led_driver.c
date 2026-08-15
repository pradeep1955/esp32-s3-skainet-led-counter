#include "led_driver.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "led_driver";

#define LED_COUNT 5
static const gpio_num_t led_pins[LED_COUNT] = {
    GPIO_NUM_15, GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18, GPIO_NUM_8
};

esp_err_t led_driver_init(void)
{
    for (int i = 0; i < LED_COUNT; i++) {
        gpio_reset_pin(led_pins[i]);
        gpio_set_direction(led_pins[i], GPIO_MODE_OUTPUT);
        gpio_set_level(led_pins[i], 0);
    }
    ESP_LOGI(TAG, "LED driver initialized, %d LEDs", LED_COUNT);
    return ESP_OK;
}

esp_err_t led_set_count(int count)
{
    if (count < 0) count = 0;
    if (count > LED_COUNT) count = LED_COUNT;

    for (int i = 0; i < LED_COUNT; i++) {
        gpio_set_level(led_pins[i], (i < count) ? 1 : 0);
    }
    ESP_LOGI(TAG, "LEDs set to: %d", count);
    return ESP_OK;
}
