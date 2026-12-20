#include <Arduino.h>
#include <FastLED.h>

#include <AlphaMatrixPixels.h>
#include <effect_manager.hpp>
#include <effect_presets.hpp>
#include "effect_presets_local.hpp"
#include "led_config.hpp"

namespace {

constexpr uint16_t kNumLeds = static_cast<uint16_t>(cWidth) * static_cast<uint16_t>(cHeight);
constexpr uint16_t kEffectSwitchMs = 8000;
constexpr uint16_t kFrameMs = 33; // ~30 FPS

CRGB leds[kNumLeds];
amp::csMatrixPixels matrix(cWidth, cHeight);
amp::csEffectManager effectManager;
amp::csRandGen rng;

uint8_t effectIndex = 1;
uint32_t lastEffectSwitchMs = 0;
uint32_t lastFrameMs = 0;

void loadCurrentEffect() {
    effectManager.clearAll();
    loadEffectByIndexLocal(effectManager, effectIndex);
}

}  // namespace

void setup() {
#if AMP_DEBUG_SERIAL
    Serial.begin(115200);
#endif

    CLEDController& controller =
        FastLED.addLeds<LED_CHIPSET, cDataPin, cLedRgbOrder>(leds, kNumLeds);

#if AMP_ENABLE_COLOR_CORRECTION
    controller.setCorrection(AMP_COLOR_CORRECTION);
#endif

    FastLED.setBrightness(cBrightness);
    FastLED.clear(true);

    effectManager.setMatrix(matrix);
    loadCurrentEffect();

    const uint32_t nowMs = millis();
    lastEffectSwitchMs = nowMs;
    lastFrameMs = nowMs;
}

void loop() {
    const uint32_t nowMs = millis();

    if ((nowMs - lastEffectSwitchMs) >= kEffectSwitchMs) {
        lastEffectSwitchMs = nowMs;
        effectIndex = static_cast<uint8_t>((effectIndex % cEffectsCount) + 1);
        loadCurrentEffect();
    }

    if ((nowMs - lastFrameMs) < kFrameMs) {
        return;
    }
    lastFrameMs = nowMs;

    const amp::tTime now = static_cast<amp::tTime>(nowMs);
    matrix.clear();
    effectManager.recalc(rng, now);
    effectManager.render(rng, now);

    amp::copyMatrixToFastLED(
        matrix,
        leds,
        kNumLeds,
        amp::csMappingPattern::Serpentine);
    FastLED.show();
}
