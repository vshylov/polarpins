// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "app/resource.hpp"
#include "built_in_files.hpp"
#include "core/ini_document.hpp"
#include "core/pixel_buffer.hpp"
#include "during_the_wait.hpp"
#include "frame_drawing.hpp"
#include "icon_checks.hpp"
#include "muted_beeps.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "text_room.hpp"
#include "ui/confirm_delete_window.hpp"
#include "ui/message_window.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/check_box.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/taskbar_theme.hpp"
#include "win/window_icons.hpp"

using namespace polarpins;
using test::Canvas;
using test::OnHiddenDesktop;
using test::PaintPending;
namespace chrome = polarpins::ui::chrome;

namespace {

constexpr int kMessage = 100;  // the text of a message
constexpr int kDontAsk = 200;  // the check box of the confirmation

// The layout that the tests measure against, in logical pixels.
constexpr int kMargin = 16;      // around the icon and the text
constexpr int kBarHeight = 49;   // the strip with the buttons
constexpr int kBarMargin = 12;   // around the buttons
constexpr int kIconSide = 32;    // of a system icon
constexpr int kPhotoWidth = 56;  // the miniature of the confirmation
constexpr int kPhotoHeight = 64;

constexpr std::uint32_t kRed = 0xFFFF0000;
constexpr std::uint32_t kBlue = 0xFF0000FF;

core::PixelBuffer Picture(int width, int height, std::uint32_t color) {
    return {width, height, std::vector<std::uint32_t>(static_cast<size_t>(width) * height, color)};
}

// A message window that is shown on the hidden desktop.
struct Shown {
    HWND window;

    HWND Control(int id) const { return GetDlgItem(window, id); }
    RECT RectOf(int id) const {
        RECT rect{};
        GetWindowRect(Control(id), &rect);
        MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&rect), 2);
        return rect;
    }
    RECT Client() const {
        RECT client{};
        GetClientRect(window, &client);
        return client;
    }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(GetDpiForWindow(window)), 96);
    }
    RECT IconArea(int width, int height) const {
        return {Px(kMargin), Px(kMargin), Px(kMargin + width), Px(kMargin + height)};
    }
    void Click(int id) const {
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED),
                     reinterpret_cast<LPARAM>(Control(id)));
    }
    std::wstring TextOf(int id) const {
        std::wstring text(static_cast<size_t>(GetWindowTextLengthW(Control(id))), L'\0');
        GetWindowTextW(Control(id), text.data(), static_cast<int>(text.size()) + 1);
        return text;
    }
    bool Scrolls() const {
        return (GetWindowLongPtrW(Control(kMessage), GWL_STYLE) & WS_VSCROLL) != 0;
    }
    LOGFONTW FontOf(int id) const {
        LOGFONTW font{};
        GetObjectW(reinterpret_cast<HFONT>(SendMessageW(Control(id), WM_GETFONT, 0, 0)),
                   sizeof(font), &font);
        return font;
    }
    // The height of all the lines of the text, in pixels.
    int TextHeight() const {
        const HWND text = Control(kMessage);
        const HDC dc = GetDC(text);
        const HGDIOBJ previous =
            SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(text, WM_GETFONT, 0, 0)));
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc, &metrics);
        SelectObject(dc, previous);
        ReleaseDC(text, dc);
        return static_cast<int>(SendMessageW(text, EM_GETLINECOUNT, 0, 0)) * metrics.tmHeight;
    }
    std::vector<int> TabOrder() const {
        std::vector<int> order;
        const HWND first = GetNextDlgTabItem(window, nullptr, FALSE);
        for (HWND at = first; at && order.size() < 10;) {
            order.push_back(GetDlgCtrlID(at));
            at = GetNextDlgTabItem(window, at, FALSE);
            if (at == first) {
                break;
            }
        }
        return order;
    }
    // The background that the dialog gives a control.
    COLORREF BackgroundOf(int id) const {
        const HDC dc = GetDC(window);
        SendMessageW(window, WM_CTLCOLORBTN, reinterpret_cast<WPARAM>(dc),
                     reinterpret_cast<LPARAM>(Control(id)));
        const COLORREF color = GetBkColor(dc);
        ReleaseDC(window, dc);
        return color;
    }
};

// What a window paints of itself, without its controls.
class Painted {
public:
    explicit Painted(const Shown& shown) : client_(shown.Client()) {
        Canvas canvas(client_.right, client_.bottom);
        SendMessageW(shown.window, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                     PRF_CLIENT);
        pixels_ = canvas.Pixels();
    }

    // How many pixels inside the area, or outside it, the test is true for.
    // It gets the color as a COLORREF.
    template <typename Test>
    int Count(const RECT& area, bool inside, Test&& test) const {
        int count = 0;
        Each(area, inside, [&](int, int, COLORREF color) { count += test(color) ? 1 : 0; });
        return count;
    }

    // The smallest rectangle that holds the pixels inside the area that the
    // test is true for.
    template <typename Test>
    RECT Extent(const RECT& area, Test&& test) const {
        RECT extent{client_.right, client_.bottom, 0, 0};
        Each(area, true, [&](int x, int y, COLORREF color) {
            if (test(color)) {
                extent.left = std::min<LONG>(extent.left, x);
                extent.top = std::min<LONG>(extent.top, y);
                extent.right = std::max<LONG>(extent.right, x + 1);
                extent.bottom = std::max<LONG>(extent.bottom, y + 1);
            }
        });
        return extent;
    }

private:
    template <typename Visit>
    void Each(const RECT& area, bool inside, Visit&& visit) const {
        for (int y = 0; y < client_.bottom; ++y) {
            for (int x = 0; x < client_.right; ++x) {
                const POINT point{x, y};
                if ((PtInRect(&area, point) != FALSE) != inside) {
                    continue;
                }
                const DWORD pixel = pixels_[static_cast<size_t>(y) * client_.right + x];
                visit(x, y, RGB((pixel >> 16) & 0xFF, (pixel >> 8) & 0xFF, pixel & 0xFF));
            }
        }
    }

