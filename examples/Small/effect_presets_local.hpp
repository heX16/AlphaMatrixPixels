/*
Local wrapper for effect presets - reduces binary size by including only used effects.

Why: The main loadEffectPreset() function contains all effects (30+), which increases
binary size. By limiting the switch to only used effects, the compiler can optimize away
unused code, significantly reducing firmware size on memory-constrained Arduino devices.

Usage:
  1. Include: #include "effect_presets_local.hpp"
  2. Call: loadEffectPresetLocal(effectManager, 1);
  3. To specify effect list: edit `EFFECT_CASE_LIST(...)` in `loadEffectPresetLocal()`,
     add effect IDs as arguments: `EFFECT_CASE_LIST(1, 2, 3)`

Example:
  loadEffectPresetLocal(effectManager, 1); // Plasma
  loadEffectByIndexLocal(effectManager, 2); // GradientWaves
*/

#ifndef EFFECT_PRESETS_LOCAL_HPP
#define EFFECT_PRESETS_LOCAL_HPP

#include "effect_presets.hpp"
#include "effect_presets_local_macros.hpp"

constexpr uint8_t cEffectsCount = 3;

inline void loadEffectPresetLocal(csEffectManager& effectManager, uint16_t effectId, csMatrixPixels* matrixSecondBuffer = nullptr) {
    // Only effects listed here are compiled into binary
    switch (effectId) {
        EFFECT_CASE_LIST(1, 2, 3)
        default:
            break;
    }
}

inline void loadEffectByIndexLocal(csEffectManager& effectManager, uint8_t effectIndex) {
    switch (effectIndex) {
        case 1:
            loadEffectPresetLocal(effectManager, 1); // Plasma
            break;
        case 2:
            loadEffectPresetLocal(effectManager, 2); // GradientWaves
            break;
        case 3:
            loadEffectPresetLocal(effectManager, 3); // Snowfall
            break;
        default:
            break;
    }
}

#define EFFECT_PRESETS_LOCAL_MACROS_UNDEF
#include "effect_presets_local_macros.hpp"
#undef EFFECT_PRESETS_LOCAL_MACROS_UNDEF

#endif // EFFECT_PRESETS_LOCAL_HPP
