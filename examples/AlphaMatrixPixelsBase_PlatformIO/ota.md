# AlphaMatrixPixelsBase (PlatformIO) — WiFi portal + OTA (RU/EN)

## RU

В этом примере Wi‑Fi настраивается через **портал WiFiManager** (неблокирующий режим), а обновление прошивки делается по **ArduinoOTA**.

Важно: для ESP‑01 1MB используется разметка flash без файловой системы, чтобы прошивка с WiFiManager помещалась в OTA-слот. После смены разметки первую заливку нужно сделать **по USB**.

### 1) Настрой домашний Wi‑Fi с телефона (основной способ)

1. Включи устройство. Если сохранённой сети нет, оно поднимет точку доступа вида `AlphaMatrix-A1B2C3` (префикс + хвост MAC).
2. Подключись к этой сети с телефона.
3. Открой `http://192.168.4.1` (часто открывается автоматически как captive portal).
4. Выбери домашнюю сеть, введи пароль и сохрани.

Устройство сохраняет сеть во flash. При следующем включении подключится само.

Портал открывается автоматически:
- если нет `WL_CONNECTED` примерно 15 секунд после старта
- если Wi‑Fi пропал примерно на 60 секунд после успешного подключения

Матрица при этом продолжает рисовать, но возможны редкие короткие паузы (скан сетей, сохранение, HTTP).

### 2) (Необязательно) seed‑креды Wi‑Fi

Портал — основной способ, но можно задать seed SSID/пароль на первый запуск:

#### Вариант A: `src/mywifipass.hpp` (gitignored)

Создай `src/mywifipass.hpp` на основе `src/mywifipass_example.hpp`:

```cpp
#define AMP_WIFI_SSID "YourWifiSSID"
#define AMP_WIFI_PASSWORD "YourWifiPassword"
```

#### Вариант B: `build_flags` в `platformio.ini`

```ini
build_flags =
  -D AMP_WIFI_SSID=\\\"YourWifiSSID\\\"
  -D AMP_WIFI_PASSWORD=\\\"YourWifiPassword\\\"
```

Если WiFiManager уже сохранил сеть во flash, она имеет приоритет над seed.

### 3) (Опционально) hostname / пароль OTA / имя портала

Дефолты в `src/led_config.hpp`:
- `AMP_WIFI_AP_PREFIX` (default: `AlphaMatrix`, хвост MAC добавляется автоматически)
- `AMP_OTA_HOSTNAME` (default: `alphamatrix`)
- `AMP_OTA_PASSWORD` (default: empty)

Если задаёшь `AMP_OTA_PASSWORD`, передай его и загрузчику PlatformIO (espota) в `platformio.ini`:

```ini
upload_flags =
  --auth=YOUR_OTA_PASSWORD
```

### 4) Первый раз залей по USB (serial)

Один раз залей по USB (и обязательно после смены разметки flash):

ESP8266 (ESP-01 1MB):

```bash
pio run -e esp01_1m -t upload
```

ESP32 DevKit (`esp32dev`). Пины матрицы: data GPIO 23, clock GPIO 18 (`LED_CFG 7`):

```bash
pio run -e esp32dev -t upload
```

### 5) Дальше заливай по Wi‑Fi (OTA)

В `platformio.ini` для `[env:esp01_1m_ota]` или `[env:esp32dev_ota]` выставь `upload_port`:
- лучше: IP устройства (например, `192.168.1.50`)
- или mDNS: `alphamatrix.local` (на Linux может потребоваться mDNS/Avahi)

```bash
pio run -e esp01_1m_ota -t upload
pio run -e esp32dev_ota -t upload
```

На ESP32 ArduinoOTA слушает порт 3232; PlatformIO подставляет его сам для окружения `esp32dev_ota`.

### Частые проблемы

- **Не находится по hostname**: используй IP в `upload_port` вместо `.local`.
- **Not enough space (OTA)**: на 1MB flash OTA требует 2 слота прошивки, максимальный размер сильно меньше 1MB. Уменьши набор эффектов (см. `src/effect_presets_local.hpp`) или используй плату с большим flash.
- **После смены разметки OTA не работает**: один раз прошей по USB, потом снова OTA.

## EN

This example uses a **non-blocking WiFiManager portal** for WiFi setup and **ArduinoOTA** for wireless firmware updates.

On ESP‑01 1MB, the flash layout has no filesystem so the WiFiManager firmware still fits the OTA slot. After changing the layout, flash once over USB.

### 1) Configure home Wi‑Fi from a phone (primary path)

1. Power the device. If no network is saved, it starts an AP named like `AlphaMatrix-A1B2C3` (prefix + MAC suffix).
2. Join that AP from a phone.
3. Open `http://192.168.4.1` (often opens automatically as a captive portal).
4. Select your home SSID, enter the password, and save.

The device stores the network in flash and reconnects automatically on next boots.

### 2) Optional Wi‑Fi seed

You can provide `AMP_WIFI_SSID` / `AMP_WIFI_PASSWORD` via `src/mywifipass.hpp` or `build_flags` as a first-boot seed. A WiFiManager-saved network in flash takes priority.

### 3) First flash over USB

ESP8266 (ESP-01 1MB):

```bash
pio run -e esp01_1m -t upload
```

ESP32 DevKit (matrix data GPIO 23, clock GPIO 18):

```bash
pio run -e esp32dev -t upload
```

USB is also required once after changing the flash layout.

### 4) Later updates over Wi‑Fi (OTA)

```bash
pio run -e esp01_1m_ota -t upload
pio run -e esp32dev_ota -t upload
```