    RECT client_;
    std::vector<DWORD> pixels_;
};

bool IsRed(COLORREF color) {
    return GetRValue(color) > 200 && GetGValue(color) < 60 && GetBValue(color) < 60;
}

bool IsBlue(COLORREF color) {
    return GetBValue(color) > 200 && GetRValue(color) < 60 && GetGValue(color) < 60;
}

bool IsWhite(COLORREF color) {
    return color == RGB(255, 255, 255);
}

// A message that nothing sounds for: it has no icon.
bool WithMessage(ui::MessageIcon icon, ui::MessageButtons buttons, const std::wstring& text,
                 std::vector<bool>& answers,
                 const std::function<void(ui::MessageWindow&, const Shown&)>& body) {
    return OnHiddenDesktop([&] {
        ui::MessageWindow window(icon, buttons,
                                 [&answers](bool accepted) { answers.push_back(accepted); });
        CHECK(window.Open(L"Title", text));
        PaintPending();
        body(window, {window.hwnd()});
    });
}

// Stands in for the program behind a confirmation.
struct Deletion final : ui::ConfirmDeleteDelegate {
    std::vector<std::vector<core::PhotoId>> confirmed;
    std::vector<bool> options;
    std::vector<core::PhotoId> wanted;

    void OnDeleteConfirmed(std::vector<core::PhotoId> ids) override {
        confirmed.push_back(std::move(ids));
    }
    void OnConfirmDeleteOptionChanged(bool confirm) override { options.push_back(confirm); }
    void OnThumbnailNeeded(core::PhotoId id) override { wanted.push_back(id); }
    void OnEditorActivationChanged() override {}
};

bool WithConfirmation(std::vector<core::PhotoId> ids, bool confirmEnabled, Deletion& deletion,
                      const std::function<void(ui::ConfirmDeleteWindow&, const Shown&)>& body) {
    return OnHiddenDesktop([&] {
        ui::ConfirmDeleteWindow window(std::move(ids), confirmEnabled, deletion);
        const core::ScreenRect subject{200, 200, 500, 500};
        CHECK(window.Ask(&subject));
        PaintPending();
        body(window, {window.hwnd()});
    });
}

// What holds for the confirmation whatever its text is.
void CheckConfirmationLayout(const Shown& shown) {
    const RECT client = shown.Client();
    const RECT text = shown.RectOf(kMessage);
    const RECT box = shown.RectOf(kDontAsk);
    const int barTop = client.bottom - shown.Px(kBarHeight);
    // The question beside the miniature, all of it in sight.
    CHECK(text.left >= shown.Px(kMargin + kPhotoWidth));
    CHECK(text.right <= client.right - shown.Px(kMargin) + 1);
    CHECK(text.top >= shown.Px(kMargin));
    CHECK(shown.TextHeight() <= text.bottom - text.top);
    CHECK(SendMessageW(shown.Control(kMessage), EM_GETFIRSTVISIBLELINE, 0, 0) == 0);
    CHECK(!shown.Scrolls());
    // The check box under it, its box at the left edge of the question, which
    // has no margin of its own before its letters.
    CHECK(SendMessageW(shown.Control(kMessage), EM_GETMARGINS, 0, 0) == 0);
    CHECK(box.top >= text.bottom);
    CHECK(std::abs(box.left + shown.Px(ui::kCheckBoxPadding) - text.left) <= 1);
    CHECK(box.right <= text.right);
    CHECK(box.bottom <= barTop);
    // The miniature has its room above the strip with the buttons too.
    CHECK(shown.Px(kMargin + kPhotoHeight) <= barTop);
}

}  // namespace

TEST(MessageWindowAnswersThroughItsButtons) {
    // The two buttons and closing the window, of a question and of what can be tried again.
    struct TwoButtons {
        ui::MessageButtons kind;
        std::wstring accept;
        std::wstring refuse;
    };
    for (const TwoButtons& two :
         {TwoButtons{ui::MessageButtons::YesNo, L"Yes", L"No"},
          TwoButtons{ui::MessageButtons::TryAgainCancel, L"Try again", L"Cancel"}}) {
        for (const auto& [action, expected] :
             std::vector<std::pair<int, bool>>{{IDOK, true}, {IDCANCEL, false}, {0, false}}) {
            std::vector<bool> answers;
            const bool ran = WithMessage(
                ui::MessageIcon::None, two.kind, L"Really?", answers,
                [&](ui::MessageWindow& window, const Shown& shown) {
                    CHECK(GetFocus() == shown.Control(IDOK));
                    CHECK((shown.TabOrder() == std::vector<int>{IDOK, IDCANCEL}));
                    CHECK_FOR(shown.TextOf(IDOK) == two.accept, shown.TextOf(IDOK));
                    CHECK_FOR(shown.TextOf(IDCANCEL) == two.refuse, shown.TextOf(IDCANCEL));
                    CHECK(answers.empty());
                    if (action) {
                        shown.Click(action);
                        shown.Click(action);  // a second press changes nothing
                    } else {
                        SendMessageW(shown.window, WM_CLOSE, 0, 0);
                    }
                    CHECK(window.closed());
                });
            CHECK(ran);
            CHECK_FOR(answers == std::vector<bool>{expected},
                      two.accept + L", " + std::to_wstring(action));
        }
    }

    // A message with OK alone is accepted however it is closed.
    for (const int action : {IDOK, 0}) {
        std::vector<bool> answers;
        const bool ran = WithMessage(ui::MessageIcon::None, ui::MessageButtons::Ok, L"So it is.",
                                     answers, [&](ui::MessageWindow& window, const Shown& shown) {
                                         CHECK(shown.Control(IDCANCEL) == nullptr);
                                         CHECK(shown.TextOf(IDOK) == ui::strings::kOk.str());
                                         if (action) {
                                             shown.Click(action);
                                         } else {
                                             SendMessageW(shown.window, WM_CLOSE, 0, 0);
                                         }
                                         CHECK(window.closed());
                                     });
        CHECK(ran);
        CHECK_FOR(answers == std::vector<bool>{true}, std::to_wstring(action));
    }
}

