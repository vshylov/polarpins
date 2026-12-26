// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include "import_table.hpp"

namespace polarpins::test {

// While it lives, the program believes that a contrast theme is on. Windows
// and its controls do not, and no setting of the user is touched.
class ContrastTheme {
public:
    ContrastTheme() {
        real_ = reinterpret_cast<Parameters>(
            ExchangeImport(kFunction, reinterpret_cast<void*>(&WithAContrastTheme)));
    }
    ~ContrastTheme() {
        if (real_) {
            ExchangeImport(kFunction, reinterpret_cast<void*>(real_));
            real_ = nullptr;
        }
    }
    ContrastTheme(const ContrastTheme&) = delete;
    ContrastTheme& operator=(const ContrastTheme&) = delete;

    bool on() const { return real_ != nullptr; }

private:
    using Parameters = BOOL(WINAPI*)(UINT, UINT, PVOID, UINT);

    static BOOL WINAPI WithAContrastTheme(UINT action, UINT size, PVOID data, UINT flags) {
        if (action == SPI_GETHIGHCONTRAST) {
            static_cast<HIGHCONTRASTW*>(data)->dwFlags = HCF_HIGHCONTRASTON;
            return TRUE;
        }
        return real_(action, size, data, flags);
    }

    static constexpr char kFunction[] = "SystemParametersInfoW";
    static inline Parameters real_ = nullptr;
};

}  // namespace polarpins::test
