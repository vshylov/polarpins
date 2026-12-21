// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <map>
#include <mutex>
#include <string>

#include "core/ini_document.hpp"
#include "frame_drawing.hpp"
#include "import_table.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "text_room.hpp"
#include "ui/progress_window.hpp"
#include "ui/strings.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;

namespace {

HWND ButtonOf(const ui::ProgressWindow& window) {
    return GetDlgItem(window.hwnd(), IDCANCEL);
}

std::wstring TextOf(HWND control) {
    return test::text_room::TextOf(control);
}

using GetDcFunction = HDC(WINAPI*)(HWND);
using ReleaseDcFunction = int(WINAPI*)(HWND, HDC);

std::mutex g_mutex;
std::map<HDC, HGDIOBJ> g_taken;  // the font that each had when it was taken; guarded by the mutex
int g_givenBack = 0;             // guarded by the mutex
int g_withAnotherFont = 0;       // guarded by the mutex
GetDcFunction g_getDc = nullptr;
ReleaseDcFunction g_releaseDc = nullptr;

HDC WINAPI NotedGetDc(HWND window) {
    const HDC dc = g_getDc(window);
    if (dc) {
        const std::lock_guard lock(g_mutex);
        g_taken[dc] = GetCurrentObject(dc, OBJ_FONT);
    }
    return dc;
}

int WINAPI NotedReleaseDc(HWND window, HDC dc) {
    {
        const std::lock_guard lock(g_mutex);
        if (const auto taken = g_taken.find(dc); taken != g_taken.end()) {
            ++g_givenBack;
            if (GetCurrentObject(dc, OBJ_FONT) != taken->second) {
                ++g_withAnotherFont;
            }
            g_taken.erase(taken);
        }
    }
    return g_releaseDc(window, dc);
}

// Notes the font of every device context that the code takes with GetDC, and whether it is
// the same when the context goes back with ReleaseDC. The calls go through the import table of
// the test program.
class NotedContexts {
public:
    NotedContexts() {
        {
            const std::lock_guard lock(g_mutex);
            g_taken.clear();
            g_givenBack = 0;
            g_withAnotherFont = 0;
        }
        const HMODULE user = GetModuleHandleW(L"user32.dll");
        g_getDc = reinterpret_cast<GetDcFunction>(GetProcAddress(user, "GetDC"));
        g_releaseDc = reinterpret_cast<ReleaseDcFunction>(GetProcAddress(user, "ReleaseDC"));
        const bool known = g_getDc && g_releaseDc;
        placed_ = known && test::ExchangeImport("GetDC", reinterpret_cast<void*>(&NotedGetDc)) &&
                  test::ExchangeImport("ReleaseDC", reinterpret_cast<void*>(&NotedReleaseDc));
        if (!placed_) {
            PutBack();
        }
    }
    ~NotedContexts() { PutBack(); }
    NotedContexts(const NotedContexts&) = delete;
    NotedContexts& operator=(const NotedContexts&) = delete;

    bool placed() const { return placed_; }

    int givenBack() const {
        const std::lock_guard lock(g_mutex);
        return g_givenBack;
    }

    int withAnotherFont() const {
        const std::lock_guard lock(g_mutex);
        return g_withAnotherFont;
    }

private:
    static void PutBack() {
        if (g_getDc) {
            test::ExchangeImport("GetDC", reinterpret_cast<void*>(g_getDc));
        }
        if (g_releaseDc) {
            test::ExchangeImport("ReleaseDC", reinterpret_cast<void*>(g_releaseDc));
        }
    }

    bool placed_ = false;
};

}  // namespace