namespace {

// A window of the thread besides the message, as another window of the program is. Off the
// screen, where it covers nothing of what the tests look at.
HWND OtherWindow(DWORD style) {
    return CreateWindowExW(WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP | style, -300, -300, 10, 10,
                           nullptr, nullptr, nullptr, nullptr);
}

// The widths of the two buttons of a message, in pixels.
std::pair<int, int> WidthsOfButtons(const Shown& shown) {
    const RECT accept = shown.RectOf(IDOK);
    const RECT refuse = shown.RectOf(IDCANCEL);
    return {accept.right - accept.left, refuse.right - refuse.left};
}

}  // namespace

// A question that the program cannot go on without, as the one about what could not be saved
// when it closes. Windows had a message box for it, which did the same.
TEST(MessageThatWaitsKeepsTheOtherWindowsFromBeingUsedUntilItIsAnswered) {
    // Try again, Cancel and closing the window.
    for (const int action : {IDOK, IDCANCEL, 0}) {
        const bool ran = OnHiddenDesktop([action] {
            const HWND usable = OtherWindow(WS_VISIBLE);
            const HWND hidden = OtherWindow(0);
            const HWND disabled = OtherWindow(WS_VISIBLE | WS_DISABLED);
            const HWND going = OtherWindow(WS_VISIBLE);
            std::vector<bool> answers;
            ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::TryAgainCancel,
                                     [&answers](bool accepted) { answers.push_back(accepted); });
            const test::DuringTheWait during([&] {
                const Shown shown{window.hwnd()};
                CHECK(IsWindowVisible(shown.window) && IsWindowEnabled(shown.window));
                CHECK(GetFocus() == shown.Control(IDOK));
                CHECK(shown.TextOf(kMessage) == L"It failed.");
                // Also one that is not shown now: it could be shown while the message waits.
                CHECK(!IsWindowEnabled(usable) && !IsWindowEnabled(hidden));
                CHECK(!IsWindowEnabled(disabled));
                DestroyWindow(going);
                CHECK(answers.empty());
                if (action) {
                    shown.Click(action);
                } else {
                    SendMessageW(shown.window, WM_CLOSE, 0, 0);
                }
            });
            CHECK(window.OpenAndWait(L"Title", L"It failed."));
            CHECK(during.ran());
            CHECK(window.closed());
            CHECK_FOR(answers == std::vector<bool>{action == IDOK}, std::to_wstring(action));
            // Each is as it was before, and nothing is done to the one that has gone meanwhile.
            CHECK(IsWindowEnabled(usable) && IsWindowEnabled(hidden));
            CHECK(!IsWindowEnabled(disabled));
            CHECK(!IsWindow(going));
            for (const HWND other : {usable, hidden, disabled}) {
                DestroyWindow(other);
            }
        });
        CHECK(ran);
    }
}

// The keys of a dialog are read by whoever runs its messages: Enter is the button that is
// filled.
TEST(MessageThatWaitsIsAnsweredFromTheKeyboard) {
    const bool ran = OnHiddenDesktop([] {
        std::vector<bool> answers;
        ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::TryAgainCancel,
                                 [&answers](bool accepted) { answers.push_back(accepted); });
        const test::DuringTheWait during([&] {
            PostMessageW(GetDlgItem(window.hwnd(), IDOK), WM_KEYDOWN, VK_RETURN, 0);
            // If the key does nothing, the window is closed, which refuses: the test fails
            // then, and does not wait forever.
            PostMessageW(window.hwnd(), WM_CLOSE, 0, 0);
        });
        CHECK(window.OpenAndWait(L"Title", L"It failed."));
        CHECK(during.ran());
        CHECK(answers == std::vector<bool>{true});
    });
    CHECK(ran);
}

// As when Windows needs the files of the program while it asks: the main window is destroyed
// and tells the program to end, and the loop of the program must hear that too.
TEST(MessageThatWaitsStopsWaitingWhenTheProgramIsToldToEnd) {
    const bool ran = OnHiddenDesktop([] {
        const HWND other = OtherWindow(WS_VISIBLE);
        std::vector<bool> answers;
        ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::TryAgainCancel,
                                 [&answers](bool accepted) { answers.push_back(accepted); });
        const test::DuringTheWait during([] { PostQuitMessage(7); });
        CHECK(window.OpenAndWait(L"Title", L"It failed."));
        CHECK(during.ran());
        CHECK(answers.empty());
        CHECK(!window.closed());
        CHECK(IsWindowEnabled(other));
        DestroyWindow(other);

        // The thread of these tests has to lose it again, too.
        MSG message{};
        bool told = false;
        while (!told && PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            told = message.message == WM_QUIT;
            if (!told) {
                DispatchMessageW(&message);
            }
        }
        CHECK(told);
        CHECK_EQ(message.wParam, WPARAM{7});
    });
    CHECK(ran);
}

