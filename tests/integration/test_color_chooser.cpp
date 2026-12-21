// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "core/color_field.hpp"
#include "core/recent_colors.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "text_room.hpp"
#include "ui/color_chooser.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;

namespace {

// The identifiers of the chooser's controls, in the order of its own list.
enum : int { kHex = 100, kRed, kGreen, kBlue, kPreview, kQuick };

constexpr core::Color kBlue196{255, 43, 108, 196};
constexpr core::Color kRose{255, 200, 90, 120};
constexpr core::Color kBlack{255, 0, 0, 0};

// The layout of the chooser in logical pixels: the field, the bar of hues
// below it, and the color as it was beside the new one.
constexpr core::ScreenRect kField{12, 12, 256, 152};
constexpr core::ScreenRect kHueBar{12, 166, 256, 178};
constexpr core::ScreenRect kSwatch{12, 192, 56, 216};

// A color chooser on the hidden desktop, with what it has reported so far.
struct Opened {
    ui::ColorChooser& chooser;
    std::vector<std::optional<core::Color>>& previews;
    std::vector<std::optional<core::Color>>& results;

    HWND window() const { return chooser.hwnd(); }
    HWND Control(int id) const { return GetDlgItem(window(), id); }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(GetDpiForWindow(window())), 96);
    }
    core::ScreenRect Scaled(const core::ScreenRect& rect) const {
        return {Px(rect.left), Px(rect.top), Px(rect.right), Px(rect.bottom)};
    }
    std::wstring TextOf(int id) const {
        wchar_t text[32]{};
        GetDlgItemTextW(window(), id, text, 32);
        return text;
    }
    // The color that the three channel fields show.
    core::Color Shown() const {
        return {255, static_cast<std::uint8_t>(std::stoi(TextOf(kRed))),
                static_cast<std::uint8_t>(std::stoi(TextOf(kGreen))),
                static_cast<std::uint8_t>(std::stoi(TextOf(kBlue)))};
    }
    void Type(int id, const wchar_t* text) const { SetDlgItemTextW(window(), id, text); }
    void Click(int id) const {
        SendMessageW(window(), WM_COMMAND, MAKEWPARAM(id, BN_CLICKED),
                     reinterpret_cast<LPARAM>(Control(id)));
    }
    void Mouse(UINT message, core::ScreenPoint at) const {
        SendMessageW(window(), message, message == WM_LBUTTONUP ? 0 : MK_LBUTTON,
                     MAKELPARAM(at.x, at.y));
    }
    void Press(core::ScreenPoint at) const {
        Mouse(WM_LBUTTONDOWN, at);
        Mouse(WM_LBUTTONUP, at);
    }
    void TurnPreviewOn() const {
        SendMessageW(Control(kPreview), BM_SETCHECK, BST_CHECKED, 0);
        Click(kPreview);
    }
    // How many pixels of the area the screen shows differently from what the
    // window would paint now. The area must hold no controls.
    int StaleIn(const core::ScreenRect& area) const {
        return test::StalePixels(window(), RECT{area.left, area.top, area.right, area.bottom});
    }
};

struct Reports {
    std::vector<std::optional<core::Color>> previews;
    std::vector<std::optional<core::Color>> results;
};

bool WithChooser(core::Color color, const std::vector<core::Color>& recent, Reports& reports,
                 const std::function<void(const Opened&)>& body) {
    return OnHiddenDesktop([&] {
        ui::ColorChooser chooser(
            color, recent,
            [&reports](std::optional<core::Color> shown) { reports.previews.push_back(shown); },
            [&reports](std::optional<core::Color> chosen) { reports.results.push_back(chosen); });
        CHECK(chooser.Open(L"Caption color", RECT{200, 200, 700, 700}));
        PaintPending();
        body({chooser, reports.previews, reports.results});
    });
}

}  // namespace

