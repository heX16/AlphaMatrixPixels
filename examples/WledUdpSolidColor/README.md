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

The example starts with the WLED controller IP address from `src/wled_config.hpp`. By default the sketch also serves a small SettingsESP web page where that address can be changed at runtime.

## Configure

### WiFi credentials

Create `src/mywifipass.hpp` from `src/mywifipass_example.hpp` and set your real SSID/password:

```ini
#define AMP_WIFI_SSID "YOUR_WIFI_SSID"
#define AMP_WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
```

`src/mywifipass.hpp` is gitignored, so credentials are not committed. If the file is absent, empty defaults are used and the sketch skips connecting to WiFi.

Edit `src/wled_config.hpp` for the remaining settings:

- `cWidth`, `cHeight` — matrix size used by AlphaMatrixPixels.
- `cWledTargetIpAddress` — initial IPv4 address of the WLED device.
- `cWledUdpPort` — WLED realtime port, normally `21324`.
- `cMappingPattern` — how LED index 0..N-1 maps to matrix pixels.
- `AMP_ENABLE_SETTINGS` — set to `0` to disable the web settings page and use only the hardcoded address.

The matrix dimensions and mapping must match the segment layout configured in WLED.

## Web settings

With `AMP_ENABLE_SETTINGS = 1` (default), after the sketch connects to WiFi it starts a web settings server on port 80:

- Open `http://<device-ip>/` in a browser.
- Enter the WLED IPv4 address in the "WLED IP" field.
- Press "Apply".

The new address is applied immediately and is not saved to persistent memory. After a reboot the hardcoded `cWledTargetIpAddress` is used again.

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
