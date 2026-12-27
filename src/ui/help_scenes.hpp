// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/pixel_buffer.hpp"
#include "ui/strings.hpp"

namespace polarpins::ui {

// The pictures of the help. The program draws them when a page shows them, as it is then: in
// its language, in its light or dark palette or the colors of a contrast theme, and at the
// display scale of the monitor. They show its own windows, which are made for the picture and
// never shown (ui/window_picture.hpp), its menus (ui/menu_picture.hpp) and photos as it draws
// them on the desktop, with the photos of resources/help/photos in them. See decision 0116.

// What the pictures show that only the program around the help knows.
struct HelpSceneSetting {
    // The languages that the Settings window offers, and the id of the current one.
    std::vector<strings::LanguageChoice> languages;
    std::wstring language;
    // The resources of the icons for the notification area, on a light taskbar and on a dark
    // one. Without them the picture of the taskbar has no icon.
    int trayIconOnLight = 0;
    int trayIconOnDark = 0;
};

// A picture by its name.
struct HelpScene {
    std::wstring_view name;
    bool hasText;  // texts of the interface, so it differs with the language
};

// All of them, in the order of the help.
std::span<const HelpScene> HelpScenes();

// Draws a picture for the monitor that the window is on, or the main one without a window, in
// pixels of the screen with clear pixels around what it shows. Empty for a name that no
// picture has, and if the picture cannot be made.
//
// For the thread of the help or of a tool, with COM: it makes windows of the program, reads
// pictures and takes some tens of milliseconds, so it is not for the thread of the photos.
core::PixelBuffer DrawHelpScene(std::wstring_view name, HWND beside,
                                const HelpSceneSetting& setting);

}  // namespace polarpins::ui
