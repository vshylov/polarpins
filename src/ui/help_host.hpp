// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <memory>
#include <optional>
#include <string_view>
#include <thread>

#include "ui/help_window.hpp"

namespace polarpins::ui {

// Runs the help window on its own thread. The photos share an input queue with Explorer, so
// nothing that takes time may run on their thread: the help reads its page, lays it out and
// decodes its pictures.
class HelpHost {
public:
    // The window gets the message after the help has closed.
    HelpHost(HWND notifyWindow, UINT notifyMessage);
    ~HelpHost();
    HelpHost(const HelpHost&) = delete;
    HelpHost& operator=(const HelpHost&) = delete;

    // Opens the help at the topic, or brings the open window to it. A window that is opening
    // goes to the topic once it is open. The size is for a window that this call opens.
    void Show(std::wstring_view topic, const HelpGeometry& geometry);

    // What the pictures of the help show that only the program around it knows. An open
    // window draws them again with it, and the next one opens with it.
    void SetScenes(HelpSceneSetting scenes);

    // The size of the window that closed last, once.
    std::optional<HelpGeometry> TakeGeometry();

    // Closes the window and waits a moment for the thread.
    void Shutdown();

private:
    struct State;

    std::shared_ptr<State> state_;
    std::thread thread_;
    HWND notifyWindow_;
    UINT notifyMessage_;
};

}  // namespace polarpins::ui
