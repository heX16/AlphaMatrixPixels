// LED configuration for the Small_PlatformIO example.
// All comments in English (project convention).
#pragma once

#include <stdint.h>
#include <FastLED.h>

// Output gamma correction (applied when copying the matrix to FastLED).
// Set AMP_ENABLE_GAMMA to 0 to disable.
#define AMP_ENABLE_GAMMA 1

// FastLED color correction (channel scaling), e.g. TypicalLEDStrip.
// This is NOT gamma correction; it can be enabled together with gamma.
#define AMP_ENABLE_COLOR_CORRECTION 1
#define AMP_COLOR_CORRECTION TypicalLEDStrip

// Default hardware: Arduino Uno, WS2812 8x8, data pin 6.
#define LED_CHIPSET WS2812
constexpr uint8_t cDataPin = 6;
constexpr EOrder cLedRgbOrder = GRB;
#define LED_INIT_MODE 2

constexpr uint8_t cWidth = 8;
constexpr uint8_t cHeight = 8;

// Keep brightness modest: 64 WS2812 pixels can overload USB power.
constexpr uint8_t cBrightness = 40;

// Serial debug prints. Off by default to save SRAM on small boards.
#ifndef AMP_DEBUG_SERIAL
#define AMP_DEBUG_SERIAL 0
#endif
