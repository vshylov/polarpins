// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/auto_start.hpp"

#include <windows.h>

#include <string_view>
#include <vector>

namespace polarpins::win {
namespace {

class RegistryKey {
public:
    RegistryKey(const std::wstring& path, REGSAM access, bool create) {
        const LSTATUS status =
            create ? RegCreateKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, nullptr, 0, access,
                                     nullptr, &key_, nullptr)
                   : RegOpenKeyExW(HKEY_CURRENT_USER, path.c_str(), 0, access, &key_);
        if (status != ERROR_SUCCESS) {
            key_ = nullptr;
        }
    }
    ~RegistryKey() {
        if (key_) {
            RegCloseKey(key_);
        }
    }
    RegistryKey(const RegistryKey&) = delete;
    RegistryKey& operator=(const RegistryKey&) = delete;

    HKEY get() const { return key_; }

private:
    HKEY key_ = nullptr;
};

std::wstring_view WithoutQuotes(std::wstring_view text) {
    if (text.size() >= 2 && text.front() == L'"' && text.back() == L'"') {
        return text.substr(1, text.size() - 2);
    }
    return text;
}

bool SamePath(std::wstring_view a, std::wstring_view b) {
    return CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b.data(),
                                static_cast<int>(b.size()), TRUE) == CSTR_EQUAL;
}

}  // namespace

AutoStart::AutoStart(std::wstring valueName, std::filesystem::path program, std::wstring keyPath)
    : valueName_(std::move(valueName)),
      program_(std::move(program)),
      keyPath_(std::move(keyPath)) {}

bool AutoStart::IsRegistered() const {
    const RegistryKey key(keyPath_, KEY_QUERY_VALUE, false);
    if (!key.get()) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    if (RegQueryValueExW(key.get(), valueName_.c_str(), nullptr, &type, nullptr, &size) !=
            ERROR_SUCCESS ||
        (type != REG_SZ && type != REG_EXPAND_SZ) || size == 0) {
        return false;
    }
    std::vector<wchar_t> buffer(size / sizeof(wchar_t) + 1, L'\0');
    if (RegQueryValueExW(key.get(), valueName_.c_str(), nullptr, nullptr,
                         reinterpret_cast<BYTE*>(buffer.data()), &size) != ERROR_SUCCESS) {
        return false;
    }
    return SamePath(WithoutQuotes(buffer.data()), program_.native());
}

bool AutoStart::Register() const {
    const RegistryKey key(keyPath_, KEY_SET_VALUE, true);
    if (!key.get()) {
        return false;
    }
    const std::wstring command = L"\"" + program_.native() + L"\"";
    return RegSetValueExW(key.get(), valueName_.c_str(), 0, REG_SZ,
                          reinterpret_cast<const BYTE*>(command.c_str()),
                          static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t))) ==
           ERROR_SUCCESS;
}

bool AutoStart::Unregister() const {
    if (!IsRegistered()) {
        return true;
    }
    const RegistryKey key(keyPath_, KEY_SET_VALUE, false);
    return key.get() && RegDeleteValueW(key.get(), valueName_.c_str()) == ERROR_SUCCESS;
}

}  // namespace polarpins::win
