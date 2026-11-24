# Logic Probe

2-resistor, 2-GPIO logic probe for `3.3V` and `5V` digital signals with floating (Hi-Z) and pulse detection.

## Hardware Wiring

```text
Probe Tip ──[ 10 kΩ ]──┬──► GPIO 8 (Main Probe Input)
                       │
                       └──[ 20 kΩ ]──► GPIO 9 (Switchable Divider GND / Hi-Z Pull-Up)

Probe GND Clip ──────────────────────► ESP32-S3 GND
Onboard WS2812 RGB LED ──────────────► GPIO 48 (or GPIO 21 on some board revisions)
```

## LED States

| Probe Tip State | `GPIO 8` (Divider GND) | `GPIO 8` (`GPIO 9` Pull-Up) | RGB LED Color |
| --- | --- | --- | --- |
| **Pulse / Switching** | Toggling | *(Skipped)* | **Blue (Flashing, 60 ms hold)** |
| **Logic HIGH (`3.3V / 5V`)** | `HIGH` | *(Skipped for 5V safety)* | **Solid Red** |
| **Logic LOW (`0V`)** | `LOW` | `LOW` | **Solid Green** |
| **Floating / Open (Hi-Z)** | `LOW` | `HIGH` | **Dim White** |

## Build & Flash

```bash
# ESP32-S3 SuperMini (4MB flash, WS2812 on GPIO 48, default)
pio run -t upload

# ESP32-S3-DevKitC-1 (WS2812 on GPIO 48)
pio run -e esp32s3-devkitc -t upload
```

## Porting to Other MCUs

The `10 kΩ` / `20 kΩ` divider works with any `3.3V` MCU (`5.0V` tip → `3.33V`, `3.3V` tip → `2.20V`) that has:

1. **Two digital GPIOs** (`PROBE_IN_PIN` with `CHANGE` interrupt support, `PROBE_DIV_PIN` supporting `OUTPUT LOW` and `INPUT_PULLUP` ~`20–60 kΩ`).
2. **A microsecond clock** and **an RGB LED** (onboard WS2812/NeoPixel, external WS2812, or discrete R/G/B LEDs).

### Pin Overrides (`platformio.ini`)

Override pins in `build_flags` for a new `[env:...]` without changing `src/main.cpp`:

```ini
build_flags =
    -D PROBE_IN_PIN=2
    -D PROBE_DIV_PIN=3
    -D RGB_LED_PIN=8
```

### Target Notes

- **ESP32-C3** (e.g. `esp32-c3-devkitm-1` / C3 SuperMini):
  - Works out of the box with Arduino-ESP32 (`neopixelWrite()`, `esp_timer_get_time()`, `IRAM_ATTR`).
  - Avoid boot strapping pins (`GPIO 2`, `GPIO 8`, `GPIO 9`) for the probe tip if the probe may be connected at power-up; use e.g. `PROBE_IN_PIN=4`, `PROBE_DIV_PIN=5`, and set `RGB_LED_PIN` to your board's WS2812 pin (often `GPIO 8` on DevKitM-1; note many C3 SuperMinis only have a single-color LED on `GPIO 8` unless an external WS2812 is attached).
- **RP2040 / RP2350 (Pico / Pico 2)** (e.g. `earlephilhower` `arduino-pico` core):
  - `neopixelWrite()` and `esp_timer_get_time()` are ESP32-specific:
    - Replace `esp_timer_get_time()` with `micros()` (or `time_us_64()` from `pico/time.h`), and drop `IRAM_ATTR` (or `#ifndef ARDUINO_ARCH_ESP32 #define IRAM_ATTR #endif`).
    - Replace `neopixelWrite()` in `setLed()` with `Adafruit_NeoPixel` / `FastLED` / `PicoPIO` for boards with an onboard WS2812 (e.g. RP2040-Zero `GPIO 16`, Waveshare RP2350-Zero `GPIO 16`), or drive a common-cathode RGB LED with `analogWrite()`.
  - Check `INPUT_PULLUP` resistance (`~50–80 kΩ` on RP2040/RP2350): with the `20 kΩ` resistor, `3.3V * (1)` still pulls `PROBE_IN_PIN` cleanly above `VIH` when floating, or increase `HIZ_SETTLE_US` slightly (e.g. `20 µs`) if using long probe leads.