TEST(ColorChooserShowsTheColorInEveryForm) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        CHECK(opened.TextOf(kHex) == L"#2B6CC4");
        CHECK(opened.Shown() == kBlue196);

        // Tab goes through the fields, stops once at the quick colors, and
        // ends at the buttons.
        std::vector<int> order;
        const HWND first = GetNextDlgTabItem(opened.window(), nullptr, FALSE);
        for (HWND at = first; at && order.size() < 30;) {
            order.push_back(GetDlgCtrlID(at));
            at = GetNextDlgTabItem(opened.window(), at, FALSE);
            if (at == first) {
                break;
            }
        }
        const std::vector<int> expected{kHex,   kRed,     kGreen, kBlue,
                                        kQuick, kPreview, IDOK,   IDCANCEL};
        CHECK(order == expected);
        // The arrows go through the quick colors and stay among them.
        const HWND firstQuick = opened.Control(kQuick);
        const HWND lastQuick =
            opened.Control(kQuick + static_cast<int>(core::kQuickColorCount) - 1);
        CHECK(GetNextDlgGroupItem(opened.window(), firstQuick, FALSE) ==
              opened.Control(kQuick + 1));
        CHECK(GetNextDlgGroupItem(opened.window(), firstQuick, TRUE) == lastQuick);
        CHECK(GetFocus() == opened.Control(IDOK));
        // Nothing is shown on the photos, and nothing is reported, without a change.
        CHECK(opened.previews.empty() && opened.results.empty());
    });
    CHECK(ran);
}

TEST(ColorChooserDrawsItsCheckBoxItself) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        // What the check box asks its dialog before the system would draw it.
        const HWND preview = opened.Control(kPreview);
        RECT client{};
        GetClientRect(preview, &client);
        test::Canvas canvas(client.right, client.bottom);
        NMCUSTOMDRAW draw{};
        draw.hdr.hwndFrom = preview;
        draw.hdr.idFrom = kPreview;
        draw.hdr.code = static_cast<UINT>(NM_CUSTOMDRAW);
        draw.dwDrawStage = CDDS_PREPAINT;
        draw.hdc = canvas.dc();
        draw.rc = client;
        const auto ask = [&] {
            return SendMessageW(opened.window(), WM_NOTIFY, kPreview,
                                reinterpret_cast<LPARAM>(&draw));
        };
        // The dialog draws it and leaves nothing to the system, whose picture
        // of a check box is stretched at some scales and whose focus mark is
        // a dotted rectangle.
        CHECK(ask() == CDRF_SKIPDEFAULT);
        const int boxX = opened.Px(4 + 3);
        const int boxY = client.bottom / 2 - opened.Px(4);
        const COLORREF empty = canvas.At(boxX, boxY);
        SendMessageW(preview, BM_SETCHECK, BST_CHECKED, 0);
        CHECK(ask() == CDRF_SKIPDEFAULT);
        CHECK(canvas.At(boxX, boxY) != empty);
        // The box stands at the margin of the dialog, like the fields above it.
        RECT place{};
        GetWindowRect(preview, &place);
        MapWindowPoints(nullptr, opened.window(), reinterpret_cast<POINT*>(&place), 2);
        CHECK(place.left + opened.Px(4) == opened.Scaled(kField).left);
    });
    CHECK(ran);
}

TEST(ColorChooserTakesATypedHexCode) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        opened.Type(kHex, L"#fa0");
        CHECK((opened.Shown() == core::Color{255, 255, 170, 0}));
        // The field is left as typed while the caret is in it.
        CHECK(opened.TextOf(kHex) == L"#fa0" || opened.TextOf(kHex) == L"#FA0");
        // A code that is not finished, or is no code, changes nothing.
        for (const wchar_t* text : {L"#fa", L"#fa01", L"#", L"", L"zebra"}) {
            opened.Type(kHex, text);
            CHECK_FOR((opened.Shown() == core::Color{255, 255, 170, 0}), text);
        }
        opened.Type(kHex, L"2b6cc4");
        CHECK(opened.Shown() == kBlue196);
        // When the caret leaves, the code is shown in full.
        SetFocus(opened.Control(kHex));
        opened.Type(kHex, L"#fa0");
        SetFocus(opened.Control(IDOK));
        CHECK(opened.TextOf(kHex) == L"#FFAA00");
    });
    CHECK(ran);
}

TEST(ColorChooserTakesTypedChannels) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        opened.Type(kGreen, L"0");
        CHECK(opened.TextOf(kHex) == L"#2B00C4");
        // More than a channel holds is its most; the field shows it once the
        // caret has left.
        SetFocus(opened.Control(kRed));
        opened.Type(kRed, L"300");
        CHECK(opened.TextOf(kHex) == L"#FF00C4");
        CHECK(opened.TextOf(kRed) == L"300");
        SetFocus(opened.Control(kBlue));
        CHECK(opened.TextOf(kRed) == L"255");
        // An emptied field counts as nothing of that channel.
        opened.Type(kBlue, L"");
        CHECK(opened.TextOf(kHex) == L"#FF0000");
    });
    CHECK(ran);
}

