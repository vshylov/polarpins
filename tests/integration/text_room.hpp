// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/ini_document.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"

// Whether the texts of a window have room in every language. A text that is
// cut looks plausible in a language that nobody here reads, so a person would
// not report it.

namespace polarpins::test {

struct KeyedText {
    const wchar_t* key;
    const wchar_t* english;
};

// Every text of the program, straight from the list the program is built from.
inline constexpr KeyedText kAllTexts[] = {
#define POLARPINS_TEXT(name, key, english, shortcut) {key, english},
#include "ui/strings.inc"
#undef POLARPINS_TEXT
};

// How long a translation of an English text of the given length can get. Short
// texts grow the most: a word of five letters is often one of fifteen
// elsewhere. These are the shares that guides for translators give.
constexpr size_t LengthOfATranslation(size_t english) {
    const size_t percent = english <= 10   ? 200
                           : english <= 20 ? 100
                           : english <= 30 ? 80
                           : english <= 50 ? 60
                           : english <= 70 ? 40
                                           : 30;
    return english + (english * percent + 99) / 100;
}

// The text as a language file has it, with words added that mean nothing. They
// go before the punctuation that ends the text.
inline std::wstring Lengthened(std::wstring_view english) {
    constexpr std::wstring_view kWords = L"edoras niquel tambo vireu ";
    constexpr std::wstring_view kEnds = L".:?!";
    std::wstring text;
    size_t length = 0;
    for (size_t i = 0; i < english.size(); ++i) {
        if (english.substr(i, 2) == L"{}") {
            text += L"%s";
            ++i;
        } else if (english[i] == L'\n') {
            text += L"\\n";
        } else if (english[i] == L'%') {
            text += L"%%";
        } else {
            text += english[i];
            ++length;
        }
    }
    std::wstring added = L" ";
    for (size_t i = 0; length + added.size() < LengthOfATranslation(length); ++i) {
        added += kWords[i % kWords.size()];
    }
    while (added.ends_with(L' ')) {
        added.pop_back();
    }
    size_t end = text.size();
    while (end > 0 && kEnds.find(text[end - 1]) != std::wstring_view::npos) {
        --end;
    }
    text.insert(end, added);
    return text;
}

// A language that nobody speaks: every text of the program, as much longer
// than the English one as a translation can be.
inline core::IniDocument LongLanguage() {
    core::IniDocument language;
    language.Set(L"Main", L"Name", L"Long");
    for (const KeyedText& text : kAllTexts) {
        // The name of a help page is a text too, and has to stay what it is.
        const std::wstring_view english = text.english;
        if (!english.ends_with(L".htm")) {
            language.Set(L"Strings", text.key, Lengthened(english));
        }
    }
    return language;
}

struct TestLanguage {
    std::wstring name;
    core::IniDocument texts;
};

// The languages that the windows are tried in: the long one, and every one
// built into the program.
inline std::vector<TestLanguage> LanguagesToFit() {
    std::vector<TestLanguage> languages;
    languages.push_back({L"the long language", LongLanguage()});
    for (const std::wstring& file : BuiltInNamesEndingWith(L".ini")) {
        languages.push_back({file, core::IniDocument::Parse(BuiltInText(file))});
    }
    return languages;
}

namespace text_room {

inline std::wstring TextOf(HWND window) {
    std::wstring text(static_cast<size_t>(GetWindowTextLengthW(window)), L'\0');
    if (!text.empty()) {
        GetWindowTextW(window, text.data(), static_cast<int>(text.size()) + 1);
    }
    return text;
}

inline bool IsOfClass(HWND window, const wchar_t* name) {
    wchar_t given[32]{};
    return GetClassNameW(window, given, 32) &&
           CompareStringOrdinal(given, -1, name, -1, TRUE) == CSTR_EQUAL;
}

// The width of one line of the text in the font of the control, in pixels.
inline int WidthOfText(HWND control, const std::wstring& text, bool withAccessMark) {
    const HDC dc = GetDC(control);
    const auto font = reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0));
    const HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
    RECT rect{};
    DrawTextW(dc, text.c_str(), -1, &rect,
              DT_CALCRECT | DT_SINGLELINE | (withAccessMark ? 0 : DT_NOPREFIX));
    if (previous) {
        SelectObject(dc, previous);
    }
    ReleaseDC(control, dc);
    return rect.right - rect.left;
}

}  // namespace text_room

