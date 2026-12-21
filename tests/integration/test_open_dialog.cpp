// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <dlgs.h>
#include <objbase.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "core/pixel_buffer.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/dialogs.hpp"
#include "ui/strings.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

std::vector<std::wstring> Items(HWND comboBox) {
    std::vector<std::wstring> items;
    const int count = static_cast<int>(SendMessageW(comboBox, CB_GETCOUNT, 0, 0));
    for (int item = 0; item < count; ++item) {
        const LRESULT length = SendMessageW(comboBox, CB_GETLBTEXTLEN, item, 0);
        std::vector<wchar_t> text(static_cast<size_t>(length) + 1);
        SendMessageW(comboBox, CB_GETLBTEXT, item, reinterpret_cast<LPARAM>(text.data()));
        items.emplace_back(text.data());
    }
    return items;
}

bool StartsWith(const std::wstring& text, const std::wstring& start) {
    return text.compare(0, start.size(), start) == 0;
}

// What the file type box of the open dialog showed, read while the dialog was up.
struct SeenFileTypes {
    std::vector<std::wstring> items;
    std::wstring chosen;  // the text of the closed box
    int ticks = 0;
};

SeenFileTypes* g_seen = nullptr;

HWND FindOpenDialog() {
    HWND found = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND window, LPARAM result) -> BOOL {
            wchar_t className[16]{};
            GetClassNameW(window, className, 16);
            if (!IsWindowVisible(window) || wcscmp(className, L"#32770") != 0) {
                return TRUE;
            }
            *reinterpret_cast<HWND*>(result) = window;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

// Reads the file type box until the dialog has dealt with it, then closes the dialog.
void CALLBACK LookAtOpenDialog(HWND, UINT, UINT_PTR timer, DWORD) {
    SeenFileTypes& seen = *g_seen;
    const HWND dialog = FindOpenDialog();
    if (!dialog) {
        return;
    }
    const HWND fileTypes = GetDlgItem(dialog, cmb1);
    if (fileTypes) {
        seen.items = Items(fileTypes);
        wchar_t chosen[256]{};
        GetWindowTextW(fileTypes, chosen, 256);
        seen.chosen = chosen;
    }
    const bool settled =
        !seen.items.empty() && seen.items.front() == ui::strings::kFilterAllPictures.str();
    if (!settled && ++seen.ticks < 100) {
        return;
    }
    KillTimer(nullptr, timer);
    PostMessageW(dialog, WM_COMMAND, IDCANCEL, 0);
}

// The texts in the fields and lists of a dialog for backups, read while it was up.
struct SeenBackupDialog {
    std::wstring title;
    std::vector<std::wstring> texts;
    int ticks = 0;

    bool Shows(const std::wstring& start) const {
        return std::ranges::any_of(
            texts, [&start](const std::wstring& text) { return StartsWith(text, start); });
    }
};

SeenBackupDialog* g_seenBackup = nullptr;

// Reads the dialog until it shows its filter, then closes it.
void CALLBACK LookAtBackupDialog(HWND, UINT, UINT_PTR timer, DWORD) {
    SeenBackupDialog& seen = *g_seenBackup;
    const HWND dialog = FindOpenDialog();
    if (!dialog) {
        return;
    }
    wchar_t title[256]{};
    GetWindowTextW(dialog, title, 256);
    seen.title = title;
    seen.texts.clear();
    EnumChildWindows(
        dialog,
        [](HWND child, LPARAM result) -> BOOL {
            wchar_t text[256]{};
            SendMessageW(child, WM_GETTEXT, 256, reinterpret_cast<LPARAM>(text));
            reinterpret_cast<std::vector<std::wstring>*>(result)->emplace_back(text);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&seen.texts));
    if (!seen.Shows(ui::strings::kBackupFilter.str()) && ++seen.ticks < 100) {
        return;
    }
    KillTimer(nullptr, timer);
    PostMessageW(dialog, WM_COMMAND, IDCANCEL, 0);
}

HWND CreateFileTypeBox(const std::vector<std::wstring>& items) {
    const HWND box = CreateWindowExW(0, L"COMBOBOX", L"", WS_POPUP | CBS_DROPDOWNLIST, 0, 0, 300,
                                     200, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    for (size_t item = 0; item < items.size(); ++item) {
        SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(items[item].c_str()));
        SendMessageW(box, CB_SETITEMDATA, item, static_cast<LPARAM>(100 + item));
    }
    return box;
}

}  // namespace