TEST(ColorChooserPointerChoosesInTheFieldAndOnTheBar) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        const core::ScreenRect field = opened.Scaled(kField);
        const core::ScreenRect bar = opened.Scaled(kHueBar);
        const int hue = core::ToHsv(kBlue196).hue;
        const int barY = (bar.top + bar.bottom) / 2;
        // The field with the bar and the room around their marks.
        const core::ScreenRect panel{0, 0, field.right + field.left, bar.bottom + opened.Px(6)};
        opened.TurnPreviewOn();
        CHECK(opened.previews.size() == 1 && opened.previews.back() == kBlue196);
        CHECK(opened.StaleIn(panel) == 0);

        // The top right corner of the field is the pure hue, the bottom is black.
        opened.Mouse(WM_LBUTTONDOWN, {field.right, field.top});
        CHECK(GetCapture() == opened.window());
        CHECK(opened.Shown() == core::FromHsv({hue, 255, 255}));
        CHECK(opened.previews.back() == core::FromHsv({hue, 255, 255}));
        CHECK(opened.StaleIn(panel) == 0);
        // Every move shows at once, however long the photos take.
        for (const core::ScreenPoint at :
             {core::ScreenPoint{field.left + 40, field.top + 30},
              core::ScreenPoint{(field.left + field.right) / 2, (field.top + field.bottom) / 2},
              core::ScreenPoint{field.left - 500, field.bottom + 500}}) {
            PaintPending();
            opened.Mouse(WM_MOUSEMOVE, at);
            CHECK(opened.StaleIn(panel) == 0);
        }
        CHECK(opened.Shown() == kBlack);  // beyond the corner counts as the corner
        CHECK(opened.previews.back() == kBlack);
        opened.Mouse(WM_LBUTTONUP, {field.left, field.bottom});
        CHECK(GetCapture() != opened.window());
        PaintPending();
        CHECK(opened.StaleIn(panel) == 0);

        // The bar keeps the place in the field and changes the hue.
        opened.Press({field.right, field.top});
        opened.Mouse(WM_LBUTTONDOWN, {bar.left, barY});
        CHECK((opened.Shown() == core::Color{255, 255, 0, 0}));
        CHECK(opened.StaleIn(panel) == 0);
        PaintPending();
        const int middle = (bar.left + bar.right) / 2;
        opened.Mouse(WM_MOUSEMOVE, {middle, barY});
        CHECK(opened.Shown() == core::FromHsv({core::HueAt(bar, middle), 255, 255}));
        CHECK(opened.StaleIn(panel) == 0);
        opened.Mouse(WM_LBUTTONUP, {bar.left, barY});
        CHECK(opened.TextOf(kHex) == core::ColorToHex(opened.Shown()));

        // Without the button held, the pointer changes nothing.
        const core::Color before = opened.Shown();
        const size_t reported = opened.previews.size();
        opened.Mouse(WM_MOUSEMOVE, {field.left + 5, field.top + 5});
        SendMessageW(opened.window(), WM_MOUSELEAVE, 0, 0);
        CHECK(opened.Shown() == before);
        CHECK(opened.previews.size() == reported);
        // With the preview off, the photos get their color back.
        SendMessageW(opened.Control(kPreview), BM_SETCHECK, BST_UNCHECKED, 0);
        opened.Click(kPreview);
        CHECK(!opened.previews.back().has_value());
        opened.Press({field.left, field.top});
        CHECK(opened.previews.size() == reported + 1);
    });
    CHECK(ran);
}

TEST(ColorChooserOffersRecentColorsThenStockOnes) {
    Reports reports;
    const std::vector<core::Color> recent{kRose, kBlue196};
    const bool ran = WithChooser(kBlack, recent, reports, [&recent](const Opened& opened) {
        const std::vector<core::Color> quick = core::QuickColors(recent);
        CHECK(quick.size() == core::kQuickColorCount && quick[0] == kRose && quick[1] == kBlue196);
        for (int i = 0; i < static_cast<int>(quick.size()); ++i) {
            // The name is what screen readers and the hint say.
            CHECK(opened.TextOf(kQuick + i) == core::ColorToHex(quick[i]));
        }
        CHECK(opened.Control(kQuick + static_cast<int>(quick.size())) == nullptr);

        opened.Click(kQuick);
        CHECK(opened.Shown() == kRose);
        CHECK(opened.TextOf(kHex) == L"#C85A78");
        opened.Click(kQuick + 1);
        CHECK(opened.Shown() == kBlue196);
        opened.Click(IDOK);
        CHECK(opened.results.size() == 1 && opened.results.back() == kBlue196);
    });
    CHECK(ran);
}

