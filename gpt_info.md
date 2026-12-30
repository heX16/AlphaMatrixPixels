# Документация `AlphaMatrixPixels`

## О предназначении этого файла

**Этот файл служит долговременной памятью для GPT ассистента и всех его будущих экземпляров.**

### Важная информация:
- При каждом перезапуске сессии кратковременная память GPT стирается
- Этот файл сохраняет критически важную информацию о проекте между сессиями
- Здесь хранится документация, особенности архитектуры и важные детали реализации
- Файл обновляется по мере развития проекта и получения новой информации

### Инструкции для будущих экземпляров GPT:
1. **Прочитайте этот файл полностью** перед началом работы с проектом
2. **Используйте информацию** из этого файла для понимания контекста
3. **Обновляйте файл** при получении новой важной информации
4. **Добавляйте разделы** по мере необходимости для организации знаний


## Именование

**Название проекта:** AlphaMatrixPixels (сокращенно "AMPix")

**Namespace:** `amp`

- Публичные C++ символы: `namespace amp`.
- Классы/структуры: префикс `cs` + PascalCase (`csMatrixPixels`, `csColorRGBA`, ...).
- Классы должны оставаться наследуемыми (не использовать модификатор `final`, запрещающий наследование).

## Быстрый старт

### Тесты
- Запуск из MSYS2 Bash: `./tests/build_and_run_tests.sh`
- Скрипт компилирует и запускает `tests/pixel_matrix_tests.cpp` и печатает `Passed/Failed`.

### Arduino (FastLED)
Скетч `examples/AlphaMatrixPixelsBase/AlphaMatrixPixelsBase.ino` демонстрирует работу с LED-матрицей через FastLED.

### PlatformIO
Пример: `examples/AlphaMatrixPixelsBase_PlatformIO`. Сборка: `python3 compile_platformio.py` (по умолчанию `-e esp01_1m`).
Окружения:
- ESP8266 ESP-01 1MB: `esp01_1m` (USB) и `esp01_1m_ota` (Wi‑Fi).
- ESP32 DevKit (`esp32dev`): `esp32dev` (USB) и `esp32dev_ota` (Wi‑Fi). На ESP32 пины матрицы задаёт `LED_CFG 7` в `src/led_config.hpp` (data GPIO 23, clock GPIO 18).
- ESP32-S2 (`esp32s2`): `LED_CFG 8` в `src/led_config.hpp` (data GPIO 35 FSPI MOSI, clock GPIO 36 FSPI SCK). На S2 нет GPIO 22–25; GPIO 19/20 заняты native USB.
Wi‑Fi на обеих платформах — портал WiFiManager; прошивка по воздуху — ArduinoOTA. Веб‑настройки GyverSettings включаются флагом `AMP_ENABLE_SETTINGS` в `src/led_config.hpp` (по умолчанию 1). Unified provisioning Espressif для ESP32 пока не сделан (см. `examples/AlphaMatrixPixelsBase_PlatformIO/TODO.md`).
WLED UDP: класс `amp::csWledUdpDriver` в `src/driver_wled_udp.hpp` (ESP8266/ESP32). Скетч сам подключает этот заголовок, общий `AlphaMatrixPixels.h` его не включает. IPv4, протокол DNRGB, порт 21324, timeout по умолчанию 30 с. Частота отправки задаётся `sendIntervalMs` и таймером `csTimer` из `small_timer`. `tick(matrix)` вызывать каждый `loop()`. `tick()` и `sendFrame()` ничего не возвращают. Если пакет не удалось начать или завершить, вызывается пустой виртуальный хук `onPacketSendFailed(startIndex, beginFailed)` — его можно перекрыть для счётчика или лога. `beginFailed == true` значит сбой на `beginPacket()`, `false` — на `endPacket()`. IPv6 пока нет.