TEST(ProgressWindowHasRoomForItsButtonInEveryLanguage) {
    const bool ran = OnHiddenDesktop([] {
        for (const test::TestLanguage& language : test::LanguagesToFit()) {
            ui::strings::SetLanguage(&language.texts);
            int canceled = 0;
            ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [&] { ++canceled; });
            CHECK(window.Open());
            window.SetProgress(1, L"C:\\Photos\\A photo.jpg");
            test::CheckTextRoom(window.hwnd(), L"the progress in " + language.name);

            // The button says that it was heard, in a longer word.
            SendMessageW(window.hwnd(), WM_COMMAND, IDCANCEL, 0);
            CHECK(canceled == 1);
            CHECK(TextOf(ButtonOf(window)) == ui::strings::kCanceling.str());
            test::CheckTextRoom(window.hwnd(), L"the canceled progress in " + language.name);
            ui::strings::SetLanguage(nullptr);
        }
    });
    CHECK(ran);
}

TEST(ProgressWindowTakesTheFontThatTheLanguageAsksFor) {
    // A font that every Windows has and none shows its messages in.
    const core::IniDocument courier = core::IniDocument::Parse(L"[Main]\nFont=Courier New\n");
    const auto familyOf = [](HWND control) {
        LOGFONTW font{};
        GetObjectW(reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0)), sizeof(font),
                   &font);
        return std::wstring(font.lfFaceName);
    };
    const bool ran = OnHiddenDesktop([&] {
        ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [] {});
        CHECK(window.Open());
        const HWND button = ButtonOf(window);
        const std::wstring ofTheSystem = familyOf(button);
        CHECK(!ofTheSystem.empty() && ofTheSystem != L"Courier New");

        ui::strings::SetLanguage(&courier);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(familyOf(button) == L"Courier New");
        test::CheckTextRoom(window.hwnd(), L"the progress in another font");

        ui::strings::SetLanguage(nullptr);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(familyOf(button) == ofTheSystem);
    });
    CHECK(ran);
    ui::strings::SetLanguage(nullptr);
}

// The window measures the texts of its button in a device context that it takes from Windows
// for a moment. The font that it selects there has to be out again before the context goes
// back: put back later, it would go into a context that the window no longer has.
TEST(ProgressWindowGivesItsDeviceContextBackAsItCame) {
    const bool ran = OnHiddenDesktop([] {
        const NotedContexts contexts;
        // Without them nothing is noted, and the test would pass whatever the window does.
        REQUIRE(contexts.placed());
        ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [] {});
        CHECK(window.Open());
        // It measures when it opens, and again for another language.
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(contexts.givenBack() >= 2);
        CHECK(contexts.withAnotherFont() == 0);
    });
    CHECK(ran);
}

TEST(ProgressWindowFollowsTheLanguage) {
    const bool ran = OnHiddenDesktop([] {
        ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [] {});
        CHECK(window.Open());
        const HWND button = ButtonOf(window);
        CHECK(TextOf(button) == L"Cancel");
        RECT english{};
        GetWindowRect(button, &english);
        test::CheckTextRoomAsLanguagesChange(window.hwnd(), L"the progress");
        // Back in English, it is as it was.
        RECT again{};
        GetWindowRect(button, &again);
        CHECK(EqualRect(&english, &again));
        CHECK(TextOf(button) == L"Cancel");

        // A window that was told to stop goes on saying so.
        SendMessageW(window.hwnd(), WM_COMMAND, IDCANCEL, 0);
        const test::TestLanguage language = test::LanguagesToFit().front();
        ui::strings::SetLanguage(&language.texts);
        SendMessageW(window.hwnd(), ui::strings::LanguageChangedMessage(), 0, 0);
        CHECK(TextOf(button) == ui::strings::kCanceling.str());
        CHECK(TextOf(button) != L"Canceling...");
        test::CheckTextRoom(window.hwnd(), L"the canceled progress, changed");
        ui::strings::SetLanguage(nullptr);
    });
    CHECK(ran);
}

TEST(ProgressWindowIsShownWithoutItsFrame) {
    const bool ran = OnHiddenDesktop([] {
        const test::FrameDrawing drawing;
        ui::ProgressWindow window(ui::strings::kProgressCaption, 3, [] {});
        CHECK(window.Open());
        test::CheckShownWithoutFrame(drawing, window.hwnd());
    });
    CHECK(ran);
}
