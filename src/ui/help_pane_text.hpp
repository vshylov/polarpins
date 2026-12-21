// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

// The build leaves the COM headers out of windows.h, and UI Automation needs them.
#include <ole2.h>

#include <UIAutomation.h>
#include <wrl/client.h>

#include <cstddef>

namespace polarpins::ui {

class HelpPaneAccess;

// A part of the text of a help page, from one place of core::HelpReading to another, as UI
// Automation gives it to a screen reader: its letters, its look, where its lines are on the
// screen, and the parts of the page in it. A screen reader moves it by letters, words, lines and
// paragraphs, and compares it with other parts of the same text. It answers as long as the pane
// has the page that it was made for, and the page can have no selection.
Microsoft::WRL::ComPtr<ITextRangeProvider> MakeHelpTextRange(
    Microsoft::WRL::ComPtr<HelpPaneAccess> root, size_t start, size_t end);

}  // namespace polarpins::ui