TEST(FilterNameLosesOnlyThePatternsTheDialogAdded) {
    const bool ran = OnHiddenDesktop([] {
        const HWND box = CreateFileTypeBox(
            {L"All pictures (*.a;*.b)", L"All pictures (*.c)", L"A (*.a)", L"All files (*.*)"});
        SendMessageW(box, CB_SETCURSEL, 0, 0);

        ui::ShowFilterNameOnly(box, L"All pictures", L"*.a;*.b");
        CHECK((Items(box) == std::vector<std::wstring>{L"All pictures", L"All pictures (*.c)",
                                                       L"A (*.a)", L"All files (*.*)"}));
        for (int item = 0; item < 4; ++item) {
            CHECK(SendMessageW(box, CB_GETITEMDATA, item, 0) == 100 + item);
        }
        CHECK(SendMessageW(box, CB_GETCURSEL, 0, 0) == 0);
        wchar_t shown[64]{};
        GetWindowTextW(box, shown, 64);
        CHECK(std::wstring(shown) == L"All pictures");

        // Again, and with patterns the dialog did not add: nothing changes.
        ui::ShowFilterNameOnly(box, L"All pictures", L"*.a;*.b");
        ui::ShowFilterNameOnly(box, L"A", L"*.b");
        ui::ShowFilterNameOnly(box, L"Missing", L"*.*");
        CHECK((Items(box) == std::vector<std::wstring>{L"All pictures", L"All pictures (*.c)",
                                                       L"A (*.a)", L"All files (*.*)"}));

        // The selection stays where it was when another item changes.
        SendMessageW(box, CB_SETCURSEL, 3, 0);
        ui::ShowFilterNameOnly(box, L"A", L"*.a");
        CHECK(Items(box)[2] == L"A");
        CHECK(SendMessageW(box, CB_GETITEMDATA, 2, 0) == 102);
        CHECK(SendMessageW(box, CB_GETCURSEL, 0, 0) == 3);
        DestroyWindow(box);
    });
    CHECK(ran);
}

// The real dialog of the system, on the hidden desktop. Whether it adds the
// patterns to the names depends on the Explorer setting for file name
// extensions, so each name is checked both ways.
TEST(OpenPicturesDialogOffersEveryFormatAndNamesAllOfThemPlainly) {
    SeenFileTypes seen;
    std::vector<std::wstring> files{L"not canceled"};
    const bool ran = OnHiddenDesktop([&] {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        g_seen = &seen;
        const UINT_PTR timer = SetTimer(nullptr, 0, 50, LookAtOpenDialog);
        files = ui::ShowOpenPicturesDialog(nullptr);
        KillTimer(nullptr, timer);
        g_seen = nullptr;
        if (SUCCEEDED(com)) {
            CoUninitialize();
        }
    });
    CHECK(ran);
    CHECK(files.empty());

    const std::wstring allPictures = ui::strings::kFilterAllPictures.str();
    const auto formats = core::PictureFormats();
    CHECK(seen.items.size() == formats.size() + 2);
    if (seen.items.size() != formats.size() + 2) {
        return;
    }
    CHECK(seen.items.front() == allPictures);
    CHECK(seen.chosen == allPictures);
    for (size_t i = 0; i < formats.size(); ++i) {
        const std::wstring name(formats[i].name);
        const std::wstring withPatterns = name + L" (" + std::wstring(formats[i].patterns) + L")";
        const std::wstring& item = seen.items[i + 1];
        CHECK_FOR(item == name || item == withPatterns, item);
    }
    CHECK(StartsWith(seen.items.back(), ui::strings::kFilterAllFiles.str()));
}

// The real dialogs of the system again.
TEST(BackupDialogsAreAboutZipArchives) {
    for (const bool save : {true, false}) {
        SeenBackupDialog seen;
        std::optional<std::wstring> chosen = L"not canceled";
        const bool ran = OnHiddenDesktop([&] {
            const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            g_seenBackup = &seen;
            const UINT_PTR timer = SetTimer(nullptr, 0, 50, LookAtBackupDialog);
            chosen = save ? ui::ShowSaveBackupDialog(nullptr, L"Polar Pins 2026-11-30.zip")
                          : ui::ShowOpenBackupDialog(nullptr);
            KillTimer(nullptr, timer);
            g_seenBackup = nullptr;
            if (SUCCEEDED(com)) {
                CoUninitialize();
            }
        });
        CHECK(ran);
        CHECK(!chosen);
        CHECK(seen.title == (save ? ui::strings::kBackupDialogTitle.str()
                                  : ui::strings::kRestoreDialogTitle.str()));
        CHECK(seen.Shows(ui::strings::kBackupFilter.str()));
        // The name that is offered, which Explorer may show without its extension.
        CHECK(seen.Shows(L"Polar Pins 2026-11-30") == save);
    }
}