// "Try again" is longer than "Yes" in most languages, and Windows sized the buttons of its
// box for its own words.
TEST(ButtonsOfAMessageAreAsWideAsTheLongerCaptionNeeds) {
    const core::IniDocument longer = core::IniDocument::Parse(
        L"[Strings]\nMain.BtnTryAgain.Caption=Try it once again, if you please\n");
    std::vector<bool> answers;
    const bool ran = WithMessage(
        ui::MessageIcon::None, ui::MessageButtons::TryAgainCancel, L"It failed.", answers,
        [&](ui::MessageWindow&, const Shown& shown) {
            // In English they are as wide as the buttons of the other dialogs. Rounded to
            // pixels, two buttons of one width can differ by a pixel.
            const int usual = shown.Px(75);
            const auto [accept, refuse] = WidthsOfButtons(shown);
            CHECK(std::abs(accept - usual) <= 1 && std::abs(refuse - usual) <= 1);

            ui::strings::SetLanguage(&longer);
            SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
            PaintPending();
            const auto [longAccept, longRefuse] = WidthsOfButtons(shown);
            CHECK_FOR(longAccept > usual * 2, std::to_wstring(longAccept));
            CHECK(std::abs(longAccept - longRefuse) <= 1);
            // They still end at the margin of the strip, with the gap between them.
            const RECT first = shown.RectOf(IDOK);
            const RECT second = shown.RectOf(IDCANCEL);
            CHECK(first.left >= shown.Px(kBarMargin));
            CHECK(first.right < second.left);
            CHECK(std::abs(second.right - (shown.Client().right - shown.Px(kBarMargin))) <= 1);
            test::CheckTextRoom(shown.window, L"a message with a longer button");

            ui::strings::SetLanguage(nullptr);
            SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
            const auto [againAccept, againRefuse] = WidthsOfButtons(shown);
            CHECK(againAccept == accept && againRefuse == refuse);
        });
    ui::strings::SetLanguage(nullptr);
    CHECK(ran);
}

// As every dialog is: DialogWindow shows them all in one place.
TEST(DialogsAreShownWithoutTheirFrame) {
    const bool ran = OnHiddenDesktop([] {
        const test::FrameDrawing drawing;
        ui::MessageWindow window(ui::MessageIcon::None, ui::MessageButtons::Ok, [](bool) {});
        CHECK(window.Open(L"Title", L"So it is."));
        test::CheckShownWithoutFrame(drawing, window.hwnd());
    });
    CHECK(ran);
}

TEST(DismissedMessageGivesNoAnswer) {
    std::vector<bool> answers;
    const bool ran = WithMessage(ui::MessageIcon::None, ui::MessageButtons::YesNo, L"Still?",
                                 answers, [&](ui::MessageWindow& window, const Shown& shown) {
                                     int closed = 0;
                                     window.SetClosedHandler([&closed] { ++closed; });
                                     window.Dismiss();
                                     CHECK(window.closed() && !IsWindowVisible(shown.window));
                                     // A click that was on its way comes too late.
                                     shown.Click(IDOK);
                                     window.Dismiss();
                                     CHECK(closed == 1);
                                 });
    CHECK(ran);
    CHECK(answers.empty());
}

TEST(DialogsTakeBothIconsOfTheProgramForTheirScale) {
    // The title bar shows the small icon. A dialog that has the large one alone gets it shrunk
    // there, and the two are different drawings.
    win::WindowIcons::SetSource(GetModuleHandleW(nullptr), IDI_APP);
    std::vector<bool> answers;
    bool ran = WithMessage(ui::MessageIcon::None, ui::MessageButtons::Ok, L"So it is.", answers,
                           [&](ui::MessageWindow&, const Shown& shown) {
                               CHECK(test::HasIconsForItsScale(shown.window));
                               // For when it does not answer.
                               CHECK(test::ClassIcon(shown.window, GCLP_HICON) != nullptr);
                               // When the taskbar announces itself, as Explorer on Windows 10 does
                               // after a change of the display scale, it has to be told to fetch
                               // the icon again: a new picture does it.
                               const HICON big = test::WindowIcon(shown.window, ICON_BIG);
                               SendMessageW(shown.window, win::TaskbarCreatedMessage(), 0, 0);
                               CHECK(test::WindowIcon(shown.window, ICON_BIG) != big);
                               CHECK(test::HasIconsForItsScale(shown.window));
                               // A change of the scale of the window.
                               const HICON afterTaskbar = test::WindowIcon(shown.window, ICON_BIG);
                               const UINT dpi = GetDpiForWindow(shown.window);
                               RECT rect{};
                               GetWindowRect(shown.window, &rect);
                               SendMessageW(shown.window, WM_DPICHANGED, MAKEWPARAM(dpi, dpi),
                                            reinterpret_cast<LPARAM>(&rect));
                               CHECK(test::WindowIcon(shown.window, ICON_BIG) != afterTaskbar);
                               CHECK(test::HasIconsForItsScale(shown.window));
                           });
    CHECK(ran);

    // Without the icon of the program a dialog has none of its own.
    win::WindowIcons::SetSource(nullptr, 0);
    ran = WithMessage(ui::MessageIcon::None, ui::MessageButtons::Ok, L"So it is.", answers,
                      [&](ui::MessageWindow&, const Shown& shown) {
                          CHECK(test::WindowIcon(shown.window, ICON_SMALL) == nullptr);
                          CHECK(test::WindowIcon(shown.window, ICON_BIG) == nullptr);
                      });
    CHECK(ran);
}

