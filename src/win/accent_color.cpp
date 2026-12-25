// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/accent_color.hpp"

#include <roapi.h>
#include <windows.ui.viewmanagement.h>
#include <winstring.h>
#include <wrl/client.h>

#include <cwchar>

namespace polarpins::win {
namespace {

namespace vm = ABI::Windows::UI::ViewManagement;
using Microsoft::WRL::ComPtr;

ComPtr<vm::IUISettings3> CreateSettings() {
    const wchar_t* const name = RuntimeClass_Windows_UI_ViewManagement_UISettings;
    HSTRING_HEADER header{};
    HSTRING className = nullptr;
    if (FAILED(WindowsCreateStringReference(name, static_cast<UINT32>(wcslen(name)), &header,
                                            &className))) {
        return nullptr;
    }
    ComPtr<IInspectable> instance;
    ComPtr<vm::IUISettings3> settings;
    if (FAILED(RoActivateInstance(className, &instance)) || FAILED(instance.As(&settings))) {
        return nullptr;
    }
    return settings;
}

}  // namespace

std::optional<AccentColors> ReadAccentColors() {
    const ComPtr<vm::IUISettings3> settings = CreateSettings();
    ABI::Windows::UI::Color accent{};
    ABI::Windows::UI::Color darker{};
    ABI::Windows::UI::Color lighter{};
    if (!settings || FAILED(settings->GetColorValue(vm::UIColorType_Accent, &accent)) ||
        FAILED(settings->GetColorValue(vm::UIColorType_AccentDark1, &darker)) ||
        FAILED(settings->GetColorValue(vm::UIColorType_AccentLight2, &lighter))) {
        return std::nullopt;
    }
    return AccentColors{RGB(accent.R, accent.G, accent.B), RGB(darker.R, darker.G, darker.B),
                        RGB(lighter.R, lighter.G, lighter.B)};
}

}  // namespace polarpins::win