### Small PlatformIO
Маленький пример без сети: `examples/Small_PlatformIO`. По умолчанию Arduino Uno, WS2812, data pin 6, матрица 8x8. Локальные пресеты в `src/effect_presets_local.hpp`: Plasma (1), GradientWaves (2), Snowfall (3), смена каждые 8 секунд. Сборка: `cd examples/Small_PlatformIO && pio run`. Первая успешная сборка `-e uno`: RAM 829/2048 (40.5%), Flash 21210/32256 (65.8%). LTO не понадобился.

### Отладка ESP32-S2
Serial на S2 — native USB CDC: нужен `-DARDUINO_USB_CDC_ON_BOOT=1`, флаг `ARDUINO_USB_MODE=1` не ставить. Порт обычно `/dev/ttyACM0`.
Минимальные проверки: `examples/Esp32S2HelloWorld` и `examples/Esp32S2EffectTest`. В EffectTest флаги `AMP_TEST_ENABLE_MATRIX` / `EFFECT` / `FASTLED` / `PRESETS`. При `AMP_TEST_ENABLE_PRESETS=1` тест грузит те же 8 эффектов, что полный пример (`loadEffectByIndexLocal`).
`loadEffectPreset()` раньше копировал `name_ptr = eff_name` до подстановки dummy-указателя. Если имя не передавали (`loadEffectByIndexLocal` / полный пример), первая запись `*name_ptr = F("")` шла по адресу 0 и плата уходила в reboot. GUI_Test передавал `&effectName`, поэтому там это не проявлялось. Исправлено: `name_ptr` назначается после fallback на `dummy_name`.

### Примечание по AMP_CONSTEXPR
`AMP_CONSTEXPR` помечает функции, которые могут быть `constexpr` (см. `src/fixed_point.hpp`). На слабых embedded-тулчейнах `constexpr` даёт медленную сборку или ошибки, поэтому уровень выбирается автоматически. Уровни, fallback и предупреждения — в `src/amp_macros.hpp`.

## Основные типы
- `amp::csColorRGBA` — упакованный цвет ARGB; поддерживает конструктор из packed `0xAARRGGBB` и конструктор по каналам `(a,r,g,b)`. Размер гарантирован 4 байта (packed/pragma + static_assert).
- `amp::tMatrixPixelsCoord` (`int32_t`) — координаты (допускает отрицательные смещения для клиппинга).
- `amp::tMatrixPixelsSize` (`uint16_t`) — размеры матрицы.
- `amp::tMatrixPixelsIndex` (`uint16_t`) — линейный индекс пикселя/LED в одномерной ленте. Максимальный индекс: `(65536 / 2) - 1` (для `uint16_t` это 32767), чтобы сложение двух индексов не переполняло `tMatrixPixelsIndex`. Максимум адресуемых пикселей (count): 32768 (индексы `0..32767`). Константы: `kMatrixPixelsMaxIndex`, `kMatrixPixelsMaxCount`. Конвертеры: `to_coord()`, `to_size()`, `to_index()`.

## API: перечень классов/структур

### `namespace amp`
- `csColorRGBA` (struct) — ARGB цвет (0xAARRGGBB) + операции SourceOver (straight alpha).
- `csMatrixBase` (abstract class) — общий интерфейс матрицы в терминах `csColorRGBA` (`getPixel/setPixelRewrite/setPixel`).
- `csMatrixPixels` (class) — RGBA-матрица; наследуется от `csMatrixBase`.
- `csMatrixBytes` (class) — матрица `uint8_t`; наследуется от `csMatrixBase` + предоставляет `getValue/setValue` для сырого доступа.
- `csMatrixBoolean` (class) — матрица битов (bool); наследуется от `csMatrixBase` + предоставляет `getValue/setValue` для сырого доступа.
- `csRect` (class) — прямоугольник (x, y, width, height) + пересечение `intersect()`.
- `csRandGen` (class) — простой генератор псевдослучайных чисел (8-bit) для эффектов.
- `csEventBase` (class) — базовый тип события для обмена с внешними системами (WIP).
- `PropType` (enum class) — тип свойства для внешней интроспекции (WIP).
- `csEffectBase` (class) — базовый интерфейс рендера/эффекта: интроспекция свойств + `propChanged/recalc/render` + события (WIP).
- `csRenderMatrixBase` (class) — базовый класс для эффектов, которые рисуют в матрицу через интерфейс `csMatrixBase` (см. ниже).