TEST(MessageWindowLaysTheTextBesideTheIcon) {
    std::vector<bool> answers;
    const bool ran = WithMessage(
        ui::MessageIcon::Question, ui::MessageButtons::YesNo, L"Really?", answers,
        [](ui::MessageWindow& window, const Shown& shown) {
            const chrome::Palette palette = chrome::CurrentPalette();
            const RECT client = shown.Client();
            const RECT icon = shown.IconArea(kIconSide, kIconSide);
            const int barTop = client.bottom - shown.Px(kBarHeight);

            // One line stands against the middle of the icon.
            RECT text = shown.RectOf(kMessage);
            CHECK(text.left > icon.right);
            CHECK(client.right - text.right == shown.Px(kMargin) ||
                  client.right - text.right == shown.Px(kMargin) + 1);
            CHECK(std::abs((text.top + text.bottom) - (icon.top + icon.bottom)) <= shown.Px(2) + 1);
            CHECK(shown.TextHeight() <= text.bottom - text.top);
            CHECK(!shown.Scrolls());

            // The buttons stand in the corner of their strip, the main one first. Each edge is
            // scaled by itself, and not the widths and the gaps, so these may differ by a pixel.
            const auto checkButtons = [&shown] {
                const RECT inside = shown.Client();
                const RECT yes = shown.RectOf(IDOK);
                const RECT no = shown.RectOf(IDCANCEL);
                CHECK(yes.top == no.top && yes.bottom == no.bottom);
                CHECK(std::abs((yes.right - yes.left) - (no.right - no.left)) <= 1);
                CHECK(yes.right < no.left);
                CHECK(std::abs((inside.right - no.right) - shown.Px(kBarMargin)) <= 1);
                CHECK(std::abs((inside.bottom - no.bottom) - shown.Px(kBarMargin)) <= 1);
                const int stripTop = inside.bottom - shown.Px(kBarHeight);
                CHECK(std::abs((yes.top - stripTop) - shown.Px(kBarMargin)) <= 1);
            };
            checkButtons();
            CHECK(text.bottom <= barTop && icon.bottom <= barTop);

            // The icon is painted in its place and nowhere else above the strip.
            if (!palette.highContrast) {
                const Painted painted(shown);
                const auto drawn = [&](COLORREF color) {
                    return test::Apart(color, palette.base) > 40;
                };
                const RECT above{0, 0, client.right, barTop};
                const RECT extent = painted.Extent(above, drawn);
                CHECK(extent.left >= icon.left && extent.right <= icon.right);
                CHECK(extent.top >= icon.top && extent.bottom <= icon.bottom);
                CHECK(extent.right - extent.left > shown.Px(kIconSide) * 3 / 4);
                // A hairline sets the strip off.
                CHECK(painted.Count(RECT{0, barTop, client.right, barTop + 1}, true,
                                    [&](COLORREF color) { return color == palette.divider; }) ==
                      client.right);
            }

            // More text than the icon is high begins at its top, and the window
            // grows with it.
            const int oneLine = client.bottom;
            std::wstring lines = L"First";
            for (int i = 0; i < 5; ++i) {
                lines += L"\nNext";
            }
            window.SetText(lines);
            text = shown.RectOf(kMessage);
            CHECK(text.top == icon.top);
            CHECK(shown.TextOf(kMessage).find(L"First\r\nNext") == 0);
            CHECK(shown.TextHeight() <= text.bottom - text.top);
            CHECK(shown.Client().bottom > oneLine);
            checkButtons();
            CHECK(text.bottom <= shown.Client().bottom - shown.Px(kBarHeight));
        });
    CHECK(ran);
}

TEST(MessageWindowHasAnIconForEveryKindOfMessage) {
    const test::MutedBeeps beeps;
    std::vector<std::vector<DWORD>> icons;
    for (const ui::MessageIcon kind :
         {ui::MessageIcon::Information, ui::MessageIcon::Error, ui::MessageIcon::Question}) {
        std::vector<bool> answers;
        const bool ran = WithMessage(
            kind, ui::MessageButtons::Ok, L"So it is.", answers,
            [&](ui::MessageWindow&, const Shown& shown) {
                const RECT client = shown.Client();
                Canvas canvas(client.right, client.bottom);
                SendMessageW(shown.window, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                             PRF_CLIENT);
                icons.push_back(canvas.Pixels());
                const COLORREF base = chrome::CurrentPalette().base;
                CHECK(Painted(shown).Count(shown.IconArea(kIconSide, kIconSide), true,
                                           [base](COLORREF color) { return color != base; }) > 100);
            });
        CHECK(ran);
    }
    CHECK(icons.size() == 3 && icons[0] != icons[1] && icons[0] != icons[2] &&
          icons[1] != icons[2]);
}

