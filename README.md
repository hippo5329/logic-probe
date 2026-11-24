# ESP32-S3 Logic Probe

2-resistor, 2-GPIO logic probe for `3.3V` and `5V` digital signals with floating (Hi-Z) and pulse detection.

## Hardware Wiring

```text
Probe Tip ──[ 10 kΩ ]──┬──► GPIO 8 (Main Probe Input)
                       │
                       └──[ 20 kΩ ]──► GPIO 9 (Switchable Divider GND / Hi-Z Pull-Up)

Probe GND Clip ──────────────────────► ESP32-S3 GND
Onboard WS2812 RGB LED ──────────────► GPIO 21 (SuperMini/Zero) or GPIO 48 (DevKitC-1)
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
# ESP32-S3-Zero / SuperMini (4MB flash, WS2812 on GPIO 21, default)
pio run -t upload

# ESP32-S3-DevKitC-1 (WS2812 on GPIO 48)
pio run -e esp32s3-devkitc -t upload
```
