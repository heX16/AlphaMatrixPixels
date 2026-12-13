# AlphaMatrixPixelsBase (PlatformIO) — WiFi OTA (RU/EN)

## RU

В этом примере OTA уже подключено через ArduinoOTA:
- `src/wifi_ota.hpp` implements WiFi connect + ArduinoOTA.
- `src/AlphaMatrixPixelsBase.ino` calls `setupOTA()` in `setup()` and `handleOTA()` in `loop()`.

### 1) Задай WiFi креды

#### Вариант A (рекомендуется): создай `src/mywifipass.hpp`

Скопируй `src/mywifipass_example.hpp` в `src/mywifipass.hpp` и пропиши SSID/пароль:

```cpp
#define AMP_WIFI_SSID "YourWifiSSID"
#define AMP_WIFI_PASSWORD "YourWifiPassword"
```

`src/mywifipass.hpp` игнорируется git (см. `src/.gitignore`), поэтому хранить там секреты локально безопасно.

#### Вариант B: через `build_flags` в `platformio.ini`

Добавь в нужный env:

```ini
build_flags =
  -D AMP_WIFI_SSID=\"YourWifiSSID\"
  -D AMP_WIFI_PASSWORD=\"YourWifiPassword\"
```

### 2) (Опционально) hostname / пароль OTA

Дефолты в `src/led_config.hpp`:
- `AMP_OTA_HOSTNAME` (default: `alphamatrix`)
- `AMP_OTA_PASSWORD` (default: empty)

Если задаёшь `AMP_OTA_PASSWORD`, передай его и загрузчику PlatformIO (espota) в `platformio.ini`:

```ini
upload_flags =
  --auth=YOUR_OTA_PASSWORD
```

### 3) Первый раз залей по USB (serial)

OTA работает только после того, как на устройстве уже есть прошивка, которая подключается к WiFi.

Один раз залей по USB:

```bash
pio run -e esp01_1m -t upload
```

Потом открой монитор порта и убедись, что WiFi поднялся:

```bash
pio device monitor
```

### 4) Дальше заливай по WiFi (OTA)

В `platformio.ini` для `[env:esp01_1m_ota]` выставь `upload_port`:
- лучше: IP устройства (например, `192.168.1.50`)
- или mDNS имя: `alphamatrix.local` (на Linux может потребоваться mDNS/Avahi)

Загрузка OTA:

```bash
pio run -e esp01_1m_ota -t upload
```

### Частые проблемы

- **Не находится по hostname**: используй **IP** в `upload_port` вместо `.local`.
- **"Not enough space" при OTA**: на 1MB flash OTA требует 2 слота прошивки, поэтому максимальный размер скетча существенно меньше. Уменьши набор эффектов (см. `src/effect_presets_local.hpp`) или используй плату с большим flash.

## EN

This example already includes OTA support via ArduinoOTA:
- `src/wifi_ota.hpp` implements WiFi connect + ArduinoOTA.
- `src/AlphaMatrixPixelsBase.ino` calls `setupOTA()` in `setup()` and `handleOTA()` in `loop()`.

