// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// Makes the screenshots of the help out of the program's own windows, menus and
// photos. Run it through tools\make_screenshots.ps1.

#include <windows.h>
#include <objbase.h>

#include <cstdio>
#include <exception>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "app/language_catalog.hpp"
#include "app/resource.hpp"
#include "canvas.hpp"
#include "render/gdiplus_session.hpp"
#include "render/image_codec.hpp"
#include "scenes.hpp"
#include "stage.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/sdi_window.hpp"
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

void MakePictures(const shots::Stage& stage, const std::filesystem::path& photos,
                  const std::filesystem::path& output, bool menusInFontsOfLanguages) {
    if (ui::chrome::CurrentPalette().highContrast) {
        throw std::runtime_error("Turn off the contrast theme of Windows first");
    }
    // Each window loads the icon in the sizes for its own scale.
    if (!FindResourceW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP), RT_GROUP_ICON)) {
        throw std::runtime_error("The icon of the program is missing");
    }
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP);

    // Only the languages built into the program.
    const app::LanguageCatalog catalog(output / L"no languages here");
    shots::Studio studio{stage, photos, {}, catalog.List()};
    render::ImageCodec codec;
    std::optional<MenuFonts> menuFonts;
    if (menusInFontsOfLanguages) {
        menuFonts.emplace();
    }

    // A table in CSV for the script. A width is shown in the help in logical pixels.
    std::printf("Name,Width,Height,ShownWidth,Scale\n");
    for (const ui::strings::LanguageChoice& language : catalog.List()) {
        studio.language = language.id;
        catalog.Activate(language.id);
        if (menuFonts) {
            menuFonts->FollowLanguage();
        }
        const std::wstring suffix = LanguageSuffix();
        // A language without a help page of its own shows the English one, with its
        // pictures: its own would take their names.
        if (suffix.empty() && !language.id.empty()) {
            continue;
        }
        for (const shots::Scene& scene : shots::Scenes()) {
            if (!scene.hasText && !suffix.empty()) {
                continue;  // the English one serves every language
            }
            const std::filesystem::path name = scene.name + suffix + L".png";
            core::PixelBuffer picture;
            try {
                picture = shots::Finished(scene.draw(studio), stage.dpi());
            } catch (const std::exception& failure) {
                throw std::runtime_error(name.string() + ": " + failure.what());
            }
            if (!codec.SavePng(output / name, picture)) {
                throw std::runtime_error("Cannot save " + name.string());
            }
            std::printf(
                "%ls,%d,%d,%d,%d\n", name.c_str(), picture.width, picture.height,
                MulDiv(picture.width, USER_DEFAULT_SCREEN_DPI, static_cast<int>(stage.dpi())),
                MulDiv(100, static_cast<int>(stage.dpi()), USER_DEFAULT_SCREEN_DPI));
        }
    }
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    constexpr std::wstring_view kMenuFonts = L"--menu-fonts";
    const bool menuFonts = argc == 4 && argv[1] == kMenuFonts;
    if (argc != 3 && !menuFonts) {
        std::fprintf(
            stderr,
            "Usage: polarpins_help_shots [--menu-fonts] <folder of photos> <output folder>\n"
            "--menu-fonts gives the menus of Windows the font of each language while its\n"
            "pictures are made. It changes a setting of the whole session of Windows:\n"
            "use it in Windows Sandbox only.\n");
        return 2;
    }
    int result = 1;
    HRESULT com = E_FAIL;
    try {
        // COM makes a window of its own, and the stage needs a thread without any.
        const shots::Stage stage;
        com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const render::GdiplusSession gdiplus;
        if (FAILED(com) || !gdiplus.ok()) {
            throw std::runtime_error("COM or GDI+ did not start");
        }
        MakePictures(stage, argv[argc - 2], argv[argc - 1], menuFonts);
        result = 0;
    } catch (const std::exception& failure) {
        std::fprintf(stderr, "%s\n", failure.what());
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result;
}
