// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/package.hpp"

#include <windows.h>
#include <appmodel.h>
#include <roapi.h>
#include <windows.storage.h>
#include <winstring.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>

namespace polarpins::win {

namespace storage = ABI::Windows::Storage;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Wrappers::HString;
using Microsoft::WRL::Wrappers::HStringReference;

bool IsPackaged() {
    UINT32 length = 0;
    return GetCurrentPackageFullName(&length, nullptr) == ERROR_INSUFFICIENT_BUFFER;
}

std::optional<std::filesystem::path> PackageDataDirectory() {
    if (!IsPackaged()) {
        return std::nullopt;
    }
    ComPtr<storage::IApplicationDataStatics> statics;
    ComPtr<storage::IApplicationData> data;
    ComPtr<storage::IStorageFolder> folder;
    ComPtr<storage::IStorageItem> item;
    HString path;
    if (FAILED(RoGetActivationFactory(
            HStringReference(RuntimeClass_Windows_Storage_ApplicationData).Get(),
            IID_PPV_ARGS(&statics))) ||
        FAILED(statics->get_Current(&data)) || FAILED(data->get_LocalFolder(&folder)) ||
        FAILED(folder.As(&item)) || FAILED(item->get_Path(path.GetAddressOf()))) {
        return std::filesystem::path();
    }
    return std::filesystem::path(path.GetRawBuffer(nullptr));
}

bool RestartAfterUpdates() {
    return SUCCEEDED(
        RegisterApplicationRestart(L"", RESTART_NO_CRASH | RESTART_NO_HANG | RESTART_NO_REBOOT));
}

}  // namespace polarpins::win