TEST(MessageWindowGathersFurtherTextAndScrollsWhatDoesNotFit) {
    std::vector<bool> answers;
    const bool ran =
        WithMessage(ui::MessageIcon::None, ui::MessageButtons::Ok, L"The first.", answers,
                    [](ui::MessageWindow& window, const Shown& shown) {
                        // Without an icon the text begins at the margin.
                        CHECK(shown.RectOf(kMessage).left == shown.Px(kMargin));
                        const int single = shown.Client().bottom;

                        window.AppendText(L"The second.");
                        CHECK(shown.TextOf(kMessage) == L"The first.\r\n\r\nThe second.");
                        CHECK(shown.Client().bottom > single);
                        CHECK(!shown.Scrolls());

                        // The window stops growing at two thirds of the screen, and the text
                        // scrolls from there on, the newest in sight.
                        for (int i = 0; i < 200; ++i) {
                            window.AppendText(L"One more.");
                        }
                        RECT bounds{};
                        GetWindowRect(shown.window, &bounds);
                        const core::ScreenRect area = ui::WorkAreaAt({bounds.left, bounds.top});
                        CHECK(bounds.bottom - bounds.top <= area.height() * 2 / 3 + 2);
                        CHECK(bounds.bottom - bounds.top > area.height() / 2);
                        CHECK(bounds.bottom <= area.bottom);
                        CHECK(shown.Scrolls());
                        const HWND text = shown.Control(kMessage);
                        CHECK(SendMessageW(text, EM_GETFIRSTVISIBLELINE, 0, 0) > 100);
                        const RECT place = shown.RectOf(kMessage);
                        CHECK(place.top == shown.Px(kMargin));
                        CHECK(place.bottom <= shown.Client().bottom - shown.Px(kBarHeight));

                        // A shorter text takes the scroll bar away again.
                        window.SetText(L"Short again.");
                        CHECK(!shown.Scrolls());
                        CHECK(shown.Client().bottom == single);
                    });
    CHECK(ran);
}

TEST(ConfirmDeleteAsksWithACheckBoxUnderTheQuestion) {
    Deletion deletion;
    const bool ran = WithConfirmation(
        {1, 2}, true, deletion, [&](ui::ConfirmDeleteWindow& window, const Shown& shown) {
            const chrome::Palette palette = chrome::CurrentPalette();
            // It asks for the pictures of its photos.
            CHECK((deletion.wanted == std::vector<core::PhotoId>{1, 2}));
            CHECK(shown.TextOf(kMessage).find(L"these 2 photos") != std::wstring::npos);
            CHECK(SendMessageW(shown.Control(kDontAsk), BM_GETCHECK, 0, 0) == BST_UNCHECKED);

            // The question is the title of the window: larger and heavier than
            // the caption of the check box, 12 points to its 9.
            const LOGFONTW question = shown.FontOf(kMessage);
            const LOGFONTW caption = shown.FontOf(kDontAsk);
            CHECK(question.lfHeight == MulDiv(caption.lfHeight, 4, 3));
            CHECK(question.lfWeight > caption.lfWeight);

            CheckConfirmationLayout(shown);
            // The check box comes before the buttons, as it stands above them, and
            // the keyboard starts at Yes.
            CHECK((shown.TabOrder() == std::vector<int>{kDontAsk, IDOK, IDCANCEL}));
            CHECK(GetFocus() == shown.Control(IDOK));
            // It lies on the window, not on the strip with the buttons.
            CHECK(shown.BackgroundOf(kDontAsk) == palette.base);

            // Ticking it is reported at once, whatever the answer will be.
            SendMessageW(shown.Control(kDontAsk), BM_SETCHECK, BST_CHECKED, 0);
            shown.Click(kDontAsk);
            CHECK((deletion.options == std::vector<bool>{false}));
            SendMessageW(shown.Control(kDontAsk), BM_SETCHECK, BST_UNCHECKED, 0);
            shown.Click(kDontAsk);
            CHECK((deletion.options == std::vector<bool>{false, true}));
            CHECK(!window.closed());

            // A photo that is gone leaves the question about the other one.
            CHECK(window.HasSamePhotos({2, 1}));
            CHECK(window.RemovePhoto(2));
            CHECK(!window.HasSamePhotos({2, 1}));
            CHECK(shown.TextOf(kMessage).find(L"this photo") != std::wstring::npos);
            CheckConfirmationLayout(shown);

            CHECK(deletion.confirmed.empty());
            shown.Click(IDOK);
            CHECK(window.closed());
        });
    CHECK(ran);
    CHECK((deletion.confirmed == std::vector<std::vector<core::PhotoId>>{{1}}));

    // The box is ticked when deleting is not confirmed any more, and No
    // deletes nothing. Neither does the last photo going away.
    for (const int action : {IDCANCEL, 0}) {
        Deletion refused;
        const bool refusedRan = WithConfirmation(
            {7}, false, refused, [&](ui::ConfirmDeleteWindow& window, const Shown& shown) {
                CHECK(SendMessageW(shown.Control(kDontAsk), BM_GETCHECK, 0, 0) == BST_CHECKED);
                if (action) {
                    shown.Click(action);
                } else {
                    CHECK(!window.RemovePhoto(7));
                    window.Dismiss();
                }
                CHECK(window.closed());
            });
        CHECK(refusedRan);
        CHECK(refused.confirmed.empty());
        CHECK(refused.options.empty());
    }
}

