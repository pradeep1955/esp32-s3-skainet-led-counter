#include <string.h>
#include "bsp_board.h"
#include "esp_custom_board.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"

static const char *TAG = "wroom_custom_board";

static i2s_chan_handle_t rx_handle = NULL;

static esp_err_t bsp_i2s_rx_init(uint32_t sample_rate)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    esp_err_t ret = i2s_new_channel(&chan_cfg, NULL, &rx_handle);

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = GPIO_I2S_SCLK,
            .ws   = GPIO_I2S_LRCK,
            .dout = I2S_GPIO_UNUSED,
            .din  = GPIO_I2S_SDIN,
            .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
        },
    };
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;   // L/R pin grounded = left slot

    ret |= i2s_channel_init_std_mode(rx_handle, &std_cfg);
    ret |= i2s_channel_enable(rx_handle);
    return ret;
}

esp_err_t bsp_board_init(uint32_t sample_rate, int channel_format, int bits_per_chan)
{
    esp_err_t ret = bsp_i2s_rx_init(16000);   // fixed 16kHz — required by AFE/MultiNet
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2S RX init failed");
    }
    return ret;
}

esp_err_t bsp_get_feed_data(bool is_get_raw_channel, int16_t *buffer, int buffer_len)
{
    size_t bytes_read = 0;
    return i2s_channel_read(rx_handle, buffer, buffer_len, &bytes_read, portMAX_DELAY);
}

int bsp_get_feed_channel(void)
{
    return 1;   // single mono mic
}

char* bsp_get_input_format(void)
{
    return "M";   // one plain mic channel, no AEC reference
}

// No speaker on this board — stub out cleanly so the framework's calls don't fail
esp_err_t bsp_audio_play(const int16_t* data, int length, TickType_t ticks_to_wait) { return ESP_OK; }
esp_err_t bsp_audio_set_play_vol(int volume) { return ESP_OK; }
esp_err_t bsp_audio_get_play_vol(int *volume) { if (volume) *volume = 0; return ESP_OK; }
esp_err_t bsp_sdcard_init(char *mount_point, size_t max_files) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t bsp_sdcard_deinit(char *mount_point) { return ESP_ERR_NOT_SUPPORTED; }
