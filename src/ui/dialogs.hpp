// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace polarpins::ui {

// Empty if the dialog was canceled. The dialog has a filter for all supported
// formats, one for each of them, and one for all files.
std::vector<std::wstring> ShowOpenPicturesDialog(HWND owner);

// The open dialog adds the patterns of a filter to its name, in parentheses,
// when Explorer shows file name extensions. This takes them away from the item
// of the file type box that has this name and these patterns. The item keeps its
// place and its data, so choosing it still applies the filter.
void ShowFilterNameOnly(HWND fileTypes, std::wstring_view name, std::wstring_view patterns);

// Where to save a backup, with the name that is offered for it, and which one
// to restore. Nothing if the dialog was canceled.
std::optional<std::wstring> ShowSaveBackupDialog(HWND owner, const std::wstring& fileName);
std::optional<std::wstring> ShowOpenBackupDialog(HWND owner);

// For failures before the program's own windows can work.
void ShowErrorMessage(HWND owner, const std::wstring& text);

// An error after which the user may want to try again, while the program
// closes. Waits for the answer, and no other window can be used meanwhile.
bool AskToRetry(const std::wstring& text);

}  // namespace polarpins::ui