// What is wrong with the texts that the controls of the window show in one
// line: labels, push buttons and check boxes. A text has to fit into its
// control, nothing else may lie over it, and its parent has to show it up to
// both ends. Controls that show a picture, or that cut a text with dots on
// purpose, are left out, and so is what the user types or chooses.
inline std::vector<std::wstring> CrampedTexts(HWND window) {
    using namespace text_room;
    constexpr int kLeastButtonMargin = 6;  // logical pixels at each end of a button's text
    std::vector<HWND> controls;
    EnumChildWindows(
        window,
        [](HWND child, LPARAM list) -> BOOL {
            reinterpret_cast<std::vector<HWND>*>(list)->push_back(child);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&controls));

    std::vector<std::wstring> faults;
    for (const HWND control : controls) {
        const std::wstring text = TextOf(control);
        if (!IsWindowVisible(control) || text.empty()) {
            continue;
        }
        const LONG_PTR style = GetWindowLongPtrW(control, GWL_STYLE);
        const int dpi = static_cast<int>(GetDpiForWindow(control));
        RECT bounds{};
        GetWindowRect(control, &bounds);
        const int room = bounds.right - bounds.left;
        int needed = 0;
        // Where the text is, in the pixels of the screen.
        RECT shown = bounds;
        if (IsOfClass(control, WC_BUTTONW)) {
            const LONG_PTR type = style & BS_TYPEMASK;
            if (style & BS_PUSHLIKE) {
                continue;
            }
            if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON) {
                const int width = WidthOfText(control, text, true);
                needed = width + MulDiv(kLeastButtonMargin, dpi, 96) * 2;
                shown.left = bounds.left + (room - width) / 2;
                shown.right = shown.left + width;
            } else if (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX || type == BS_3STATE ||
                       type == BS_AUTO3STATE) {
                needed =
                    MulDiv(ui::kCheckBoxPadding + ui::kCheckBoxSide + ui::kCheckBoxGap, dpi, 96) +
                    WidthOfText(control, text, true);
                shown.right = bounds.left + needed;
            } else {
                continue;
            }
        } else if (IsOfClass(control, WC_STATICW)) {
            const LONG_PTR type = style & SS_TYPEMASK;
            const bool isText = type == SS_LEFT || type == SS_CENTER || type == SS_RIGHT ||
                                type == SS_SIMPLE || type == SS_LEFTNOWORDWRAP;
            if (!isText || (style & SS_ELLIPSISMASK)) {
                continue;
            }
            needed = WidthOfText(control, text, !(style & SS_NOPREFIX));
            if (type == SS_CENTER) {
                shown.left = bounds.left + (room - needed) / 2;
            } else if (type == SS_RIGHT) {
                shown.left = bounds.right - needed;
            }
            shown.right = shown.left + needed;
        } else {
            continue;
        }

        const std::wstring name = L"\"" + text + L"\"";
        if (needed > room) {
            faults.push_back(name + L" needs " + std::to_wstring(needed) + L" pixels and has " +
                             std::to_wstring(room));
        }
        const HWND parent = GetParent(control);
        for (const HWND other : controls) {
            RECT place{};
            RECT common{};
            if (other != control && GetParent(other) == parent && IsWindowVisible(other) &&
                GetWindowRect(other, &place) && IntersectRect(&common, &shown, &place)) {
                faults.push_back(name + L" lies under another control, \"" + TextOf(other) + L"\"");
            }
        }
        RECT frame{};
        GetClientRect(parent, &frame);
        MapWindowPoints(parent, nullptr, reinterpret_cast<POINT*>(&frame), 2);
        if (shown.left < frame.left || shown.right > frame.right) {
            faults.push_back(name + L" reaches out of its window");
        }
    }
    return faults;
}

// The window as it is now.
inline void CheckTextRoom(HWND window, const std::wstring& what) {
    PaintPending();
    for (const std::wstring& fault : CrampedTexts(window)) {
        CHECK_FOR(fault.empty(), what + L": " + fault);
    }
}

// The window in every language that it changes to while it is open, and in
// English again.
inline void CheckTextRoomAsLanguagesChange(HWND window, const std::wstring& what) {
    CheckTextRoom(window, what + L" as it opened");
    for (const TestLanguage& language : LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
        CheckTextRoom(window, what + L" changed to " + language.name);
    }
    ui::strings::SetLanguage(nullptr);
    SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
    CheckTextRoom(window, what + L" back in English");
}

}  // namespace polarpins::test
