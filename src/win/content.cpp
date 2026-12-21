// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/content.hpp"

#include <windows.h>

#include <string>

namespace polarpins::win {

std::optional<std::string_view> FindContent(std::wstring_view name) {
    // A leading # would be read as a numeric resource id.
    if (name.empty() || name.front() == L'#') {
        return std::nullopt;
    }
    const std::wstring key(name);
    const HMODULE program = GetModuleHandleW(nullptr);
    const HRSRC resource = FindResourceW(program, key.c_str(), L"POLARPINS");
    if (!resource) {
        return std::nullopt;
    }
    const HGLOBAL loaded = LoadResource(program, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    if (!data) {
        return std::nullopt;
    }
    return std::string_view(static_cast<const char*>(data), SizeofResource(program, resource));
}

}  // namespace polarpins::win