TEST(ColorChooserGoesBackToTheColorAsItWas) {
    Reports reports;
    const bool ran = WithChooser(kBlue196, {}, reports, [](const Opened& opened) {
        const core::ScreenRect swatch = opened.Scaled(kSwatch);
        const int y = (swatch.top + swatch.bottom) / 2;
        opened.Type(kHex, L"#C85A78");
        // The right half shows the new color and does nothing.
        opened.Press({swatch.right - 3, y});
        CHECK(opened.Shown() == kRose);
        // The left half is the color as it was.
        opened.Press({swatch.left + 3, y});
        CHECK(opened.Shown() == kBlue196);
        CHECK(opened.TextOf(kHex) == L"#2B6CC4");
        CHECK(GetCapture() != opened.window());
    });
    CHECK(ran);
}

TEST(ColorChooserReportsWhatWasChosen) {
    // Canceled: nothing, once, whichever way the window is closed.
    Reports canceled;
    const bool ran = WithChooser(kBlue196, {}, canceled, [](const Opened& opened) {
        opened.Type(kHex, L"#C85A78");
        opened.Click(IDCANCEL);
        CHECK(opened.chooser.closed());
        SendMessageW(opened.window(), WM_CLOSE, 0, 0);
        opened.Click(IDOK);
    });
    CHECK(ran);
    CHECK(canceled.results.size() == 1 && !canceled.results.back().has_value());
    CHECK(canceled.previews.empty());  // the preview was off

    Reports closed;
    CHECK(WithChooser(kBlue196, {}, closed,
                      [](const Opened& opened) { SendMessageW(opened.window(), WM_CLOSE, 0, 0); }));
    CHECK(closed.results.size() == 1 && !closed.results.back().has_value());

    // The field and the bar are coarser than red, green and blue. A color
    // they cannot give exactly stays what it was when they leave it in place.
    // This one lies in the top right corner of the field, at any display scale.
    constexpr core::Color kFine{255, 255, 100, 0};
    const core::Hsv coarse = core::ToHsv(kFine);
    CHECK(coarse.saturation == 255 && coarse.value == 255);
    CHECK(core::FromHsv(coarse) != kFine);
    Reports untouched;
    CHECK(WithChooser(kFine, {}, untouched, [](const Opened& opened) {
        const core::ScreenRect field = opened.Scaled(kField);
        opened.Press({field.left, field.bottom});
        opened.Press({field.right, field.top});
        opened.Click(IDOK);
    }));
    CHECK(untouched.results.size() == 1 && untouched.results.back() == kFine);

    // A color typed exactly is taken as typed, also when the field and the
    // bar cannot tell it from the one before.
    constexpr core::Color kNextToIt{255, 255, 101, 0};
    CHECK(core::ToHsv(kNextToIt) == coarse);
    Reports typed;
    CHECK(WithChooser(kFine, {}, typed, [](const Opened& opened) {
        opened.Type(kGreen, L"101");
        opened.Click(IDOK);
    }));
    CHECK(typed.results.size() == 1 && typed.results.back() == kNextToIt);
}

TEST(ColorChooserHasRoomForItsTextsInEveryLanguage) {
    constexpr core::Color kAny{255, 40, 90, 200};
    for (const test::TestLanguage& language : test::LanguagesToFit()) {
        ui::strings::SetLanguage(&language.texts);
        Reports reports;
        const bool ran = WithChooser(kAny, {}, reports, [&](const Opened& opened) {
            test::CheckTextRoom(opened.window(), L"the colors in " + language.name);
        });
        CHECK(ran);
        ui::strings::SetLanguage(nullptr);
    }

    // And when the language changes under an open window.
    Reports reports;
    const bool ran = WithChooser(kAny, {}, reports, [](const Opened& opened) {
        test::CheckTextRoomAsLanguagesChange(opened.window(), L"the colors");
    });
    CHECK(ran);
}
