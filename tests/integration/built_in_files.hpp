// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>

#include "win/content.hpp"
#include "win/file_io.hpp"

namespace polarpins::test {

inline std::wstring Lowercase(std::wstring text) {
    std::ranges::transform(text, text.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return text;
}

// The names of all files built into the program, as resources/content.rc
// lists them, in lower case.
inline std::vector<std::wstring> BuiltInNames() {
    std::vector<std::wstring> names;
    EnumResourceNamesW(
        GetModuleHandleW(nullptr), L"POLARPINS",
        [](HMODULE, LPCWSTR, LPWSTR name, LONG_PTR list) -> BOOL {
            if (!IS_INTRESOURCE(name)) {
                reinterpret_cast<std::vector<std::wstring>*>(list)->push_back(Lowercase(name));
            }
            return TRUE;
        },
        reinterpret_cast<LONG_PTR>(&names));
    std::ranges::sort(names);
    return names;
}

// The built-in files whose names end with the suffix, which is in lower case.
inline std::vector<std::wstring> BuiltInNamesEndingWith(std::wstring_view suffix) {
    std::vector<std::wstring> names = BuiltInNames();
    std::erase_if(names, [suffix](const std::wstring& name) { return !name.ends_with(suffix); });
    return names;
}

inline std::wstring BuiltInText(std::wstring_view name) {
    const auto bytes = win::FindContent(name);
    return bytes ? win::DecodeText(*bytes) : std::wstring{};
}

// A page of the help with a name and a version in the places that it has for them.
inline std::wstring HelpPageText(std::wstring_view name) {
    std::wstring text = BuiltInText(name);
    const auto fill = [&text](std::wstring_view mark, std::wstring_view with) {
        for (size_t at = text.find(mark); at != std::wstring::npos; at = text.find(mark, at)) {
            text.replace(at, mark.size(), with);
        }
    };
    fill(L"%APPNAME%", L"Polar Pins");
    fill(L"%VERSION%", L"1.2.3");
    return text;
}

}  // namespace polarpins::test
