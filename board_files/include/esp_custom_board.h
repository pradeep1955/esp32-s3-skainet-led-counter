#pragma once
#include "driver/gpio.h"

// I2S RX — INMP441 digital MEMS mic (L/R pin tied to GND = left channel)
#define GPIO_I2S_SCLK   GPIO_NUM_4    // mic SCK / BCLK
#define GPIO_I2S_LRCK   GPIO_NUM_5    // mic WS
#define GPIO_I2S_SDIN   GPIO_NUM_6    // mic SD (DOUT)

// No speaker/TX on this build, no I2C codec, no SD card
#define FUNC_SDMMC_EN   0
#define FUNC_SDSPI_EN   0
