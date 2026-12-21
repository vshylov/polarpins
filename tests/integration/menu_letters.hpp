// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <format>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/ini_document.hpp"
#include "test_framework.hpp"
#include "ui/strings.hpp"

// Whether every item of a menu can be chosen with a letter of its own. When two
// items of one level have the same access letter, pressing it only moves the
// selection between them, and neither is chosen. In a language that nobody here
// reads, nobody would report it.
//
// The levels are those of the real menu bar of a window, walked after the window
// has taken each language: the texts do not say which menu an item is in.

namespace polarpins::test {

namespace menu_letters {

// The key of each text, in the order of ui::strings::TextId.
inline constexpr const wchar_t* kKeys[] = {
#define POLARPINS_TEXT(name, key, english, shortcut) key,
#include "ui/strings.inc"
#undef POLARPINS_TEXT
};

// The letter after the & of the access mark, or 0 for a text without one. && is a plain &.
inline wchar_t AccessLetter(std::wstring_view text) {
    for (size_t i = 0; i + 1 < text.size(); ++i) {
        if (text[i] == L'&') {
            if (text[i + 1] != L'&') {
                return text[i + 1];
            }
            ++i;
        }
    }
    return 0;
}

// Windows takes a letter and the same one in the other case for one access letter.
inline wchar_t Folded(wchar_t letter) {
    wchar_t upper = letter;
    LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_UPPERCASE, &letter, 1, &upper, 1, nullptr, nullptr,
                  0);
    return upper;
}

// The letter as the console of any Windows can show it.
inline std::wstring Spelled(wchar_t letter) {
    std::wstring spelled = std::format(L"U+{:04X}", static_cast<unsigned>(letter));
    if (letter > L' ' && letter < 0x7F) {
        spelled += std::format(L" '{}'", letter);
    }
    return spelled;
}

// The key of the text that an item shows in the current language, so that the
// report can be read in any console. Two windows can show the same text, so a key
// of this window comes first.
inline std::wstring KeyOf(std::wstring_view shown, std::wstring_view windowKeys) {
    std::wstring found;
    for (int i = 0; i < static_cast<int>(ui::strings::TextId::None); ++i) {
        if (shown != ui::strings::Text(static_cast<ui::strings::TextId>(i)).c_str()) {
            continue;
        }
        if (std::wstring_view(kKeys[i]).starts_with(windowKeys)) {
            return kKeys[i];
        }
        if (found.empty()) {
            found = kKeys[i];
        }
    }
    return found.empty() ? L"an item without a text of the list" : found;
}

// Adds the items of this level and of the levels below it that share a letter
// with an item before them in their level. Returns how many items have a letter.
inline int FindSharedLetters(HMENU menu, std::wstring_view windowKeys,
                             std::vector<std::wstring>& shared) {
    int lettered = 0;
    std::map<wchar_t, std::wstring> owners;  // the folded letter, and the key that has it
    const int count = GetMenuItemCount(menu);
    for (int i = 0; i < count; ++i) {
        if (const HMENU inner = GetSubMenu(menu, i)) {
            lettered += FindSharedLetters(inner, windowKeys, shared);
        }
        wchar_t text[256]{};
        GetMenuStringW(menu, static_cast<UINT>(i), text, 256, MF_BYPOSITION);
        const wchar_t letter = AccessLetter(text);
        if (!letter) {
            continue;
        }
        ++lettered;
        const std::wstring key = KeyOf(text, windowKeys);
        if (const auto [owner, isNew] = owners.try_emplace(Folded(letter), key); !isNew) {
            shared.push_back(owner->second + L" and " + key + L" have " + Spelled(letter));
        }
    }
    return lettered;
}

inline void CheckMenuBar(HWND window, std::wstring_view windowKeys, const std::wstring& language) {
    std::vector<std::wstring> shared;
    const int lettered = FindSharedLetters(GetMenu(window), windowKeys, shared);
    CHECK_FOR(lettered > 0, language);
    std::wstring report = language;
    for (const std::wstring& pair : shared) {
        report += L"\n    " + pair;
    }
    CHECK_FOR(shared.empty(), report);
}

}  // namespace menu_letters

// Changes the language of the window to English and to every built-in one in turn,
// and checks its menu bar in each. windowKeys starts the keys of its texts, such
// as "CropBoard.". The window is in English again afterwards.
inline void CheckAccessLettersInEveryLanguage(HWND window, std::wstring_view windowKeys) {
    ui::strings::SetLanguage(nullptr);
    SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
    menu_letters::CheckMenuBar(window, windowKeys, L"English");
    for (const std::wstring& file : BuiltInNamesEndingWith(L".ini")) {
        const core::IniDocument texts = core::IniDocument::Parse(BuiltInText(file));
        ui::strings::SetLanguage(&texts);
        SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
        menu_letters::CheckMenuBar(window, windowKeys, file);
    }
    ui::strings::SetLanguage(nullptr);
    SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
}

}  // namespace polarpins::test
