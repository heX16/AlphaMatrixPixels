# TODO: AlphaMatrixPixelsBase_PlatformIO

Этот файл хранит отложенные задачи по примеру PlatformIO.
Сейчас пример рассчитан на ESP8266: Wi‑Fi настраивается через WiFiManager
(captive portal), OTA идёт через ArduinoOTA.

## TODO: поддержка ESP32 и Espressif unified provisioning

Статус: не начато. Делать позже, отдельным шагом.

### Зачем

Сейчас пользователь настраивает домашний Wi‑Fi так:
1. Устройство поднимает свою сеть (`AMP_WIFI_AP_PREFIX` + хвост MAC).
2. Телефон подключается к этой сети.
3. Открывается веб-страница WiFiManager, там выбирается домашний SSID и пароль.

Для ESP32 Espressif рекомендует другой официальный способ: **unified provisioning**
(`network_provisioning` / старое имя `wifi_provisioning`). Устройство и телефон
говорят по одному протоколу, а канал может быть двух видов:

- **SoftAP**: устройство поднимает свою Wi‑Fi сеть, телефон к ней подключается,
  официальное приложение передаёт SSID и пароль.
- **BLE**: устройство видно по Bluetooth, телефон не нужно переключать на другую
  Wi‑Fi сеть. Это удобнее, но на ESP8266 Bluetooth нет.

Официальные приложения Espressif:
- Android SoftAP: https://play.google.com/store/apps/details?id=com.espressif.provsoftap
- Android BLE: https://play.google.com/store/apps/details?id=com.espressif.provble
- iOS SoftAP: https://apps.apple.com/app/esp-softap-provisioning/id1474040630
- iOS BLE: https://apps.apple.com/app/esp-ble-provisioning/id1473590141
- Исходники Android: https://github.com/espressif/esp-idf-provisioning-android
- Исходники iOS: https://github.com/espressif/esp-idf-provisioning-ios
- Документация протокола: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/provisioning/provisioning.html

На ESP32 Arduino эта фича уже есть в ядре: библиотека `WiFiProv`
(`#include <WiFiProv.h>`, `WiFiProv.beginProvision(...)`).
В текущем ядре ESP8266 Arduino `WiFiProv` нет.

Эти приложения работают только с протоколом Espressif. С текущей страницей
WiFiManager они не совместимы.

### Что уже есть в примере

- Плата: ESP8266, окружения `esp01_1m` и `esp01_1m_ota`.
- Wi‑Fi + портал + OTA: `src/wifi_manager.hpp`.
- Портал неблокирующий: `setupOTA()` / `handleOTA()`, матрица продолжает рисовать.
- Если сохранённой сети нет или STA долго не поднимается, открывается SoftAP
  и captive portal WiFiManager.
- Конфиг: `src/led_config.hpp` (`AMP_ENABLE_WIFI_OTA`, `AMP_WIFI_AP_PREFIX`,
  опциональный seed `AMP_WIFI_SSID` / `AMP_WIFI_PASSWORD`).

`wifi_manager.hpp` уже содержит ветки `#if defined(ESP32)` для `WiFi.h` и hostname,
но отдельного PlatformIO-окружения ESP32, пинов матрицы и provisioning пока нет.

### Что нужно сделать

#### 1. Завести ESP32 как отдельную цель сборки

- Добавить в `platformio.ini` окружение ESP32 (конкретную плату выбрать при реализации,
  например `esp32dev`, если не появится другая целевая плата).
- Добавить OTA-окружение ESP32 по аналогии с `esp01_1m_ota`.
- Проверить пины LED-матрицы: текущий `LED_CFG` в `src/led_config.hpp` заточен
  под ESP8266/NodeMCU. Для ESP32 нужны свои data/clock пины и, при необходимости,
  отдельный `LED_CFG`.
- Убедиться, что FastLED, AlphaMatrixPixels и `small_timer` собираются под
  `espressif32` / Arduino.
- Не ломать текущие ESP8266-окружения.

#### 2. Добавить unified provisioning на ESP32

