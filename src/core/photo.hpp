// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>

#include "core/color.hpp"

namespace polarpins::core {

using PhotoId = int;

inline constexpr float kDefaultSideLength = 250;
inline constexpr float kMinSideLength = 72;
inline constexpr int kMaxFontSize = 20;

// The long side of a photo's picture is at most this many times its short
// side. A longer one would be a strip on the desktop: without a frame, a photo
// of the least size would be a few pixels thick and hard to take hold of.
inline constexpr int kMaxSideRatio = 4;

// Whether a picture of this size, or the part of one that a photo shows, may be
// given to a photo. Photos that are there already keep the shape they have
// until their picture is changed: older profiles must keep working.
inline bool IsAcceptableShape(int width, int height) {
    const long long wide = width;
    const long long high = height;
    return wide > 0 && high > 0 && wide <= high * kMaxSideRatio && high <= wide * kMaxSideRatio;
}

enum class TextAlign { Left, Center, Right };

struct PhotoFont {
    std::wstring name = L"Trebuchet MS";
    int size = 13;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strikeout = false;

    bool operator==(const PhotoFont&) const = default;
};

struct PhotoStyle {
    int frameWidth = 6;   // percent of the side length
    int shadowWidth = 8;  // logical pixels
    Color background{255, 235, 235, 235};
    Color shadow{255, 0, 0, 0};
    Color textColor{255, 0, 0, 0};
    PhotoFont font;
    std::wstring text;
    TextAlign textAlign = TextAlign::Center;
    bool texturedBackground = true;

    bool operator==(const PhotoStyle&) const = default;
};

// centerX/centerY are the center of the photo in physical screen pixels.
struct PhotoPlacement {
    double centerX = 0;
    double centerY = 0;
    // Logical pixels: the width of a photo whose picture is wider than high, the
    // height of any other. The shadow lies around the photo and is not counted.
    float sideLength = kDefaultSideLength;
    float maxSideLength = 0;  // logical pixels, 0 means no limit
    float angle = 0;          // degrees, clockwise
};

// The visible part of the picture as fractions of its size. A zero width or
// height means "up to the full size".
struct CropRatio {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;

    bool operator==(const CropRatio&) const = default;
};

inline float ClampSideLength(float value, float maxSideLength) {
    if (value < kMinSideLength) {
        return kMinSideLength;
    }
    if (maxSideLength > 0 && value > maxSideLength) {
        return maxSideLength < kMinSideLength ? kMinSideLength : maxSideLength;
    }
    return value;
}

}  // namespace polarpins::core
