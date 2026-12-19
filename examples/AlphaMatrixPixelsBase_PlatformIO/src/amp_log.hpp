#pragma once

// Serial log helper. Disabled builds compile calls to a no-op and drop the format strings.
// AMP_DEBUG_SERIAL comes from led_config.hpp or a PlatformIO build flag.

#if defined(AMP_DEBUG_SERIAL) && (AMP_DEBUG_SERIAL != 0)
  #define AMP_LOGF(...) Serial.printf(__VA_ARGS__)
#else
  #define AMP_LOGF(...) ((void)0)
#endif