### `namespace amp::math`
- `csFP16` (struct) — signed 8.8 fixed-point.
- `csFP32` (struct) — signed 16.16 fixed-point.

### Важно
- Классы/структуры из `dev/GUI_Test/` и `tests/` (например `csMainProgramSDL`, `TestStats`) **не являются частью библиотеки** — это демо и тестовый код.


## Класс `csColorRGBA`

Формат цвета:
- Packed-формат во входных данных: `0xAARRGGBB` (AA — альфа, затем RR, GG, BB).
- Конструктор по каналам: `csColorRGBA(a, r, g, b)`.
- Конструктор RGB: `csColorRGBA(r, g, b)` (альфа будет `0xFF`).
- Альфа: **straight alpha** (не premultiplied).
- Композиция: Porter-Duff **SourceOver**.

- Формат ARGB: порядок байт A,R,G,B при доступе через `raw`/`value` соответствует `0xAARRGGBB`.
- **Метод `alpha(uint8_t multiplier)`** — возвращает копию цвета с альфой, умноженной на multiplier (0..255). Используется для глобального масштабирования: `setPixel(x, y, color.alpha(128))`.

### Особенности `csColorRGBA`
- Конструктор по каналам: порядок аргументов **`(a, r, g, b)`**.
- Конструктор из `uint32_t packed`: имеет необычные оссобености работы с альфа каналом, читай код перед использованием.

### Алгоритм смешивания (для одного канала, нормализовано к `0..1`)
```
// Porter-Duff SourceOver: источник рисуется поверх назначения
A_src = src.a * global_alpha  // эффективная альфа источника
Aout = A_src + A_dst * (1 - A_src)  // итоговая альфа
Cout = (C_src * A_src + C_dst * A_dst * (1 - A_src)) / Aout
```
Примечание: в реальной реализации используется целочисленная uint8 арифметика нормализованная к `0..255`.




## Класс `csMatrixPixels`

**Исходник:** `src/matrix_pixels.hpp`

2D-матрица пикселей ARGB (0xAARRGGBB). Реализует `csMatrixBase` напрямую (без конвертации).

### Ключевые особенности

- **Безопасные границы:** запись вне границ игнорируется, чтение возвращает `{0,0,0,0}`.
- **Метод `getRect()`:** возвращает `csRect{0,0,width,height}` — используется для клиппинга в рендерах.
- **Метод `drawMatrix()`:** композиция матриц с автоклиппингом.

## Матрицы: общий интерфейс (`csMatrixBase`)

Все матрицы (`csMatrixPixels`, `csMatrixBytes`, `csMatrixBoolean`) наследуются от `csMatrixBase`, чтобы эффекты/алгоритмы могли работать с любым типом матрицы через единый набор виртуальных методов:
- `getPixel(x, y) -> csColorRGBA`
- `setPixelRewrite(x, y, csColorRGBA)`
- `setPixel(x, y, csColorRGBA)` — для глобальной альфы используйте `color.alpha(alphaValue)`

### Сырой доступ к данным (`getValue/setValue`)

`csMatrixBytes` и `csMatrixBoolean` дополнительно имеют невиртуальные методы `getValue/setValue` (работают с нативным типом `uint8_t`/`bool`). Их следует использовать в коде, где нужен именно “значение-пиксель”, без RGBA-конвертации.

## Правила конвертации (Bytes/Boolean ↔ RGBA)

`csMatrixBytes` и `csMatrixBoolean` реализуют `csMatrixBase`, переводя нативное значение в `csColorRGBA` и обратно.