TEST(ConfirmDeleteShowsThePhotosInAFrame) {
    if (chrome::CurrentPalette().highContrast) {
        return;  // the colors looked for below may be those of the theme
    }
    // How much of the miniature's place a single photo and a pile of them take.
    int covered[2]{};
    for (const int count : {1, 2}) {
        Deletion deletion;
        const std::vector<core::PhotoId> ids =
            count == 1 ? std::vector<core::PhotoId>{1} : std::vector<core::PhotoId>{1, 2};
        const bool ran = WithConfirmation(
            ids, true, deletion, [&](ui::ConfirmDeleteWindow& window, const Shown& shown) {
                const chrome::Palette palette = chrome::CurrentPalette();
                const RECT place = shown.IconArea(kPhotoWidth, kPhotoHeight);
                const auto drawn = [&](COLORREF color) { return color != palette.base; };
                const int frameAtLeast = shown.Px(8) * shown.Px(30);

                // Until the picture arrives, an empty frame.
                {
                    const Painted painted(shown);
                    CHECK(painted.Count(place, true, IsWhite) > frameAtLeast);
                    CHECK(painted.Count(place, true, [](COLORREF color) {
                        return color == RGB(232, 232, 232);
                    }) > shown.Px(30) * shown.Px(30));
                }

                // The picture lies in the frame, and the frame has its shape.
                window.SetThumbnail(1, Picture(120, 90, kRed));
                window.SetThumbnail(5, Picture(120, 90, kBlue));  // not a photo of this window
                PaintPending();
                CHECK(test::StalePixels(shown.window, place) == 0);
                const Painted wide(shown);
                const RECT wideExtent = wide.Extent(place, IsRed);
                CHECK(wide.Count(place, true, IsRed) > shown.Px(36) * shown.Px(26));
                CHECK(wide.Count(place, false, IsRed) == 0);
                CHECK(wide.Count(place, true, IsBlue) == 0);
                CHECK(wide.Count(place, true, IsWhite) > frameAtLeast);
                CHECK(wideExtent.right - wideExtent.left > wideExtent.bottom - wideExtent.top);
                // All of it is inside its place: nothing is cut off at the edges.
                const RECT whole = wide.Extent(place, drawn);
                CHECK(whole.left > place.left && whole.right < place.right);
                CHECK(whole.top > place.top && whole.bottom < place.bottom);
                covered[count - 1] = wide.Count(place, true, drawn);

                window.SetThumbnail(1, Picture(90, 120, kRed));
                PaintPending();
                const Painted tall(shown);
                const RECT tallExtent = tall.Extent(place, IsRed);
                CHECK(tallExtent.bottom - tallExtent.top > tallExtent.right - tallExtent.left);
                // A panorama is cut to a frame that still looks like a photo.
                window.SetThumbnail(1, Picture(128, 16, kRed));
                PaintPending();
                const Painted panorama(shown);
                const RECT cut = panorama.Extent(place, IsRed);
                CHECK(cut.bottom - cut.top > shown.Px(20));
                CHECK(cut.right - cut.left > cut.bottom - cut.top);

                if (count == 1) {
                    // One photo stays as it is when the time for the next comes.
                    SendMessageW(shown.window, WM_TIMER, 1, 0);
                    PaintPending();
                    CHECK(Painted(shown).Count(place, true, IsRed) > 0);
                    return;
                }
                // Several are shown in turn.
                window.SetThumbnail(2, Picture(100, 100, kBlue));
                PaintPending();
                CHECK(Painted(shown).Count(place, true, IsBlue) == 0);
                SendMessageW(shown.window, WM_TIMER, 1, 0);
                PaintPending();
                CHECK(test::StalePixels(shown.window, place) == 0);
                const Painted second(shown);
                CHECK(second.Count(place, true, IsBlue) > shown.Px(36) * shown.Px(36));
                CHECK(second.Count(place, true, IsRed) == 0);
                SendMessageW(shown.window, WM_TIMER, 1, 0);
                PaintPending();
                CHECK(Painted(shown).Count(place, true, IsRed) > 0);
                // The one that is shown goes away: the other takes its place.
                CHECK(window.RemovePhoto(1));
                PaintPending();
                const Painted left(shown);
                CHECK(left.Count(place, true, IsBlue) > 0);
                CHECK(left.Count(place, true, IsRed) == 0);
            });
        CHECK(ran);
    }
    // A second frame shows from under the first one.
    CHECK(covered[0] > 0);
    CHECK(covered[1] > covered[0] + 50);
}

TEST(ConfirmDeleteKeepsItsLayoutInAnotherLanguage) {
    const core::IniDocument russian = core::IniDocument::Parse(test::BuiltInText(L"russian.ini"));
    Deletion deletion;
    const bool ran = WithConfirmation(
        {1, 2, 3}, true, deletion, [&](ui::ConfirmDeleteWindow&, const Shown& shown) {
            const std::wstring english = shown.TextOf(kMessage);
            const RECT before = shown.RectOf(kDontAsk);

            ui::strings::SetLanguage(&russian);
            SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
            const std::wstring translated = shown.TextOf(kMessage);
            CHECK(translated != english);
            CHECK(translated.find(L"3") != std::wstring::npos);
            CHECK(shown.TextOf(kDontAsk) == ui::strings::kDontAskAgain.str());
            CHECK(shown.TextOf(IDOK) == ui::strings::kYes.str());
            // The check box is as wide as its new caption, which is the longer one.
            const RECT after = shown.RectOf(kDontAsk);
            CHECK(after.right - after.left > before.right - before.left);
            CheckConfirmationLayout(shown);

            ui::strings::SetLanguage(nullptr);
            SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
            CHECK(shown.TextOf(kMessage) == english);
            const RECT again = shown.RectOf(kDontAsk);
            CHECK(again.right == before.right && again.top == before.top);
        });
    ui::strings::SetLanguage(nullptr);
    CHECK(ran);

    // And opened in that language from the start.
    ui::strings::SetLanguage(&russian);
    Deletion translated;
    const bool translatedRan =
        WithConfirmation({1}, true, translated, [](ui::ConfirmDeleteWindow&, const Shown& shown) {
            CheckConfirmationLayout(shown);
            wchar_t title[64]{};
            GetWindowTextW(shown.window, title, 64);
            CHECK(std::wstring(title) == ui::strings::kConfirmDeleteTitle.str());
        });
    ui::strings::SetLanguage(nullptr);
    CHECK(translatedRan);
}