Цель: на ESP32 пользователь может настроить Wi‑Fi официальным приложением Espressif.

Минимальный рабочий набор:
- Если в NVS/flash ещё нет Wi‑Fi, запускать provisioning.
- SoftAP-транспорт обязателен: он работает и без Bluetooth.
- BLE-транспорт желателен на чипах с Bluetooth (классический ESP32, S3, C3 и т.п.).
  На ESP32-S2 Bluetooth нет, там остаётся только SoftAP.
- Для Arduino использовать `WiFiProv` / `WiFi.beginProvision(...)`.
- Имя сервиса по умолчанию у Espressif: `PROV_XXX`. Для этого проекта лучше своё
  имя, согласованное с `AMP_WIFI_AP_PREFIX`, либо явно описать в документации,
  какое имя увидит приложение.
- Включить security scheme. Не оставлять открытую передачу пароля, если можно
  использовать Security 1 или Security 2.
- Proof of Possession (PoP) задать явно и описать, где пользователь его берёт
  (наклейка, Serial, значение по умолчанию в документации примера).
- После успешной настройки сохранить credentials штатным способом ESP32 и
  подключаться как STA, как сейчас после WiFiManager.
- Provisioning не должен блокировать отрисовку матрицы: как и текущий портал,
  он должен жить рядом с `loop()`, без вечного `while`.

Поведение при уже сохранённой сети:
- Если STA успешно подключилась, provisioning не запускать.
- Если сохранённая сеть недоступна слишком долго, снова открыть способ настройки
  (provisioning и/или текущий портал — выбрать при реализации и описать).

#### 3. Не выкидывать текущий WiFiManager-портал без нужды

На ESP8266 оставить текущую схему: WiFiManager + браузер, без приложения Espressif.

На ESP32 разумно сохранить запасной путь:
- приложение Espressif — основной удобный способ;
- если приложения нет, пользователь всё ещё может открыть captive portal
  в браузере, как сейчас.

Если оба способа будут включены одновременно, нужно явно развести их по времени
и радио: SoftAP provisioning Espressif и SoftAP WiFiManager не должны драться
за одну точку доступа.

SmartConfig / ESP-TOUCH в этот TODO не входит: способ ненадёжный и для новых
проектов не рекомендуется.

#### 4. Документация и проверка

- Обновить `ota.md` (или отдельный `wifi.md`): как прошить ESP32, как поставить
  приложение, как пройти SoftAP и BLE, какой PoP, что делать если приложение
  показало ошибку.
- Для SoftAP учесть известную особенность ESP: одно радио, при подключении к
  домашней сети канал SoftAP меняется, телефон может отвалиться, и приложение
  иногда показывает ошибку даже если устройство уже в сети. В инструкции написать,
  как проверить успех: устройство появилось в роутере / отвечает OTA hostname.
- Проверить сценарии:
  - первый запуск без сохранённого Wi‑Fi;
  - успешная настройка через ESP SoftAP Provisioning;
  - успешная настройка через ESP BLE Provisioning (если чип с Bluetooth);
  - повторный старт: устройство само входит в домашний Wi‑Fi, provisioning молчит;
  - неверный пароль;
  - пропажа домашнего Wi‑Fi и повторная настройка;
  - OTA после provisioning;
  - матрица продолжает рисовать во время настройки.
- После реализации записать в этот файл, что именно сделано, и закрыть задачу.

### Ограничения, которые нельзя забыть

- ESP8266 остаётся на WiFiManager. Unified provisioning туда не тащить в рамках
  этой задачи, если отдельно не решат портировать `softap_prov`.
- Приложения Espressif в описании Play Store ориентированы на ESP32 / ESP-IDF
  provisioning. Перед обещанием поддержки ESP8266 это надо перепроверить.
- BLE provisioning занимает заметную память на время настройки; после успеха
  BLE можно выключать, если он больше не нужен.
- Текущий пример на ESP-01 1MB уже упирается в размер flash из‑за WiFiManager.
  ESP32 для этой задачи предпочтителен ещё и поэтому.