Общее для обоих:
- `getPixel` — нативное значение → цвет.
- `setPixelRewrite` — цвет → нативное значение, перезапись. Альфа не смотрится.
- `setPixel` — то же, но с альфой. `color.a == 0` — выход без записи, старое значение остаётся.

### `csMatrixBytes` (`uint8_t`)

Яркость: `i = (r + g + b) / 3`.

**`getPixel`** — `v = getValue(x, y)` → `csColorRGBA{255, v, v, v}` (серый, непрозрачный).

**`setPixelRewrite`** — `setValue(x, y, (r + g + b) / 3)`.

**`setPixel`** — при `a == 0` не пишем. Иначе `src = (r + g + b) / 3`, `dst = getValue(x, y)`, `out = dst + ((src - dst) * a + 127) / 255`, clamp в `0..255`, `setValue(x, y, out)`.

### `csMatrixBoolean` (`bool`)

Цвет «зажжён», если любой из `r`, `g`, `b` ненулевой. Величина альфы не масштабирует бит.

**`getPixel`** — `false` → `csColorRGBA{0, 0, 0, 0}`; `true` → `csColorRGBA{255, 255, 255, 255}`.

**`setPixelRewrite`** — `setValue(x, y, (r != 0) || (g != 0) || (b != 0))`.

**`setPixel`** — при `a == 0` бит не трогаем. Иначе пишем тот же признак «зажжён».

## Система рендеринга

**Исходник:** `src/matrix_render.hpp`

### Ключевые принципы

**Публичные поля** — все данные в `csRender*` классах `public`, без get/set. Это сознательное решение для производительности и простоты.

### Интроспекции - система свойств

Система динамического доступа к свойствам эффектов в runtime. Позволяет внешним системам (GUI, скрипты, сериализация) получать список свойств, их типы, имена и указатели на данные без знания конкретного типа эффекта.

API:
- **`getPropsCount()`** — возвращает количество доступных свойств.
- **`getPropInfo(propNum, info)`** — заполняет `csPropInfo` для свойства с номером `propNum` (нумерация с 1).
- **`propChanged(propNum)`** — вызывается при изменении свойства (для обновления кэша, пересчёта зависимостей). Нумерация с 1!

### Идентификация семейств классов (Class Family System)

Система безопасного приведения типов без RTTI (замена `dynamic_cast` для Arduino с `-fno-rtti`).

API:
- **`getClassFamily()`** — возвращает `PropType` идентификатор семейства класса.
- **`queryClassFamily(PropType familyId)`** — возвращает указатель на объект, если он принадлежит запрошенному семейству, иначе `nullptr`.

Доступные семейства: `EffectBase`, `EffectMatrixDest`, `EffectGlyph`, `EffectPipe`, `EffectDigitalClock`.

Пример:
```cpp
if (auto* clock = static_cast<amp::csRenderDigitalClock*>(
    eff->queryClassFamily(amp::PropType::EffectDigitalClock)
)) {
    clock->time = 1234;
}
```

### Область рендера (`rect`)

Каждый рендер, наследующий `csRenderMatrixBase`, имеет поле `rect` типа `csRect`. Эффект рисует **только внутри этого прямоугольника**.

**Режим autosize (по умолчанию):**
- `renderRectAutosize = true`
- `rect` автоматически равен размеру матрицы (зависит от реализации конкретного класса)

**Ручной режим:**
- `renderRectAutosize = false`
- `rect` задаётся вручную: `plasma.rect = csRect{x, y, w, h};`
- Это позволяет рисовать эффект в произвольной области матрицы (смещение, уменьшенный размер)

```cpp
plasma.renderRectAutosize = false;
plasma.rect = csRect{2, 2, 4, 4};  // рисовать только в квадрате 4×4 со смещением (2,2)
```

### Минимальный пример

```cpp
amp::csMatrixPixels canvas(8, 8);
amp::csRenderPlasma plasma;
amp::csRandGen rng;

plasma.setMatrix(canvas);  // важно: устанавливает matrix И обновляет rect

plasma.render(rng, (uint16_t)millis());
```