TEST(DialogsTakeTheFontThatTheLanguageAsksFor) {
    // A font that every Windows has and none shows its messages in.
    const core::IniDocument courier =
        core::IniDocument::Parse(L"[Main]\nFont=Courier New\n[Strings]\nMain.BtnOk.Caption=Fine\n");
    const core::IniDocument unknown = core::IniDocument::Parse(
        L"[Main]\nFont=No Font Of This Name\n[Strings]\nMain.BtnOk.Caption=Fine\n");
    const std::wstring text = L"A message of a few lines.\nThe second one.\nAnd the third.";

    std::wstring ofTheSystem;
    std::vector<bool> answers;
    const bool ran =
        WithMessage(ui::MessageIcon::None, ui::MessageButtons::Ok, text, answers,
                    [&](ui::MessageWindow&, const Shown& shown) {
                        ofTheSystem = shown.FontOf(IDOK).lfFaceName;
                        CHECK(!ofTheSystem.empty() && ofTheSystem != L"Courier New");
                        const int height = shown.FontOf(IDOK).lfHeight;

                        // A window that is open changes with the language: the button, and
                        // the text, which is then as high as its lines are in that font.
                        ui::strings::SetLanguage(&courier);
                        SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
                        PaintPending();
                        CHECK(shown.TextOf(IDOK) == L"Fine");
                        CHECK(std::wstring(shown.FontOf(IDOK).lfFaceName) == L"Courier New");
                        CHECK(std::wstring(shown.FontOf(kMessage).lfFaceName) == L"Courier New");
                        CHECK(shown.FontOf(IDOK).lfHeight == height);
                        const RECT message = shown.RectOf(kMessage);
                        CHECK(message.bottom - message.top >= shown.TextHeight());
                        test::CheckTextRoom(shown.window, L"a message in another font");

                        // A font that the computer does not have changes nothing.
                        ui::strings::SetLanguage(&unknown);
                        SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
                        CHECK(shown.TextOf(IDOK) == L"Fine");
                        CHECK(shown.FontOf(IDOK).lfFaceName == ofTheSystem);

                        ui::strings::SetLanguage(&courier);
                        SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
                        ui::strings::SetLanguage(nullptr);
                        SendMessageW(shown.window, ui::strings::LanguageChangedMessage(), 0, 0);
                        CHECK(shown.FontOf(IDOK).lfFaceName == ofTheSystem);
                    });
    CHECK(ran);

    // And a window that opens in the language has its font from the start.
    ui::strings::SetLanguage(&courier);
    const bool ranIn =
        WithMessage(ui::MessageIcon::None, ui::MessageButtons::YesNo, text, answers,
                    [&](ui::MessageWindow&, const Shown& shown) {
                        CHECK(std::wstring(shown.FontOf(IDOK).lfFaceName) == L"Courier New");
                        CHECK(std::wstring(shown.FontOf(kMessage).lfFaceName) == L"Courier New");
                    });
    CHECK(ranIn);
    ui::strings::SetLanguage(nullptr);
}

TEST(MessageWindowsHaveRoomForTheirTextsInEveryLanguage) {
    for (const test::TestLanguage& language : test::LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        for (const ui::MessageButtons buttons : {ui::MessageButtons::Ok, ui::MessageButtons::YesNo,
                                                 ui::MessageButtons::TryAgainCancel}) {
            std::vector<bool> answers;
            const bool ran =
                WithMessage(ui::MessageIcon::None, buttons, L"A message", answers,
                            [&](ui::MessageWindow&, const Shown& shown) {
                                test::CheckTextRoom(shown.window, L"a message in " + language.name);
                            });
            CHECK(ran);
        }
        Deletion deletion;
        const bool ran = WithConfirmation(
            {1, 2}, true, deletion, [&](ui::ConfirmDeleteWindow&, const Shown& shown) {
                test::CheckTextRoom(shown.window, L"the confirmation in " + language.name);
                CheckConfirmationLayout(shown);
            });
        CHECK(ran);
        ui::strings::SetLanguage(nullptr);
    }

    // And when the language changes under an open window.
    std::vector<bool> answers;
    for (const ui::MessageButtons buttons :
         {ui::MessageButtons::YesNo, ui::MessageButtons::TryAgainCancel}) {
        const bool ran =
            WithMessage(ui::MessageIcon::None, buttons, L"A message", answers,
                        [](ui::MessageWindow&, const Shown& shown) {
                            test::CheckTextRoomAsLanguagesChange(shown.window, L"a message");
                        });
        CHECK(ran);
    }
    Deletion deletion;
    const bool confirmed =
        WithConfirmation({1}, true, deletion, [](ui::ConfirmDeleteWindow&, const Shown& shown) {
            test::CheckTextRoomAsLanguagesChange(shown.window, L"the confirmation");
        });
    CHECK(confirmed);
}
