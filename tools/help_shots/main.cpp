// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// Writes the pictures of the help into files: the program draws them itself when a page shows
// them (ui/help_scenes.hpp), and this tool has it draw them all, in every language. The site
// and the README show some of them, and the pages of the help say how large they are. Run it
// through tools\make_screenshots.ps1.

#include <windows.h>
#include <objbase.h>

#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "app/language_catalog.hpp"
#include "app/resource.hpp"
#include "render/gdiplus_session.hpp"
#include "render/image_codec.hpp"
#include "ui/help_scenes.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/window_icons.hpp"

using namespace polarpins;

namespace {

// What the help page of the current language has in its name after that of
// the English one, such as _ru. Its pictures have the same.
std::wstring LanguageSuffix() {
    const std::wstring page = std::filesystem::path(ui::strings::kHelpPage.str()).stem();
    constexpr std::wstring_view kEnglishPage = L"help";
    if (!page.starts_with(kEnglishPage)) {
        throw std::runtime_error("A help page has an unexpected name");
    }
    return page.substr(kEnglishPage.size());
}

// The menus of a window are in the font of Windows, whatever the language of the program is. A
// Windows in Japanese, Chinese or Korean has a font of that language there. Windows Sandbox is
// in English, and it does not even link such fonts to its own one: the Japanese and the Chinese
// menus came out as rows of empty boxes. As long as this lives, the menus are in the font that
// the current language names for the windows, if it names one. That is a setting of the whole
// session of Windows, so it has to be asked for, and it is meant for the sandbox alone.
class MenuFonts {
public:
    MenuFonts() {
        if (!SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(usual_), &usual_, 0)) {
            throw std::runtime_error("Windows does not tell the font of its menus");
        }
    }
    MenuFonts(const MenuFonts&) = delete;
    MenuFonts& operator=(const MenuFonts&) = delete;
    ~MenuFonts() { Set(usual_.lfMenuFont); }

    // To call after every change of the language.
    void FollowLanguage() const {
        if (!Set(ui::chrome::InterfaceFont(usual_.lfMenuFont))) {
            throw std::runtime_error("Windows does not take a font for its menus");
        }
    }

private:
    bool Set(const LOGFONTW& font) const {
        NONCLIENTMETRICSW metrics = usual_;
        metrics.lfMenuFont = font;
        // Not saved for the user, and no other program is told.
        return SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0) != 0;
    }

    NONCLIENTMETRICSW usual_{sizeof(usual_)};
};

struct Asked {
    std::filesystem::path output;
    bool menuFonts = false;
    bool dark = false;
    bool english = false;   // the pictures of the English page alone
    bool contrast = false;  // also with a contrast theme of Windows
};

void MakePictures(const Asked& asked) {
    if (ui::chrome::CurrentPalette().highContrast && !asked.contrast) {
        throw std::runtime_error(
            "Turn off the contrast theme of Windows first, or ask for --contrast");
    }
    // Each window loads the icon in the sizes for its own scale.
    if (!FindResourceW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), RT_GROUP_ICON)) {
        throw std::runtime_error("The icon of the program is missing");
    }
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP);
    ui::chrome::UseDarkPalette(asked.dark);

    // Only the languages built into the program.
    const app::LanguageCatalog catalog(asked.output / L"no languages here");
    ui::HelpSceneSetting setting;
    setting.languages = catalog.List();
    setting.trayIconOnLight = IDI_TRAY_ON_LIGHT;
    setting.trayIconOnDark = IDI_TRAY_ON_DARK;
    render::ImageCodec codec;
    std::optional<MenuFonts> menuFonts;
    if (asked.menuFonts) {
        menuFonts.emplace();
    }

    // A table in CSV for the script. A picture is shown in the help at its size in logical
    // pixels. The last column is how long the program took to draw it: the help waits that
    // long for a picture that it shows for the first time.
    std::printf("Name,Width,Height,ShownWidth,ShownHeight,Scale,Milliseconds\n");
    for (const ui::strings::LanguageChoice& language : setting.languages) {
        if (asked.english && !language.id.empty()) {
            continue;
        }
        setting.language = language.id;
        catalog.Activate(language.id);
        if (menuFonts) {
            menuFonts->FollowLanguage();
        }
        const std::wstring suffix = LanguageSuffix();
        // A language without a help page of its own shows the English one.
        if (suffix.empty() && !language.id.empty()) {
            continue;
        }
        for (const ui::HelpScene& scene : ui::HelpScenes()) {
            if (!scene.hasText && !suffix.empty()) {
                continue;  // the English one serves every language
            }
            const std::filesystem::path name = std::wstring(scene.name) + suffix + L".png";
            const auto began = std::chrono::steady_clock::now();
            const core::PixelBuffer picture = ui::DrawHelpScene(scene.name, nullptr, setting);
            const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - began);
            if (picture.empty()) {
                throw std::runtime_error(name.string() + ": the program draws no such picture");
            }
            if (!codec.SavePng(asked.output / name, picture)) {
                throw std::runtime_error("Cannot save " + name.string());
            }
            const int dpi = static_cast<int>(GetDpiForSystem());
            std::printf("%ls,%d,%d,%d,%d,%d,%lld\n", name.c_str(), picture.width, picture.height,
                        MulDiv(picture.width, USER_DEFAULT_SCREEN_DPI, dpi),
                        MulDiv(picture.height, USER_DEFAULT_SCREEN_DPI, dpi),
                        MulDiv(100, dpi, USER_DEFAULT_SCREEN_DPI),
                        static_cast<long long>(took.count()));
        }
    }
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    Asked asked;
    bool understood = argc >= 2;
    const std::span<wchar_t*> words(argv, static_cast<size_t>(argc));
    for (const std::wstring_view word : words | std::views::drop(1)) {
        if (word == L"--menu-fonts") {
            asked.menuFonts = true;
        } else if (word == L"--dark") {
            asked.dark = true;
        } else if (word == L"--english") {
            asked.english = true;
        } else if (word == L"--contrast") {
            asked.contrast = true;
        } else if (!word.starts_with(L"--") && asked.output.empty()) {
            asked.output = word;
        } else {
            understood = false;
        }
    }
    if (!understood || asked.output.empty()) {
        std::fprintf(
            stderr,
            "Usage: polarpins_help_shots [--dark] [--english] [--contrast] [--menu-fonts]\n"
            "       <output folder>\n"
            "--dark makes the pictures in the dark palette, and --english those of the\n"
            "English page alone. With --contrast they are also made while Windows has a\n"
            "contrast theme, in its colors.\n"
            "--menu-fonts gives the menus of Windows the font of each language while its\n"
            "pictures are made. It changes a setting of the whole session of Windows:\n"
            "use it in Windows Sandbox only.\n");
        return 2;
    }
    int result = 1;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    try {
        const render::GdiplusSession gdiplus;
        if (FAILED(com) || !gdiplus.ok()) {
            throw std::runtime_error("COM or GDI+ did not start");
        }
        MakePictures(asked);
        result = 0;
    } catch (const std::exception& failure) {
        std::fprintf(stderr, "%s\n", failure.what());
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result;
}
