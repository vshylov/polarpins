// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/status_strip.hpp"
#include "win/window.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;
using test::StalePixels;

namespace {

constexpr wchar_t kFrameClass[] = L"PolarPinsTestStatusFrame";
constexpr int kFrameWidth = 900;
constexpr int kFrameHeight = 160;

// Stands in for the frame of the Photo Manager, which clips its children.
class Frame final : public win::Window {
public:
    bool Create() {
        return RegisterWindowClass(kFrameClass, 0, nullptr) &&
               CreateNative(kFrameClass, WS_EX_TOOLWINDOW, WS_POPUP | WS_CLIPCHILDREN, nullptr);
    }
};

// What the bar paints at this moment.
std::vector<DWORD> Painted(const ui::StatusStrip& strip, int width, int height) {
    test::Canvas canvas(width, height);
    SendMessageW(strip.hwnd(), WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
    return canvas.Pixels();
}

// The first and the last column of pixels in which two pictures of the same
// size differ, or {width, -1} if they are the same.
std::pair<int, int> ColumnsThatDiffer(const std::vector<DWORD>& one,
                                      const std::vector<DWORD>& other, int width) {
    int first = width;
    int last = -1;
    for (size_t at = 0; at < one.size(); ++at) {
        if (one[at] != other[at]) {
            const int x = static_cast<int>(at % static_cast<size_t>(width));
            first = std::min(first, x);
            last = std::max(last, x);
        }
    }
    return {first, last};
}

}  // namespace

TEST(StatusColumnGrowsForATextThatIsWiderThanIt) {
    const bool ran = OnHiddenDesktop([] {
        Frame frame;
        CHECK(frame.Create());
        ui::StatusStrip strip;
        CHECK(strip.Create(frame.hwnd()));
        strip.SetLook(GetDpiForWindow(frame.hwnd()),
                      static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT)),
                      ui::chrome::CurrentPalette());
        const int height = strip.Height();
        SetWindowPos(frame.hwnd(), nullptr, 0, 0, kFrameWidth, kFrameHeight,
                     SWP_NOZORDER | SWP_SHOWWINDOW);
        SetWindowPos(strip.hwnd(), nullptr, 0, kFrameHeight - height, kFrameWidth, height,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        PaintPending();

        // The count of the photos in a language with longer words than English.
        const std::wstring longText = L"Fotografie sulla scrivania: 144";
        strip.SetColumns({300});
        const std::vector<DWORD> empty = Painted(strip, kFrameWidth, height);
        strip.SetText(0, longText);
        const std::vector<DWORD> whole = Painted(strip, kFrameWidth, height);
        const auto [textLeft, textRight] = ColumnsThatDiffer(empty, whole, kFrameWidth);
        CHECK(textRight > textLeft);

        // A column that is too narrow for it shows it whole all the same.
        strip.SetColumns({40});
        strip.SetText(0, longText);
        const std::vector<DWORD> grown = Painted(strip, kFrameWidth, height);
        CHECK(grown == whole);

        // And the text of the next column begins after it, not over it.
        strip.SetText(1, L"Selezionate: 1");
        const std::vector<DWORD> both = Painted(strip, kFrameWidth, height);
        const auto [nextLeft, nextRight] = ColumnsThatDiffer(grown, both, kFrameWidth);
        CHECK(nextRight > nextLeft);
        CHECK_FOR(nextLeft > textRight + 4,
                  std::to_wstring(nextLeft) + L" after " + std::to_wstring(textRight));

        // A text that fits leaves the next column where it was given.
        strip.SetColumns({300});
        strip.SetText(0, L"");
        const std::vector<DWORD> second = Painted(strip, kFrameWidth, height);
        strip.SetText(0, L"144");
        const std::vector<DWORD> shortAndSecond = Painted(strip, kFrameWidth, height);
        strip.SetText(1, L"");
        const std::vector<DWORD> shortAlone = Painted(strip, kFrameWidth, height);
        CHECK(ColumnsThatDiffer(empty, second, kFrameWidth).first ==
              ColumnsThatDiffer(shortAlone, shortAndSecond, kFrameWidth).first);
    });
    CHECK(ran);
}

TEST(StatusSliderIsWholeAfterEveryChangeOfTheBarsSize) {
    const bool ran = OnHiddenDesktop([] {
        Frame frame;
        CHECK(frame.Create());
        ui::StatusStrip strip;
        CHECK(strip.Create(frame.hwnd()));
        strip.SetLook(GetDpiForWindow(frame.hwnd()),
                      static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT)),
                      ui::chrome::CurrentPalette());
        strip.SetColumns({150});
        strip.SetText(0, L"Photos: 144");
        strip.SetText(1, L"Selected: 1");
        strip.ShowSlider(9, 4, [](int) {});
        SetWindowPos(frame.hwnd(), nullptr, 0, 0, kFrameWidth, kFrameHeight,
                     SWP_NOZORDER | SWP_SHOWWINDOW);

        // As the frame places it: across the bottom, at the frame's width. The
        // slider keeps to the right end, so a wider or narrower bar moves it.
        const int height = strip.Height();
        const auto place = [&](int width, int bottom) {
            SetWindowPos(strip.hwnd(), nullptr, 0, bottom - height, width, height,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            PaintPending();
            return StalePixels(strip.hwnd());
        };
        CHECK(place(600, kFrameHeight) == 0);

        // A drag of the frame's edge, a few pixels at a time, outwards and back.
        for (const int width : {603, 611, 640, 700, 860, 820, 760, 700, 620, 500}) {
            const int stale = place(width, kFrameHeight);
            CHECK_FOR(stale == 0, std::to_wstring(width));
        }
        // A drag of a corner also moves the bar up and down.
        for (const POINT corner : {POINT{507, 153}, POINT{560, 120}, POINT{540, 160}}) {
            const int stale = place(corner.x, corner.y);
            CHECK_FOR(stale == 0, std::to_wstring(corner.x) + L", " + std::to_wstring(corner.y));
        }
    });
    CHECK(ran);
}
