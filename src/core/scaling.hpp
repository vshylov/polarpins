// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

namespace polarpins::core {

// value * numerator / denominator, rounded to the nearest integer with halves
// away from zero, the way MulDiv does it. The denominator must be positive.
inline int MulDivRounded(int value, int numerator, int denominator) {
    const long long product = static_cast<long long>(value) * numerator;
    const long long half = denominator / 2;
    return static_cast<int>(product >= 0 ? (product + half) / denominator
                                         : (product - half) / denominator);
}

// Logical pixels, as at 96 DPI, in physical pixels at the given DPI.
inline int ScaleForDpi(int logical, int dpi) {
    return MulDivRounded(logical, dpi, 96);
}

}  // namespace polarpins::core
