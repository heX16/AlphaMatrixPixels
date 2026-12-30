#pragma once

#include <stdint.h>

namespace amp {

using ::int32_t;
using ::uint16_t;

using tMatrixPixelsCoord = int32_t;
using tMatrixPixelsSize = uint16_t;
using tMatrixPixelsIndex = uint16_t;
using tTime = uint16_t;

// Maximum linear index value (valid indices are 0..kMatrixPixelsMaxIndex).
// For uint16_t: 32767. Keeping the maximum index in the lower half of the type range
// guarantees that adding two indices cannot overflow tMatrixPixelsIndex.
// For example: (65536 / 2) - 1.
constexpr tMatrixPixelsIndex kMatrixPixelsMaxIndex = 32767;

// Maximum addressable pixel/LED count (number of pixels).
// For uint16_t: 32768 (valid indices 0..32767).
constexpr tMatrixPixelsIndex kMatrixPixelsMaxCount = 32768;

// Calculate matrix pixel count (width * height) with overflow/range checks.
// Returns 0 when the matrix is empty or when the pixel count is not addressable under the current contract.
// Contract: valid indices are 0..kMatrixPixelsMaxIndex and valid counts are 0..kMatrixPixelsMaxCount.
[[nodiscard]] constexpr tMatrixPixelsIndex matrix_pixel_count_checked(tMatrixPixelsSize width, tMatrixPixelsSize height) noexcept {
    if (width == 0 || height == 0) {
        return 0;
    }

    // Prevent overflow in width * height (and enforce the max addressable count).
    // This keeps multiplication in the tMatrixPixelsIndex range on 16-bit platforms as well.
    const tMatrixPixelsSize maxWidthForHeight = static_cast<tMatrixPixelsSize>(kMatrixPixelsMaxCount / height);
    if (width > maxWidthForHeight) {
        return 0;
    }

    return static_cast<tMatrixPixelsIndex>(width * height);
}

template <typename T>
constexpr tMatrixPixelsCoord to_coord(T v) noexcept {
    return static_cast<tMatrixPixelsCoord>(v);
}

template <typename T>
constexpr tMatrixPixelsSize to_size(T v) noexcept {
    return static_cast<tMatrixPixelsSize>(v);
}

template <typename T>
constexpr tMatrixPixelsIndex to_index(T v) noexcept {
    return static_cast<tMatrixPixelsIndex>(v);
}

} // namespace amp


