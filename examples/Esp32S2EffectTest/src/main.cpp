#include <Arduino.h>

// Feature levels for this test. Set to 0 to disable.
// Serial logs always stay on.
#define AMP_TEST_ENABLE_MATRIX 1
#define AMP_TEST_ENABLE_EFFECT 1
#define AMP_TEST_ENABLE_FASTLED 1

#if AMP_TEST_ENABLE_FASTLED
#include <FastLED.h>
#endif

#if AMP_TEST_ENABLE_MATRIX || AMP_TEST_ENABLE_EFFECT
#include "AlphaMatrixPixels.h"
#endif

#if AMP_TEST_ENABLE_EFFECT
#include "effect_manager.hpp"
#include "render_efffects.hpp"
#endif

namespace {

constexpr uint16_t kLogDelayMs = 2000;
constexpr uint8_t kWidth = 8;
constexpr uint8_t kHeight = 7;
constexpr uint16_t kNumLeds = static_cast<uint16_t>(kWidth) * static_cast<uint16_t>(kHeight);

// Same SM16716 pins as LED_CFG 8: FSPI MOSI/SCK on ESP32-S2.
constexpr uint8_t kDataPin = 35;
constexpr uint8_t kClockPin = 36;

#if AMP_TEST_ENABLE_MATRIX || AMP_TEST_ENABLE_EFFECT
amp::csMatrixPixels matrix(kWidth, kHeight);
#endif

#if AMP_TEST_ENABLE_EFFECT
amp::csEffectManager effectManager;
amp::csRandGen rng;
amp::csRenderGradientWaves* waves = nullptr;
#endif

#if AMP_TEST_ENABLE_FASTLED
CRGB leds[kNumLeds];
#endif

void logLine(const char* text) {
    Serial.println(text);
    Serial.flush();
    delay(kLogDelayMs);
}

void logHeap(const char* label) {
    Serial.print(label);
    Serial.print(" heap=");
    Serial.println(ESP.getFreeHeap());
    Serial.flush();
    delay(kLogDelayMs);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(kLogDelayMs);
    Serial.println();
    logLine("EffectTest: serial start");

    Serial.print("levels matrix=");
    Serial.print(AMP_TEST_ENABLE_MATRIX);
    Serial.print(" effect=");
    Serial.print(AMP_TEST_ENABLE_EFFECT);
    Serial.print(" fastled=");
    Serial.println(AMP_TEST_ENABLE_FASTLED);
    Serial.flush();
    delay(kLogDelayMs);

#if AMP_TEST_ENABLE_FASTLED
    Serial.print("FastLED pins data=");
    Serial.print(kDataPin);
    Serial.print(" clock=");
    Serial.println(kClockPin);
    Serial.flush();
    delay(kLogDelayMs);

    logLine("FastLED: addLeds");
    CLEDController& controller =
        FastLED.addLeds<SM16716, kDataPin, kClockPin, RGB>(leds, kNumLeds);
    controller.setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(180);
    FastLED.clear(true);
    logHeap("FastLED: ready");
#endif

#if AMP_TEST_ENABLE_MATRIX || AMP_TEST_ENABLE_EFFECT
    logHeap("EffectTest: matrix ready");
    Serial.print("matrix=");
    Serial.print(matrix.width());
    Serial.print("x");
    Serial.println(matrix.height());
    Serial.flush();
    delay(kLogDelayMs);
#endif

#if AMP_TEST_ENABLE_EFFECT
    effectManager.setMatrix(matrix);
    Serial.print("effectManager=");
    Serial.println(effectManager.getMatrix() ? "ok" : "null");
    Serial.flush();
    delay(kLogDelayMs);

    logLine("effect: new GradientWaves");
    waves = new amp::csRenderGradientWaves();
    logLine("effect: constructed");

    Serial.print("effect: queryMatrix=");
    Serial.println(waves->queryClassFamily(amp::PropType::EffectMatrixDest) ? "ok" : "null");
    Serial.flush();
    delay(kLogDelayMs);

    effectManager.add(waves);
    logLine("effect: added");
#endif

    logHeap("setup: done");
}

void loop() {
    static bool firstTick = true;
    if (firstTick) {
        firstTick = false;
        logLine("loop: first tick");
#if AMP_TEST_ENABLE_FASTLED
        logLine("loop: FastLED.show");
#endif
    }

#if AMP_TEST_ENABLE_EFFECT
    const amp::tTime now = static_cast<amp::tTime>(millis());
    matrix.clear();
    effectManager.recalc(rng, now);
    effectManager.render(rng, now);
#endif

#if AMP_TEST_ENABLE_FASTLED && (AMP_TEST_ENABLE_MATRIX || AMP_TEST_ENABLE_EFFECT)
    amp::copyMatrixToFastLED(
        matrix,
        leds,
        kNumLeds,
        amp::csMappingPattern::SerpentineHorizontalInverted);
    FastLED.show();
#elif AMP_TEST_ENABLE_FASTLED
    FastLED.show();
#endif

    static uint32_t lastLogMs = 0;
    if ((millis() - lastLogMs) >= 1000u) {
        lastLogMs = millis();
#if AMP_TEST_ENABLE_MATRIX || AMP_TEST_ENABLE_EFFECT
        const amp::csColorRGBA pixel = matrix.getPixel(0, 0);
        Serial.print("loop: pixel00 r=");
        Serial.print(pixel.r);
        Serial.print(" g=");
        Serial.print(pixel.g);
        Serial.print(" b=");
        Serial.println(pixel.b);
#else
        Serial.println("loop: tick");
#endif
    }
}
