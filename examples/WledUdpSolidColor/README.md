# WledUdpSolidColor

Minimal example for the `amp::csWledUdpDriver` from `src/driver_wled_udp.hpp`.

The example creates an `amp::csMatrixPixels` canvas, fills every pixel with one solid color, and sends that frame to a WLED controller over the realtime UDP protocol (DNRGB). Once per second it switches to the next color from this list:

1. red
2. orange
3. yellow
4. green
5. cyan
6. blue
7. magenta
8. white

The WLED controller IP address is hardcoded in `src/wled_config.hpp`.

## Configure

Edit `src/wled_config.hpp`:

- `cWidth`, `cHeight` — matrix size used by AlphaMatrixPixels.
- `cWifiSsid`, `cWifiPassword` — WiFi credentials of the sketch.
- `cWledIpAddress` — IPv4 address of the WLED device.
- `cWledUdpPort` — WLED realtime port, normally `21324`.
- `cMappingPattern` — how LED index 0..N-1 maps to matrix pixels.

The matrix dimensions and mapping must match the segment layout configured in WLED.

## Build and upload

### PlatformIO, ESP32

```bash
cd examples/WledUdpSolidColor
pio run -e esp32dev -t upload
pio device monitor -e esp32dev
```

### PlatformIO, ESP8266

```bash
pio run -e esp01_1m -t upload
pio device monitor -e esp01_1m
```

### PlatformIO, ESP32-S2

```bash
pio run -e esp32s2 -t upload
pio device monitor -e esp32s2
```

ESP32-S2 uses native USB CDC, normally available as `/dev/ttyACM0`.

### Arduino IDE

Copy the files from `src/` into the sketch folder, install AlphaMatrixPixels and [small_timer](https://github.com/heX16/small_timer), then build the sketch for ESP32, ESP32-S2, or ESP8266.

## WLED settings

- Enable the realtime UDP listener in WLED settings (Sync Interfaces).
- If the effect does not look correct, check that the number of LEDs and the physical layout of the WLED segment match `cWidth`, `cHeight`, and `cMappingPattern`.
