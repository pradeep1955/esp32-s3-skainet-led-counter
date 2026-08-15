# Troubleshooting log

Real issues hit while building this project, in the order they came up.
Kept here in case they save someone else the same debugging loop.

### 1. `idf.py set-target` fails with "CMakeLists.txt not found"
`esp-skainet` itself is a framework/components repo, not a buildable
project. `cd` into `examples/en_speech_commands_recognition` (or your
example of choice) before running `idf.py` commands.

### 2. `'GPIO_I2S_SCLK' undeclared` when building a custom board driver
The board header (`esp_custom_board.h`) has the pin `#define`s, but
`bsp_board.c` won't see them unless it explicitly includes it:
```c
#include "esp_custom_board.h"
```

### 3. Flashing fails: `Could not open /dev/ttyUSB0`
ESP32-S3 boards with **native USB** (no external CP2102/CH340 chip) enumerate
as `/dev/ttyACM0` on Linux, not `/dev/ttyUSB0`. Check `lsusb` for an
"Espressif USB JTAG/serial debug unit" entry, and use `/dev/ttyACM0`.

### 4. Build error: implicit declaration of `esp_mn_commands_add` etc.
The functions exist, but the header was never included in `main.c`:
```c
#include "esp_mn_speech_commands.h"
```
Also: on this esp-sr version, `esp_mn_commands_update()` takes **no
arguments** — and commands must be allocated first with
`esp_mn_commands_alloc(multinet, model_data)` before `add`/`clear`/`update`
will work correctly.

### 5. Boot loop: `i2s_new_channel(...): no available channel found`
Caused by `esp_board_init(...)` accidentally being called **twice** in
`app_main()` (a copy-paste duplicate), each call trying to claim the same
I2S port. Removing the duplicate call fixed it.

### 6. Commands print as spelled-out letters (`o n e`, `t w o`) instead of words, nothing ever gets recognized
This means **MultiNet5** loaded instead of MultiNet7, even though the
`sdkconfig` had MultiNet7 selected. MultiNet5 requires phoneme input and
represents phonemes as single characters — hence the spaced-out letters.
MultiNet6/7 accept plain English words directly.

Cause: the compiled model binary (`srmodels.bin`, flashed to a separate
partition) was stale from an earlier build/config and didn't match the
current `sdkconfig`. Fix:
```bash
idf.py fullclean
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

### 7. `E BOD: Brownout detector was triggered`
Power draw from the mic + multiple LEDs switching simultaneously briefly
sagged the 3.3V rail below the safe threshold. Fixed by using a better USB
cable/port; a bulk capacitor (100–470µF) across 3.3V/GND near the LED rail
is the next step if it recurs under heavier load (e.g. all 10 LEDs in
Phase 2).
