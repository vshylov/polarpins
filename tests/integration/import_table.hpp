// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <cstring>

namespace polarpins::test {

// The place in the test program through which its code calls a function of Windows. The code
// of the program is linked into the test program, so its calls go through there too. What
// Windows calls for itself does not: a library of Windows has a place of its own for every
// function that it calls, and that is the one found if the library is given.
inline void** ImportSlot(const char* function, HMODULE image = nullptr) {
    auto* const base = reinterpret_cast<BYTE*>(image ? image : GetModuleHandleW(nullptr));
    const auto* const dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* const headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& directory =
        headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (directory.VirtualAddress == 0) {
        return nullptr;
    }
    const auto* library =
        reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + directory.VirtualAddress);
    for (; library->Name != 0; ++library) {
        if (library->OriginalFirstThunk == 0) {
            continue;
        }
        const auto* name =
            reinterpret_cast<const IMAGE_THUNK_DATA*>(base + library->OriginalFirstThunk);
        auto* slot = reinterpret_cast<IMAGE_THUNK_DATA*>(base + library->FirstThunk);
        for (; name->u1.AddressOfData != 0; ++name, ++slot) {
            if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal)) {
                continue;
            }
            const auto* byName =
                reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + name->u1.AddressOfData);
            if (std::strcmp(byName->Name, function) == 0) {
                return reinterpret_cast<void**>(&slot->u1.Function);
            }
        }
    }
    return nullptr;
}

// Puts a function into the place and gives the one that was there, or nothing if the test
// program, or the library given, has no such place. Windows keeps the table from being written
// to, so that is allowed for a moment. Another thread may come by at any time: have everything
// that the function needs ready before it is in place.
inline void* ExchangeImport(const char* function, void* replacement, HMODULE image = nullptr) {
    void** const slot = ImportSlot(function, image);
    DWORD protection = 0;
    if (!slot || !VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection)) {
        return nullptr;
    }
    void* const before = *slot;
    *slot = replacement;
    VirtualProtect(slot, sizeof(*slot), protection, &protection);
    return before;
}

}  // namespace polarpins::test
