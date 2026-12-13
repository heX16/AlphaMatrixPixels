#pragma once



///////////////////////////////////////////////////////

/*
Compile-time keyword hook for FUNCTIONS.

Default: auto-detected (constexpr when supported, otherwise inline fallback).

Why this exists:
 - Some older/embedded C++ toolchains (Arduino-like) have incomplete/buggy support for `constexpr`
   in functions (especially when the function body uses float math or float->int conversions).
 - On such compilers this may compile very slowly, produce strange errors, or fail to compile at all.

Auto-detection:
 - We try to enable `constexpr` only when the compiler + language mode support the needed features.
 - Otherwise we fall back to `inline` (safe, but not a compile-time constant expression).

Overrides (pick one):
 - Preferred: define AMP_CONSTEXPR_LEVEL before including this header:
     0 = inline fallback (max compatibility)
     1 = constexpr enabled (requires C++14 relaxed constexpr)
     2 = constexpr enabled + `if constexpr` keyword enabled (requires C++17)
 - Legacy override: define AMP_CONSTEXPR directly (and optionally AMP_CONSTEXPR_KW).
   Example:
     #define AMP_CONSTEXPR constexpr
     #define AMP_CONSTEXPR_KW constexpr

Note:
 - This macro must be used ONLY for functions (not for variables/constants).
 - Replacing constexpr with inline means the function is no longer a compile-time constant expression.
*/
#ifndef AMP_CONSTEXPR

// AMP_CONSTEXPR_LEVEL controls how aggressive we are about constexpr usage.
// 0 = inline fallback (max compatibility)
// 1 = constexpr enabled (requires C++14 relaxed constexpr)
// 2 = constexpr enabled + `if constexpr` keyword enabled (requires C++17)
#ifndef AMP_CONSTEXPR_LEVEL
  // Reference: https://en.cppreference.com/w/cpp/feature_test
  #if defined(__cpp_if_constexpr) && (__cpp_if_constexpr >= 201606L)
    #define AMP_CONSTEXPR_LEVEL 2
    #ifdef AMP_CONFIG_WARNINGS
      #pragma message "AlphaMatrixPixels: AMP_CONSTEXPR_LEVEL=2. constexpr, full support (C++17)"
    #endif
  #elif defined(__cpp_constexpr) && (__cpp_constexpr >= 201304L)
    #define AMP_CONSTEXPR_LEVEL 1
    #ifdef AMP_CONFIG_WARNINGS
      #pragma message "AlphaMatrixPixels: AMP_CONSTEXPR_LEVEL=1. constexpr, partial support (C++14)"
    #endif
  #else
    #define AMP_CONSTEXPR_LEVEL 0
    #ifdef AMP_CONFIG_WARNINGS
      #pragma message "AlphaMatrixPixels: AMP_CONSTEXPR_LEVEL=0. constexpr disabled, inline fallback (C++11)"
    #endif
  #endif
#endif

#if (AMP_CONSTEXPR_LEVEL >= 1)
  #define AMP_CONSTEXPR constexpr
#else
  #define AMP_CONSTEXPR inline
#endif

#if (AMP_CONSTEXPR_LEVEL >= 2)
  #define AMP_CONSTEXPR_KW constexpr
#else
  // Empty: allows patterns like `if AMP_CONSTEXPR_KW (cond)` -> `if (cond)`
  #define AMP_CONSTEXPR_KW
#endif

// Optional informational warning:
// - Printed only when we had to fall back to inline
// - Printed only when AMP_CONFIG_WARNINGS is enabled by the user
// Rationale: fallback is expected on some embedded toolchains and should not spam console output.
#if (AMP_CONSTEXPR_LEVEL == 0) && defined(AMP_CONFIG_WARNINGS) && (AMP_CONFIG_WARNINGS)
  // AMP_CONSTEXPR fallback: informational (not an error).
  // On some embedded toolchains, constexpr functions (especially with float math or some
  // union/aggregate patterns) may compile very slowly, produce unexpected errors, or fail.
  // Falling back to inline keeps the build stable, but those functions won't be compile-time
  // constant expressions.
  #warning AlphaMatrixPixels: AMP_CONSTEXPR fell back to "inline" (constexpr disabled). See amp_macros.hpp for details.
#endif

#endif

// If the user overrides AMP_CONSTEXPR directly, they may not provide AMP_CONSTEXPR_KW.
// Provide a safe default to avoid compilation errors.
#ifndef AMP_CONSTEXPR_KW
  #define AMP_CONSTEXPR_KW
#endif

//TODO: WIP
//#if __cpp_constexpr >= 201603L


// Arduino PROGMEM support (AVR/ESP8266/ESP32).
// Platform-specific header inclusion for PROGMEM support.
#if defined(__AVR__)
    // AVR-based boards (Arduino Nano, Uno, etc.)
    #include <avr/pgmspace.h>
#elif defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32)
    // ESP8266/ESP32 boards
    #include <pgmspace.h>
#elif defined(ARDUINO)
    // Other Arduino platforms: Arduino.h should provide PROGMEM
    #include <Arduino.h>
#else
    // Non-Arduino context: PROGMEM may not be available
    // Define PROGMEM as empty and pgm_read functions as direct access for non-Arduino builds
    #define PROGMEM
    #define pgm_read_byte(addr) (*(const uint8_t *)(addr))
    #define pgm_read_word(addr) (*(const uint16_t *)(addr))
    #define pgm_read_dword(addr) (*(const uint32_t *)(addr))
#endif

// Fallback for F() when not provided by the framework (e.g. non-Arduino build).
#ifndef F
  #define F(str) (str)
#endif

namespace amp {
  #if defined(ARDUINO)
    // Arduino.h/WString.h already provide __FlashStringHelper; we only alias the pointer type.
    using tProgmemStrPtr = const __FlashStringHelper*;
  #else
    using tProgmemStrPtr = const char*;
  #endif
} // namespace amp

#ifdef __cpp_static_assert
    // C++ 17+
    #define AMP_STATIC_ASSERT static_assert
#else
    // C++ 11
    #include <cassert>
    #define AMP_STATIC_ASSERT(condition, message) static_assert(condition, message)
#endif

