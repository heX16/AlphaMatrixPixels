#pragma once

#include <stdint.h>
#include "matrix_types.hpp"

namespace amp {

// Mapping pattern types for converting 2D matrix coordinates to 1D output index.
// Used by all output drivers (FastLED, WS2812, SPI, etc.).
enum class csMappingPattern {
    RowMajor,                    // Standard row-by-row: index = y * width + x
    ColumnMajor,                 // Column-by-column: index = x * height + y
    Serpentine,                  // Zigzag pattern (horizontal): odd rows reversed
    SerpentineHorizontal,        // Zigzag pattern (horizontal): odd rows reversed
    SerpentineHorizontalInverted, // Zigzag pattern (horizontal) with inverted Y: odd rows reversed, starting from bottom
    SerpentineVertical,          // Zigzag pattern (vertical): odd columns reversed
    SerpentineVerticalInverted   // Zigzag pattern (vertical) with inverted X: odd columns reversed, starting from right
};

// Custom mapping function type: (x, y, width, height) -> output index
// Returns the 1D index for a given 2D coordinate in a matrix of given dimensions.
// Precondition: width * height must be <= kMatrixPixelsMaxCount.
using tMappingFunc = tMatrixPixelsIndex (*)(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize width, tMatrixPixelsSize height);

// Map coordinates using row-major order (standard left-to-right, top-to-bottom).
// Formula: index = y * width + x
[[nodiscard]] inline tMatrixPixelsIndex mapRowMajor(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize width, tMatrixPixelsSize /*height*/) noexcept {
    // Under the contract (width * height <= kMatrixPixelsMaxCount), all intermediate results fit in tMatrixPixelsIndex.
    const tMatrixPixelsIndex rowStart = to_index(y * width);
    return to_index(rowStart + x);
}

// Map coordinates using column-major order (top-to-bottom, left-to-right).
// Formula: index = x * height + y
[[nodiscard]] inline tMatrixPixelsIndex mapColumnMajor(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize /*width*/, tMatrixPixelsSize height) noexcept {
    const tMatrixPixelsIndex colStart = to_index(x * height);
    return to_index(colStart + y);
}

// Map coordinates using serpentine (zigzag) pattern (horizontal): odd rows are reversed.
// Formula:
//   - Even rows (y % 2 == 0): index = y * width + x
//   - Odd rows (y % 2 == 1): index = y * width + (width - 1 - x)
[[nodiscard]] inline tMatrixPixelsIndex mapSerpentine(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize width, tMatrixPixelsSize /*height*/) noexcept {
    const tMatrixPixelsIndex rowStart = to_index(y * width);
    const tMatrixPixelsSize xMapped = (y & 1u) ? static_cast<tMatrixPixelsSize>(width - 1u - x) : x;
    return to_index(rowStart + xMapped);
}

// Map coordinates using serpentine (zigzag) pattern (horizontal) with inverted Y coordinate.
// Rows are processed from bottom to top, with odd rows (in inverted space) reversed.
// Formula:
//   - inverted_y = height - 1 - y
//   - Even inverted rows: index = inverted_y * width + x
//   - Odd inverted rows: index = inverted_y * width + (width - 1 - x)
[[nodiscard]] inline tMatrixPixelsIndex mapSerpentineHorizontalInverted(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize width, tMatrixPixelsSize height) noexcept {
    const tMatrixPixelsSize invertedY = static_cast<tMatrixPixelsSize>(height - 1u - y);
    const tMatrixPixelsIndex rowStart = to_index(invertedY * width);
    const tMatrixPixelsSize xMapped = (invertedY & 1u) ? static_cast<tMatrixPixelsSize>(width - 1u - x) : x;
    return to_index(rowStart + xMapped);
}

// Map coordinates using serpentine (zigzag) pattern (vertical): odd columns are reversed.
// Formula:
//   - Even columns (x % 2 == 0): index = x * height + y
//   - Odd columns (x % 2 == 1): index = x * height + (height - 1 - y)
[[nodiscard]] inline tMatrixPixelsIndex mapSerpentineVertical(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize /*width*/, tMatrixPixelsSize height) noexcept {
    const tMatrixPixelsIndex colStart = to_index(x * height);
    const tMatrixPixelsSize yMapped = (x & 1u) ? static_cast<tMatrixPixelsSize>(height - 1u - y) : y;
    return to_index(colStart + yMapped);
}

// Map coordinates using serpentine (zigzag) pattern (vertical) with inverted X coordinate.
// Columns are processed from right to left, with odd columns (in inverted space) reversed.
// Formula:
//   - inverted_x = width - 1 - x
//   - Even inverted columns: index = inverted_x * height + y
//   - Odd inverted columns: index = inverted_x * height + (height - 1 - y)
[[nodiscard]] inline tMatrixPixelsIndex mapSerpentineVerticalInverted(tMatrixPixelsSize x, tMatrixPixelsSize y, tMatrixPixelsSize width, tMatrixPixelsSize height) noexcept {
    const tMatrixPixelsSize invertedX = static_cast<tMatrixPixelsSize>(width - 1u - x);
    const tMatrixPixelsIndex colStart = to_index(invertedX * height);
    const tMatrixPixelsSize yMapped = (invertedX & 1u) ? static_cast<tMatrixPixelsSize>(height - 1u - y) : y;
    return to_index(colStart + yMapped);
}

// Get mapping function for a given pattern.
// Returns nullptr if pattern is invalid (should not happen with enum class).
// If customMapping is provided (not nullptr), it is returned directly, ignoring pattern.
[[nodiscard]] inline tMappingFunc getMappingFunc(csMappingPattern pattern, tMappingFunc customMapping = nullptr) noexcept {
    if (customMapping != nullptr) {
        return customMapping;
    }

    switch (pattern) {
        case csMappingPattern::RowMajor:
            return mapRowMajor;
        case csMappingPattern::ColumnMajor:
            return mapColumnMajor;
        case csMappingPattern::Serpentine:
        case csMappingPattern::SerpentineHorizontal:
            return mapSerpentine;
        case csMappingPattern::SerpentineHorizontalInverted:
            return mapSerpentineHorizontalInverted;
        case csMappingPattern::SerpentineVertical:
            return mapSerpentineVertical;
        case csMappingPattern::SerpentineVerticalInverted:
            return mapSerpentineVerticalInverted;
        default:
            return mapSerpentine;
    }
}

// Inverse mapping: convert 1D LED index back to matrix coordinates (x, y).
// This is the reverse of the map* functions above.
// On empty dimensions or an out-of-range index, x and y are set to 0.
inline void unmapLedIndex(
    tMatrixPixelsIndex index,
    tMatrixPixelsSize width,
    tMatrixPixelsSize height,
    csMappingPattern pattern,
    tMatrixPixelsCoord& x,
    tMatrixPixelsCoord& y
) noexcept {
    x = 0;
    y = 0;
    const tMatrixPixelsIndex pixelCount = matrix_pixel_count_checked(width, height);
    if (pixelCount == 0 || index >= pixelCount) {
        return;
    }

    switch (pattern) {
        case csMappingPattern::RowMajor: {
            y = to_coord(index / width);
            x = to_coord(index % width);
            break;
        }
        case csMappingPattern::ColumnMajor: {
            x = to_coord(index / height);
            y = to_coord(index % height);
            break;
        }
        case csMappingPattern::Serpentine:
        case csMappingPattern::SerpentineHorizontal: {
            y = to_coord(index / width);
            const tMatrixPixelsSize xInRow = to_size(index % width);
            x = (y & 1) ? to_coord(width - 1u - xInRow) : to_coord(xInRow);
            break;
        }
        case csMappingPattern::SerpentineHorizontalInverted: {
            const tMatrixPixelsSize invertedY = to_size(index / width);
            y = to_coord(height - 1u - invertedY);
            const tMatrixPixelsSize xInRow = to_size(index % width);
            x = (invertedY & 1u) ? to_coord(width - 1u - xInRow) : to_coord(xInRow);
            break;
        }
        case csMappingPattern::SerpentineVertical: {
            x = to_coord(index / height);
            const tMatrixPixelsSize yInCol = to_size(index % height);
            y = (x & 1) ? to_coord(height - 1u - yInCol) : to_coord(yInCol);
            break;
        }
        case csMappingPattern::SerpentineVerticalInverted: {
            const tMatrixPixelsSize invertedX = to_size(index / height);
            x = to_coord(width - 1u - invertedX);
            const tMatrixPixelsSize yInCol = to_size(index % height);
            y = (invertedX & 1u) ? to_coord(height - 1u - yInCol) : to_coord(yInCol);
            break;
        }
        default: {
            y = to_coord(index / width);
            const tMatrixPixelsSize xInRow = to_size(index % width);
            x = (y & 1) ? to_coord(width - 1u - xInRow) : to_coord(xInRow);
            break;
        }
    }
}

} // namespace amp
