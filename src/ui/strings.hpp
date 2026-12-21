// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <format>
#include <string>
#include <string_view>

namespace polarpins::core {
class IniDocument;
}

namespace polarpins::ui::strings {

inline constexpr wchar_t kAppName[] = L"Polar Pins";
inline constexpr wchar_t kLanguageDefault[] = L"English (default)";

enum class TextId : int {
#define POLARPINS_TEXT(name, key, english, shortcut) name,
#include "ui/strings.inc"
#undef POLARPINS_TEXT
    None,
};

// A string in the current interface language. Safe to read from any thread.
class Text {
public:
    constexpr Text() = default;
    constexpr explicit Text(TextId id) : id_(id) {}

    const wchar_t* c_str() const;
    std::wstring str() const { return c_str(); }

    operator const wchar_t*() const { return c_str(); }
    operator std::wstring_view() const { return c_str(); }
    operator std::wstring() const { return c_str(); }

private:
    TextId id_ = TextId::None;
};

#define POLARPINS_TEXT(name, key, english, shortcut) inline constexpr Text name{TextId::name};
#include "ui/strings.inc"
#undef POLARPINS_TEXT

// Formats a localized string with arguments. Accepts both lvalues and rvalues.
template <typename... Args>
std::wstring Format(Text text, const Args&... args) {
    return std::vformat(static_cast<std::wstring_view>(text), std::make_wformat_args(args...));
}

// A language the user can choose. The default language has an empty id.
struct LanguageChoice {
    std::wstring id;
    std::wstring name;
};

// Switches every string. Missing or malformed translations stay in English, and
// null means English.
void SetLanguage(const core::IniDocument* translation);

// The family of the font that the current language asks for, see
// core::LanguageFont, or an empty text: English and most other languages are
// shown in the font of the system. Like a Text, it can be read from any thread
// and stays valid.
const wchar_t* FontFamily();

// Asks all windows of the process to show their text in the current language.
void NotifyLanguageChanged();
UINT LanguageChangedMessage();

}  // namespace polarpins::ui::strings
