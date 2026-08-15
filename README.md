# ESP32-S3 Skainet LED Counter

Voice-controlled LED counter built on the **ESP32-S3-WROOM-1**, using
[Espressif's esp-skainet](https://github.com/espressif/esp-skainet) offline
wake-word + speech-command framework (WakeNet9 + MultiNet7).

Say the wake word ("Hi ESP"), then say a number — **"one"** through **"five"**
— and that many LEDs light up. Say **"light off"** to clear them all.

This is Phase 1 of a larger project ([TinkerStack](https://tinkerstack.in))
that will extend the same voice grammar to drive **10 LEDs** via a 74HC595
shift register in Phase 2.

> Built and documented as part of a from-scratch, publicly-shared debugging
> log — every fix in this repo came from a real build error, not a guess.
> See [`docs/troubleshooting.md`](docs/troubleshooting.md) for the full list
> of issues hit along the way and how each was diagnosed.

## Demo

Wake word detected → number recognized → LEDs light up:

```
WAKEWORD DETECTED
TOP 1, command_id: 3, phrase_id: 3, string:  vRm, prob: 0.20
-----------listening-----------
I (9953) led_driver: LEDs set to: 3
```

## Hardware

| Component | Notes |
|---|---|
| ESP32-S3-DevKitC-1 (WROOM-1 module) | Any ESP32-S3 board with enough free GPIOs works |
| INMP441 I2S MEMS microphone | L/R pin tied to GND (left channel) |
| 5x LED + ~330Ω resistor each | Phase 1. Phase 2 swaps this for a 74HC595 shift register to reach 10 |

### Wiring

**INMP441 → ESP32-S3**
| INMP441 pin | ESP32-S3 GPIO |
|---|---|
| SCK (BCLK) | GPIO4 |
| WS (LRCK) | GPIO5 |
| SD (DOUT) | GPIO6 |
| L/R | GND |
| VDD | 3.3V |
| GND | GND |

**LEDs → ESP32-S3** (each through a ~330Ω resistor to GND)
| LED # | GPIO |
|---|---|
| 1 | GPIO15 |
| 2 | GPIO16 |
| 3 | GPIO17 |
| 4 | GPIO18 |
| 5 | GPIO8 |

> **Power note:** driving the mic + multiple LEDs simultaneously can brown
> out a marginal USB cable/port. Use a solid USB cable and a direct port; if
> you see `E BOD: Brownout detector was triggered` in the serial log, that's
> a power supply issue, not a code bug.

## Software prerequisites

- [ESP-IDF v5.5.1](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html) (or compatible v5.5.x)
- [esp-skainet](https://github.com/espressif/esp-skainet) cloned with submodules:
  ```bash
  git clone --recursive https://github.com/espressif/esp-skainet.git
  ```

This repo does **not** vendor a copy of esp-skainet — it only contains the
files you add/edit on top of it. Base example used:
`esp-skainet/examples/en_speech_commands_recognition`.

## Installation

1. **Set the target and confirm the toolchain works**
   ```bash
   cd esp-skainet/examples/en_speech_commands_recognition
   idf.py set-target esp32s3
   ```

2. **Add the custom board driver** (mic-only, no speaker/codec)
   - Copy [`board_files/include/esp_custom_board.h`](board_files/include/esp_custom_board.h)
     → `esp-skainet/components/hardware_driver/boards/include/esp_custom_board.h`
   - Copy [`board_files/esp32s3-wroom-custom/bsp_board.c`](board_files/esp32s3-wroom-custom/bsp_board.c)
     → `esp-skainet/components/hardware_driver/boards/esp32s3-wroom-custom/bsp_board.c`

3. **Register the board in Kconfig** — edit
   `esp-skainet/components/hardware_driver/Kconfig.projbuild`, add inside the
   `choice AUDIO_BOARD ... endchoice` block:
   ```
   config ESP_WROOM_CUSTOM_BOARD
       bool "ESP32-S3-WROOM-1 Custom Board (mic only, no speaker)"
       depends on IDF_TARGET_ESP32S3
   ```

4. **Register the board's source folder** — edit
   `esp-skainet/components/hardware_driver/CMakeLists.txt`, add alongside the
   other board blocks:
   ```cmake
   if(CONFIG_ESP_WROOM_CUSTOM_BOARD)
       list(APPEND BSP_BOARD_SRC "./boards/esp32s3-wroom-custom")
   endif()
   ```

5. **Add the LED driver component**
   - Copy the whole [`components/led_driver/`](components/led_driver) folder
     → `esp-skainet/examples/en_speech_commands_recognition/components/led_driver/`

6. **Apply the `main.c` changes** — see [`main/main.c`](main/main.c) in this
   repo for the full file. Key changes from the stock example:
   - `#include "led_driver.h"` and `#include "esp_mn_speech_commands.h"`
   - `led_driver_init();` called once in `app_main()`, right after `esp_board_init(...)`
   - Custom command grammar registered in `detect_Task()` in place of
     `esp_mn_commands_update_from_sdkconfig(...)`:
     ```c
     esp_mn_commands_alloc(multinet, model_data);
     esp_mn_commands_clear();
     esp_mn_commands_add(1, "one");
     esp_mn_commands_add(2, "two");
     esp_mn_commands_add(3, "three");
     esp_mn_commands_add(4, "four");
     esp_mn_commands_add(5, "five");
     esp_mn_commands_add(6, "light off");
     esp_mn_commands_update();
     ```
   - LED response added right after the `ESP_MN_STATE_DETECTED` results loop:
     ```c
     if (mn_result->num > 0) {
         int top_id = mn_result->command_id[0];
         if (top_id >= 1 && top_id <= 5) {
             led_set_count(top_id);
         } else if (top_id == 6) {
             led_set_count(0);
         }
     }
     ```

7. **Add `led_driver` as a main component dependency** — edit
   `main/CMakeLists.txt` to add `led_driver` to `REQUIRES` / `PRIV_REQUIRES`.

8. **Select MultiNet7 and the custom board**
   ```bash
   idf.py menuconfig
   ```
   - `ESP Speech Recognition` → `English Speech Commands Model` → select
     **general english recognition (mn7_en)**
   - `Audio Media HAL` (or similar board-select menu) → select
     **ESP32-S3-WROOM-1 Custom Board (mic only, no speaker)**

9. **Full clean build and flash**
   ```bash
   idf.py fullclean
   idf.py build
   idf.py -p /dev/ttyACM0 flash monitor
   ```
   (Native-USB ESP32-S3 boards usually enumerate as `/dev/ttyACM0` on Linux,
   not `/dev/ttyUSB0`.)

10. Say the wake word, then a number one–five. Watch the LEDs — and the
    serial log for `LEDs set to: N`.

## Known limitations / next steps

- Recognition confidence on some numbers currently runs low (~0.15–0.20).
  Works reliably in quiet conditions; noisy environments may need threshold
  tuning or closer mic placement.
- "Light off" command needs more testing for reliability.
- Phase 2 (planned): swap direct-GPIO LEDs for a 74HC595 shift register to
  extend from 5 to 10 LEDs without using 10 GPIOs.

## License

MIT — see [LICENSE](LICENSE).

## Part of TinkerStack

This project is documented in full — including the false start with Edge
Impulse that led here — on TinkerStack:

**[Say a Number, Watch It Count — Building a Voice-Controlled LED Counter on ESP32-S3](https://prdp1955.pythonanywhere.com/blog/post/40/)**
