// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "core/ini_document.hpp"
#include "dark_palette.hpp"
#include "frame_drawing.hpp"
#include "icon_checks.hpp"
#include "import_table.hpp"
#include "menu_letters.hpp"
#include "render/handle.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/crop_board.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/toolkit/toolbar_icons.hpp"
#include "win/desktop.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;

namespace {

// Logical pixels, as in crop_board.cpp: a handle of the selection at rest and
// under the pointer.
constexpr int kHandleRadius = 5;
constexpr int kHotHandleRadius = 7;

struct Delegate final : ui::CropBoardDelegate {
    void OnCropPictureNeeded(ui::CropBoardWindow&, const std::filesystem::path& path,
                             int token) override {
        needed = token;
        neededPath = path;
    }
    bool OnCropApplied(core::PhotoId, ui::PictureEdit edit) override {
        applied.push_back(edit.crop);
        sources.push_back(std::move(edit.source));
        return true;
    }
    void OnCropOptionsChanged(const ui::CropBoardOptions& options) override {
        changed.push_back(options);
    }
    void OnCropLoadFailed(const std::wstring&) override {}
    void OnCropTooNarrow() override { ++tooNarrow; }
    void OnCropHelp(const wchar_t*) override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}

    int needed = 0;
    std::filesystem::path neededPath;
    std::vector<ui::CropBoardOptions> changed;
    std::vector<core::CropRatio> applied;
    std::vector<ui::EditSource> sources;
    int tooNarrow = 0;
};

// What the canvas paints: a green picture, darker outside the selection.
struct Painted {
    int width = 0;
    int height = 0;
    std::vector<DWORD> pixels;  // 0x00RRGGBB

    DWORD At(int x, int y) const { return pixels[static_cast<size_t>(y) * width + x]; }
    static int Red(DWORD pixel) { return static_cast<int>((pixel >> 16) & 0xFF); }
    static int Green(DWORD pixel) { return static_cast<int>((pixel >> 8) & 0xFF); }
    static int Blue(DWORD pixel) { return static_cast<int>(pixel & 0xFF); }

    static bool IsPicture(DWORD pixel) {
        return Red(pixel) < 20 && Green(pixel) > 235 && Blue(pixel) < 20;
    }
    static bool IsLight(DWORD pixel) {
        return Red(pixel) > 215 && Green(pixel) > 215 && Blue(pixel) > 215;
    }
    static bool IsWhite(DWORD pixel) { return pixel == 0x00FFFFFF; }
    // A line of the grid: light over the green picture, which has no red or blue.
    static bool IsGridLine(DWORD pixel) { return Red(pixel) > 100 && Blue(pixel) > 100; }
    // The dark edge beside a line: the picture, darker.
    static bool IsGridEdge(DWORD pixel) {
        return Red(pixel) < 20 && Blue(pixel) < 20 && Green(pixel) > 120 && Green(pixel) < 235;
    }
    // The dot of a handle: the blue of the dialogs' sliders.
    static bool IsAccent(DWORD pixel) {
        return std::abs(Red(pixel) - 0) < 12 && std::abs(Green(pixel) - 95) < 12 &&
               std::abs(Blue(pixel) - 184) < 12;
    }

    int CountAccent() const { return static_cast<int>(std::ranges::count_if(pixels, IsAccent)); }

    // The selection: where the picture is not shaded.
    RECT Selection() const {
        RECT bounds{width, height, 0, 0};
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (IsPicture(At(x, y))) {
                    bounds.left = std::min<LONG>(bounds.left, x);
                    bounds.top = std::min<LONG>(bounds.top, y);
                    bounds.right = std::max<LONG>(bounds.right, x + 1);
                    bounds.bottom = std::max<LONG>(bounds.bottom, y + 1);
                }
            }
        }
        return bounds;
    }
};

struct Board {
    ui::CropBoardWindow& window;
    HWND canvas = nullptr;
    const Delegate& delegate;

    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(GetDpiForWindow(canvas)), 96);
    }
    Painted Paint() const {
        RECT client{};
        GetClientRect(canvas, &client);
        test::Canvas target(client.right, client.bottom);
        SendMessageW(canvas, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(target.dc()), PRF_CLIENT);
        return {client.right, client.bottom, target.Pixels()};
    }
    void Mouse(UINT message, POINT at, WPARAM keys = 0) const {
        SendMessageW(canvas, message, keys, MAKELPARAM(at.x, at.y));
    }
    // The screen after the canvas has painted what it asked to, without the
    // messages that wait in the queue: the pointer of the test is nowhere, so
    // the system has one there that takes it away again.
    int StaleAfterPainting() const {
        UpdateWindow(canvas);
        return test::StalePixels(canvas);
    }
};

constexpr core::CropRatio kMiddle{0.25f, 0.25f, 0.5f, 0.5f};

// A Crop Board with a green picture, 300 by 400 unless the test says otherwise,
// and a part of it selected.
bool WithBoard(const core::CropRatio& selected, const std::function<void(const Board&)>& body,
               core::CropGrid grid = core::CropGrid::Off, SIZE picture = {300, 400}) {
    return OnHiddenDesktop([&] {
        Delegate delegate;
        ui::CropBoardWindow window(1, selected, {false, grid}, delegate);
        // As large as it may be, but not larger than a small screen. The limit grows with the
        // scale, as all that the window has around its canvas does: at 225%, 900 pixels left the
        // canvas so low that the handles of a selection covered its edges.
        constexpr core::ScreenRect kAnchor{100, 100, 300, 300};
        const float scale = win::MonitorBoundsAt(kAnchor.left, kAnchor.top).scale;
        const int widest = static_cast<int>(1200 * scale);
        const int highest = static_cast<int>(900 * scale);
        const core::ScreenRect area{0, 0, std::min(GetSystemMetrics(SM_CXSCREEN), widest),
                                    std::min(GetSystemMetrics(SM_CYSCREEN), highest)};
        CHECK(window.Open(kAnchor, area, true));
        CHECK(delegate.needed != 0);
        window.DeliverPicture(delegate.needed,
                              test::SolidPicture(picture.cx, picture.cy, test::kGreen), picture.cx,
                              picture.cy);
        PaintPending();
        CHECK(test::IsWhollyOnScreen(window.hwnd()));
        const HWND canvas = FindWindowExW(window.hwnd(), nullptr, L"PolarPins.CropCanvas", nullptr);
        CHECK(canvas != nullptr);
        if (canvas) {
            body({window, canvas, delegate});
        }
    });
}

// Windows would wait in TrackPopupMenu until somebody chooses. While this lives, a menu that
// the code of the program asks for is not shown but counted. Only one at a time.
class CountedMenus {
public:
    CountedMenus() {
        count_ = 0;
        original_ = test::ExchangeImport("TrackPopupMenu", reinterpret_cast<void*>(&Counted));
    }
    ~CountedMenus() {
        if (original_) {
            test::ExchangeImport("TrackPopupMenu", original_);
            original_ = nullptr;
        }
    }
    CountedMenus(const CountedMenus&) = delete;
    CountedMenus& operator=(const CountedMenus&) = delete;

    // False if the test program has no place for the function. Then a menu would open.
    bool placed() const { return original_ != nullptr; }
    int count() const { return count_; }

private:
    static BOOL WINAPI Counted(HMENU, UINT, int, int, int, HWND, const RECT*) {
        ++count_;
        return TRUE;
    }

    static inline int count_ = 0;
    static inline void* original_ = nullptr;
};

// What two fingers do on a touch screen comes with WM_GESTURE, in something that only Windows
// can make. While this lives, the code of the program reads what the test says in its place.
// Only one at a time.
class Gestures {
public:
    Gestures() {
        closed_ = 0;
        read_ = test::ExchangeImport("GetGestureInfo", reinterpret_cast<void*>(&Read));
        close_ = test::ExchangeImport("CloseGestureInfoHandle", reinterpret_cast<void*>(&Close));
    }
    ~Gestures() {
        if (read_) {
            test::ExchangeImport("GetGestureInfo", read_);
            read_ = nullptr;
        }
        if (close_) {
            test::ExchangeImport("CloseGestureInfoHandle", close_);
            close_ = nullptr;
        }
    }
    Gestures(const Gestures&) = delete;
    Gestures& operator=(const Gestures&) = delete;

    // False if the test program has no place for the functions.
    bool placed() const { return read_ != nullptr && close_ != nullptr; }
    // How many messages the code has read to their end.
    int closed() const { return closed_; }

    // Sends the window one message of a gesture, with the middle of the fingers at a place in
    // the window, and how far apart they are if they spread.
    void Tell(HWND window, DWORD gesture, DWORD flags, POINT middle, int apart = 0) const {
        ClientToScreen(window, &middle);
        told_ = {};
        told_.cbSize = sizeof(told_);
        told_.dwID = gesture;
        told_.dwFlags = flags;
        told_.hwndTarget = window;
        told_.ptsLocation = {static_cast<SHORT>(middle.x), static_cast<SHORT>(middle.y)};
        told_.ullArguments = static_cast<ULONGLONG>(apart);
        // Windows sends no WM_GESTURE with something that it has not made itself: SendMessage
        // fails with "invalid handle", and the window hears nothing. So the procedure of the
        // window is called, as Windows calls it.
        const auto procedure = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window, GWLP_WNDPROC));
        CallWindowProcW(procedure, window, WM_GESTURE, 0, kHandle);
    }

private:
    static constexpr LPARAM kHandle = 0x7E57;

    static BOOL WINAPI Read(HGESTUREINFO handle, GESTUREINFO* info) {
        if (reinterpret_cast<LPARAM>(handle) != kHandle || !info ||
            info->cbSize != sizeof(GESTUREINFO)) {
            return FALSE;
        }
        *info = told_;
        return TRUE;
    }
    static BOOL WINAPI Close(HGESTUREINFO) {
        ++closed_;
        return TRUE;
    }

    static inline GESTUREINFO told_{};
    static inline int closed_ = 0;
    static inline void* read_ = nullptr;
    static inline void* close_ = nullptr;
};

// How far left of a handle's middle a pixel lies wholly outside a handle at
// rest and wholly inside one under the pointer. The middle is between two
// pixels, so at 100% this pixel reaches from 5 to 6, and the radii are 5 and 7.
int BetweenTheSizes(const Board& board) {
    return (board.Px(kHandleRadius) + board.Px(kHotHandleRadius)) / 2;
}

}  // namespace

// As the Photo Manager and the help are: SdiWindow shows all three in one place.
TEST(CropBoardIsShownWithoutItsFrame) {
    const bool ran = OnHiddenDesktop([] {
        const test::FrameDrawing drawing;
        Delegate delegate;
        ui::CropBoardWindow window(1, kMiddle, {false, core::CropGrid::Off}, delegate);
        CHECK(window.Open({100, 100, 300, 300}, {0, 0, 1000, 700}, true));
        // It shows when it has its picture.
        CHECK(!IsWindowVisible(window.hwnd()));
        CHECK(drawing.Of(window.hwnd()).empty());
        window.DeliverPicture(delegate.needed, test::SolidPicture(300, 400, test::kGreen), 300,
                              400);
        test::CheckShownWithoutFrame(drawing, window.hwnd());
    });
    CHECK(ran);
}

// The window takes the display scale of the monitor that most of it lies on, and its size and its
// place are reckoned with that scale. Made on another monitor and moved from there, it would be
// told the scale of its own one on the way, and change its size and miss its place. A test has one
// monitor, so what is asked is where the window waits for its picture.
TEST(CropBoardIsMadeOnTheMonitorThatItOpensOn) {
    const bool ran = OnHiddenDesktop([] {
        const float scale = win::PrimaryMonitor().scale;
        const auto px = [scale](int logical) { return static_cast<int>(logical * scale); };
        const core::ScreenRect area{0, 0, px(1200), px(900)};
        const struct {
            core::ScreenRect photo;
            bool centered = false;
        } cases[] = {
            // Opened from the Photo Manager, with the photo on the next monitor.
            {{px(1300), px(400), px(1400), px(500)}, true},
            // Opened from a photo at the edge of its monitor.
            {{px(1050), px(400), px(1150), px(500)}, false},
        };
        for (const auto& [photo, centered] : cases) {
            Delegate delegate;
            ui::CropBoardWindow window(1, kMiddle, {false, core::CropGrid::Off}, delegate);
            CHECK(window.Open(photo, area, centered));
            RECT made{};
            CHECK(GetWindowRect(window.hwnd(), &made));
            CHECK(made.left >= area.left && made.right <= area.right);
            CHECK(made.top >= area.top && made.bottom <= area.bottom);
        }
    });
    CHECK(ran);
}

TEST(CropBoardOutlinesTheSelection) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const Painted painted = board.Paint();
        const RECT selection = painted.Selection();
        CHECK(selection.right - selection.left > 50 && selection.bottom - selection.top > 50);
        // A light line right outside the selection, between the handles, with
        // the shaded picture beyond it.
        const int quarterX = selection.left + (selection.right - selection.left) / 4;
        const int quarterY = selection.top + (selection.bottom - selection.top) / 4;
        const int reach = board.Px(kHotHandleRadius) + board.Px(6);
        for (const POINT side : {POINT{0, -1}, POINT{0, 1}, POINT{-1, 0}, POINT{1, 0}}) {
            int x = quarterX;
            int y = quarterY;
            if (side.x != 0) {
                x = side.x < 0 ? selection.left - 1 : selection.right;
            } else {
                y = side.y < 0 ? selection.top - 1 : selection.bottom;
            }
            CHECK(Painted::IsLight(painted.At(x, y)));
            const DWORD beyond = painted.At(x + side.x * reach, y + side.y * reach);
            CHECK(Painted::Green(beyond) > 60 && Painted::Green(beyond) < 160 &&
                  Painted::Red(beyond) < 20);
            CHECK(Painted::IsPicture(painted.At(x - side.x * reach, y - side.y * reach)));
        }
    });
    CHECK(ran);
}

TEST(CropBoardPutsRoundHandlesOnTheSelection) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const Painted painted = board.Paint();
        const RECT selection = painted.Selection();
        const int middleX = (selection.left + selection.right) / 2;
        const int middleY = (selection.top + selection.bottom) / 2;
        const int radius = board.Px(kHandleRadius);
        const POINT places[] = {
            {selection.left, selection.top},  {middleX, selection.top},
            {selection.right, selection.top}, {selection.left, middleY},
            {selection.right, middleY},       {selection.left, selection.bottom},
            {middleX, selection.bottom},      {selection.right, selection.bottom},
        };
        for (const POINT place : places) {
            // A white disc around the point on the selection's edge.
            CHECK(Painted::IsWhite(painted.At(place.x, place.y)));
            CHECK(Painted::IsWhite(painted.At(place.x - 1, place.y - 1)));
            CHECK(Painted::IsWhite(painted.At(place.x + radius - 2, place.y)));
            CHECK(Painted::IsWhite(painted.At(place.x, place.y - radius + 1)));
            // Round: the corners of its square are no part of it.
            CHECK(!Painted::IsLight(painted.At(place.x + radius - 1, place.y + radius - 1)));
            CHECK(!Painted::IsLight(painted.At(place.x - radius, place.y - radius)));
        }
        // No handle has a dot while the pointer is elsewhere.
        CHECK(painted.CountAccent() == 0);
    });
    CHECK(ran);
}

// The whole width of the picture: the handles on its edges are not pushed
// inside it, away from the line they belong to.
TEST(CropBoardHandlesLieOnTheEdgeOfThePictureToo) {
    const bool ran = WithBoard({0, 0.25f, 1, 0.5f}, [](const Board& board) {
        const Painted painted = board.Paint();
        const RECT selection = painted.Selection();
        const int middleY = (selection.top + selection.bottom) / 2;
        const int inner = board.Px(kHandleRadius) - 2;
        CHECK(Painted::IsWhite(painted.At(selection.left - inner, middleY)));
        CHECK(Painted::IsWhite(painted.At(selection.left + inner - 1, middleY)));
        CHECK(Painted::IsWhite(painted.At(selection.right + inner - 1, selection.top)));
        CHECK(Painted::IsWhite(painted.At(selection.right - inner, selection.bottom)));
        // The line lies on the dark room around the picture there.
        const int quarterY = selection.top + (selection.bottom - selection.top) / 4;
        CHECK(Painted::IsLight(painted.At(selection.left - 1, quarterY)));
        CHECK(Painted::Green(painted.At(selection.left - 3, quarterY)) < 60);
    });
    CHECK(ran);
}

// As the thumb of a slider in the dialogs: larger, with a dot in the accent
// color.
TEST(CropBoardHandleGrowsUnderThePointer) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const RECT selection = board.Paint().Selection();
        const POINT corner{selection.left, selection.top};
        const POINT opposite{selection.right, selection.bottom};
        const POINT inside{(selection.left + selection.right) / 2,
                           (selection.top + selection.bottom) / 2};
        const int between = BetweenTheSizes(board);
        CHECK(!Painted::IsLight(board.Paint().At(corner.x - between, corner.y)));

        board.Mouse(WM_MOUSEMOVE, corner);
        CHECK(board.StaleAfterPainting() == 0);
        const Painted hot = board.Paint();
        CHECK(Painted::IsAccent(hot.At(corner.x, corner.y)));
        CHECK(Painted::IsWhite(hot.At(corner.x - between, corner.y)));
        const int dot = hot.CountAccent();
        CHECK(dot > 20);
        // Only that handle.
        CHECK(!Painted::IsLight(hot.At(opposite.x + between, opposite.y)));

        // Off the handle, it is as it was.
        board.Mouse(WM_MOUSEMOVE, inside);
        CHECK(board.StaleAfterPainting() == 0);
        CHECK(board.Paint().CountAccent() == 0);

        // The same when the pointer goes from the handle out of the canvas.
        board.Mouse(WM_MOUSEMOVE, corner);
        CHECK(board.Paint().CountAccent() == dot);
        SendMessageW(board.canvas, WM_MOUSELEAVE, 0, 0);
        CHECK(board.StaleAfterPainting() == 0);
        CHECK(board.Paint().CountAccent() == 0);
    });
    CHECK(ran);
}

TEST(CropBoardHandleShowsThatItIsHeld) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const RECT selection = board.Paint().Selection();
        const POINT corner{selection.left, selection.top};
        const int between = BetweenTheSizes(board);
        board.Mouse(WM_MOUSEMOVE, corner);
        const int hot = board.Paint().CountAccent();

        // The dot shrinks, the disc stays large.
        board.Mouse(WM_LBUTTONDOWN, corner, MK_LBUTTON);
        CHECK(GetCapture() == board.canvas);
        CHECK(board.StaleAfterPainting() == 0);
        const Painted held = board.Paint();
        const int heldDot = held.CountAccent();
        CHECK(heldDot > 10 && heldDot < hot * 3 / 4);
        CHECK(Painted::IsWhite(held.At(corner.x - between, corner.y)));

        // The handle goes with the pointer, held all the way.
        const POINT moved{corner.x + board.Px(20), corner.y + board.Px(30)};
        board.Mouse(WM_MOUSEMOVE, moved, MK_LBUTTON);
        CHECK(board.StaleAfterPainting() == 0);
        const Painted dragged = board.Paint();
        const RECT smaller = dragged.Selection();
        CHECK(std::abs(smaller.left - moved.x) <= 2 && std::abs(smaller.top - moved.y) <= 2);
        CHECK(smaller.right == selection.right && smaller.bottom == selection.bottom);
        CHECK(Painted::IsAccent(dragged.At(smaller.left, smaller.top)));
        CHECK(dragged.CountAccent() == heldDot);
        CHECK(!Painted::IsLight(dragged.At(corner.x, corner.y)));

        // Let go, it is still under the pointer.
        board.Mouse(WM_LBUTTONUP, moved);
        CHECK(GetCapture() != board.canvas);
        CHECK(board.StaleAfterPainting() == 0);
        CHECK(board.Paint().CountAccent() == hot);
    });
    CHECK(ran);
}

// The handle goes far outside the picture, the selection only to its edge. A
// short move afterwards is a short move: the opposite corner used to jump to
// the corner of the picture.
TEST(CropBoardMovesTheSelectionAfterAHandleWentOutsideThePicture) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const RECT selection = board.Paint().Selection();
        const POINT corner{selection.right, selection.bottom};
        const POINT outside{corner.x + board.Px(3000), corner.y + board.Px(3000)};
        board.Mouse(WM_LBUTTONDOWN, corner, MK_LBUTTON);
        board.Mouse(WM_MOUSEMOVE, outside, MK_LBUTTON);
        board.Mouse(WM_LBUTTONUP, outside);
        const RECT larger = board.Paint().Selection();
        CHECK(larger.left == selection.left && larger.top == selection.top);
        CHECK(larger.right > selection.right && larger.bottom > selection.bottom);

        const int step = board.Px(10);
        const POINT inside{(larger.left + larger.right) / 2, (larger.top + larger.bottom) / 2};
        const POINT moved{inside.x - step, inside.y - step};
        board.Mouse(WM_LBUTTONDOWN, inside, MK_LBUTTON);
        board.Mouse(WM_MOUSEMOVE, moved, MK_LBUTTON);
        board.Mouse(WM_LBUTTONUP, moved);
        const RECT after = board.Paint().Selection();
        CHECK(std::abs(after.left - (larger.left - step)) <= 2);
        CHECK(std::abs(after.top - (larger.top - step)) <= 2);
        CHECK(std::abs(after.right - (larger.right - step)) <= 2);
        CHECK(std::abs(after.bottom - (larger.bottom - step)) <= 2);
    });
    CHECK(ran);
}

namespace {

// Where a row or a column of the painting crosses lines of the grid: the
// first pixel of each line and how thick it is there.
struct Crossings {
    std::vector<int> starts;
    std::vector<int> widths;
};

Crossings LinesAlong(const Painted& painted, POINT from, POINT step, int count) {
    Crossings found;
    bool inLine = false;
    for (int i = 0; i < count; ++i) {
        const bool line = Painted::IsGridLine(painted.At(from.x + step.x * i, from.y + step.y * i));
        if (line && !inLine) {
            found.starts.push_back(step.x != 0 ? from.x + i : from.y + i);
            found.widths.push_back(0);
        }
        if (line) {
            ++found.widths.back();
        }
        inLine = line;
    }
    return found;
}

// Away from the handles, which are light too, and from their shadows.
int HandleMargin(const Board& board) {
    constexpr float kReach = kHotHandleRadius + render::kHandleRim + render::kHandleShadowReach;
    return board.Px(static_cast<int>(std::ceil(kReach))) + 1;
}

// Two lines across the area and two down it, each a hairline thick, at the
// given part of its width and height from either edge, with a dark edge on
// each side. None goes beyond the area.
void CheckGrid(const Board& board, const Painted& painted, const RECT& area, double fraction) {
    const int hairline = std::max(1, static_cast<int>(GetDpiForWindow(board.canvas)) / 96);
    const int margin = HandleMargin(board);
    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    // A row and a column that no line of either grid lies on.
    const int row = area.top + height / 4;
    const int column = area.left + width / 4;
    const Crossings across =
        LinesAlong(painted, {area.left + margin, row}, {1, 0}, width - margin * 2);
    const Crossings down =
        LinesAlong(painted, {column, area.top + margin}, {0, 1}, height - margin * 2);
    CHECK(across.starts.size() == 2);
    CHECK(down.starts.size() == 2);
    if (across.starts.size() != 2 || down.starts.size() != 2) {
        return;
    }
    const auto lieAt = [&](const Crossings& lines, int start, int length) {
        bool right = true;
        for (size_t i = 0; i < 2; ++i) {
            const double middle = lines.starts[i] + lines.widths[i] / 2.0;
            const double expected = start + length * (i == 0 ? fraction : 1 - fraction);
            right = right && std::abs(middle - expected) <= 1 && lines.widths[i] == hairline;
        }
        return right;
    };
    const bool acrossRight = lieAt(across, area.left, width);
    const bool downRight = lieAt(down, area.top, height);
    CHECK(acrossRight);
    CHECK(downRight);
    for (size_t i = 0; i < 2; ++i) {
        CHECK(Painted::IsGridEdge(painted.At(across.starts[i] - 1, row)));
        CHECK(Painted::IsGridEdge(painted.At(across.starts[i] + across.widths[i], row)));
        CHECK(Painted::IsGridEdge(painted.At(column, down.starts[i] - 1)));
        CHECK(Painted::IsGridEdge(painted.At(column, down.starts[i] + down.widths[i])));
    }
    CHECK(LinesAlong(painted, {0, row}, {1, 0}, area.left - margin).starts.empty());
    CHECK(LinesAlong(painted, {column, 0}, {0, 1}, area.top - margin).starts.empty());
}

}  // namespace

TEST(CropBoardHasNoGridAtFirst) {
    CHECK(ui::CropBoardOptions{}.grid == core::CropGrid::Off);
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const Painted painted = board.Paint();
        const RECT selection = painted.Selection();
        const int margin = HandleMargin(board);
        int other = 0;
        for (int y = selection.top + margin; y < selection.bottom - margin; ++y) {
            for (int x = selection.left + margin; x < selection.right - margin; ++x) {
                other += Painted::IsPicture(painted.At(x, y)) ? 0 : 1;
            }
        }
        CHECK(other == 0);
    });
    CHECK(ran);
}

// What the photo will show is divided, not the shaded rest of the picture.
TEST(CropBoardDrawsTheRuleOfThirdsOverTheSelection) {
    const bool ran = WithBoard(
        kMiddle,
        [](const Board& board) {
            const Painted painted = board.Paint();
            CheckGrid(board, painted, painted.Selection(), 1.0 / 3);
        },
        core::CropGrid::Thirds);
    CHECK(ran);
}

TEST(CropBoardDrawsTheGoldenRatioOverTheSelection) {
    const bool ran = WithBoard(
        {0.1f, 0.2f, 0.7f, 0.6f},
        [](const Board& board) {
            const Painted painted = board.Paint();
            CheckGrid(board, painted, painted.Selection(), 0.381966);
        },
        core::CropGrid::GoldenRatio);
    CHECK(ran);
}

TEST(CropBoardGridDividesTheWholePictureWithoutASelection) {
    const bool ran = WithBoard(
        {0, 0, 0, 0},
        [](const Board& board) {
            const Painted painted = board.Paint();
            // Nothing is shaded, so this is the whole picture.
            const RECT picture = painted.Selection();
            CHECK(picture.right - picture.left > 200 && picture.bottom - picture.top > 200);
            CheckGrid(board, painted, picture, 1.0 / 3);
        },
        core::CropGrid::Thirds);
    CHECK(ran);
}

TEST(CropBoardMenuChoosesTheGrid) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        // The last item of the Options menu.
        const HMENU options = GetSubMenu(GetMenu(board.window.hwnd()), 4);
        const HMENU grid = GetSubMenu(options, GetMenuItemCount(options) - 1);
        CHECK(grid != nullptr && GetMenuItemCount(grid) == 3);
        if (!grid || GetMenuItemCount(grid) != 3) {
            return;
        }
        const auto checked = [grid](int index) {
            return (GetMenuState(grid, static_cast<UINT>(index), MF_BYPOSITION) & MF_CHECKED) != 0;
        };
        CHECK(checked(0) && !checked(1) && !checked(2));

        SendMessageW(board.window.hwnd(), WM_COMMAND, MAKEWPARAM(GetMenuItemID(grid, 1), 0), 0);
        CHECK(board.delegate.changed.size() == 1);
        if (!board.delegate.changed.empty()) {
            const ui::CropBoardOptions& reported = board.delegate.changed.back();
            CHECK(reported.grid == core::CropGrid::Thirds);
            CHECK(!reported.autoClose);
        }
        CHECK(!checked(0) && checked(1) && !checked(2));
        CHECK(board.StaleAfterPainting() == 0);
        const Painted thirds = board.Paint();
        CheckGrid(board, thirds, thirds.Selection(), 1.0 / 3);

        SendMessageW(board.window.hwnd(), WM_COMMAND, MAKEWPARAM(GetMenuItemID(grid, 2), 0), 0);
        CHECK(board.delegate.changed.size() == 2);
        CHECK(checked(2));
        const Painted golden = board.Paint();
        CheckGrid(board, golden, golden.Selection(), 0.381966);

        // A setting chosen elsewhere is not reported back.
        board.window.SetOptions({false, core::CropGrid::Off});
        CHECK(board.delegate.changed.size() == 2);
        CHECK(checked(0) && !checked(2));
        CHECK(board.StaleAfterPainting() == 0);
        const Painted plain = board.Paint();
        const RECT selection = plain.Selection();
        const int margin = HandleMargin(board);
        const int row = selection.top + (selection.bottom - selection.top) / 4;
        CHECK(LinesAlong(plain, {selection.left + margin, row}, {1, 0},
                         selection.right - selection.left - margin * 2)
                  .starts.empty());
    });
    CHECK(ran);
}

// The status bar is drawn, so its text can only be seen in its pixels.
TEST(CropBoardWritesTheZoomInTheNewLanguageAtOnce) {
    // The columns of the status bar, in logical pixels, as in crop_board.cpp.
    constexpr int kZoomStart = 130;
    constexpr int kZoomEnd = 210;
    const core::IniDocument onlyTheZoom =
        core::IniDocument::Parse(L"[Strings]\nCropBoard.LblStatusZoom.Caption=%d,%d %\n");
    const bool ran = WithBoard(kMiddle, [&](const Board& board) {
        const HWND window = board.window.hwnd();
        const HWND bar = FindWindowExW(window, nullptr, L"PolarPins.StatusStrip", nullptr);
        CHECK(bar != nullptr);
        RECT client{};
        GetClientRect(bar, &client);
        const auto paintedIn = [&](const core::IniDocument* texts) {
            ui::strings::SetLanguage(texts);
            SendMessageW(window, ui::strings::LanguageChangedMessage(), 0, 0);
            test::Canvas canvas(client.right, client.bottom);
            SendMessageW(bar, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()), PRF_CLIENT);
            return canvas.Pixels();
        };

        const std::vector<DWORD> english = paintedIn(nullptr);
        const std::vector<DWORD> translated = paintedIn(&onlyTheZoom);
        int changed = 0;
        int elsewhere = 0;
        for (size_t i = 0; i < english.size(); ++i) {
            if (english[i] != translated[i]) {
                const int x = static_cast<int>(i) % client.right;
                ++(x >= board.Px(kZoomStart) && x < board.Px(kZoomEnd) ? changed : elsewhere);
            }
        }
        CHECK(changed > 0);
        CHECK(elsewhere == 0);
        CHECK(paintedIn(nullptr) == english);
    });
    ui::strings::SetLanguage(nullptr);
    CHECK(ran);
}

TEST(CropBoardMenuItemsHaveLettersOfTheirOwnInEveryLanguage) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        test::CheckAccessLettersInEveryLanguage(board.window.hwnd(), L"CropBoard.");
    });
    CHECK(ran);
}

namespace {

// What Enter does: the default item of the File menu.
void Apply(const Board& board) {
    const HMENU file = GetSubMenu(GetMenu(board.window.hwnd()), 0);
    const UINT apply = GetMenuDefaultItem(file, FALSE, 0);
    CHECK(apply != static_cast<UINT>(-1));
    SendMessageW(board.window.hwnd(), WM_COMMAND, MAKEWPARAM(apply, 0), 0);
}

}  // namespace

TEST(CropBoardDoesNotApplyASelectionTooLongAndNarrowForAPhoto) {
    // 300 by 40 pixels of the picture.
    const bool ran = WithBoard({0, 0.25f, 1, 0.1f}, [](const Board& board) {
        // Even a board that closes after applying stays, so that the selection can be changed.
        board.window.SetOptions({true, core::CropGrid::Off});
        Apply(board);
        CHECK(board.delegate.tooNarrow == 1 && board.delegate.applied.empty());
        CHECK(!board.window.closed() && IsWindowVisible(board.window.hwnd()));

        // A click beside the selection leaves none, and the whole picture fits.
        board.Mouse(WM_LBUTTONDOWN, {2, 2}, MK_LBUTTON);
        board.Mouse(WM_LBUTTONUP, {2, 2});
        Apply(board);
        CHECK(board.delegate.tooNarrow == 1);
        CHECK(board.delegate.applied.size() == 1);
        if (!board.delegate.applied.empty()) {
            CHECK((board.delegate.applied.front() == core::CropRatio{}));
        }
    });
    CHECK(ran);
}

TEST(CropBoardDoesNotApplyAWholePictureTooLongAndNarrowForAPhoto) {
    const bool ran =
        WithBoard({},
                  [](const Board& board) {
                      Apply(board);
                      CHECK(board.delegate.tooNarrow == 1 && board.delegate.applied.empty());
                  },
                  core::CropGrid::Off, {1000, 200});
    CHECK(ran);
    // A part of it that is at most four times as wide as it is high.
    const bool partRan =
        WithBoard({0.1f, 0, 0.8f, 1},
                  [](const Board& board) {
                      Apply(board);
                      CHECK(board.delegate.tooNarrow == 0 && board.delegate.applied.size() == 1);
                  },
                  core::CropGrid::Off, {1000, 200});
    CHECK(partRan);
}

namespace {

LONG WidthOf(const RECT& rect) {
    return rect.right - rect.left;
}

int ScrollPosition(HWND canvas, int bar) {
    SCROLLINFO info{sizeof(info), SIF_POS};
    return GetScrollInfo(canvas, bar, &info) ? info.nPos : -1;
}

// Whether the canvas scrolls that way: the picture is larger than it.
bool Scrolls(HWND canvas, int bar) {
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
    return (GetWindowLongPtrW(canvas, GWL_STYLE) & (bar == SB_HORZ ? WS_HSCROLL : WS_VSCROLL)) &&
           GetScrollInfo(canvas, bar, &info) &&
           info.nMax - info.nMin + 1 > static_cast<int>(info.nPage);
}

// The wheel as the canvas gets it, a notch away from the user or toward them.
void Wheel(const Board& board, int notches) {
    SendMessageW(board.canvas, WM_MOUSEWHEEL, MAKEWPARAM(0, notches * WHEEL_DELTA), 0);
}

// Drops a file on the window, as Explorer does.
void DropFile(HWND window, const std::wstring& name) {
    // The memory is zeroed, and an empty name ends the list.
    const HGLOBAL memory =
        GlobalAlloc(GHND, sizeof(DROPFILES) + (name.size() + 2) * sizeof(wchar_t));
    auto* drop = memory ? static_cast<DROPFILES*>(GlobalLock(memory)) : nullptr;
    REQUIRE(drop != nullptr);
    drop->pFiles = sizeof(DROPFILES);
    drop->fWide = TRUE;
    std::ranges::copy(name, reinterpret_cast<wchar_t*>(drop + 1));
    GlobalUnlock(memory);
    // The window frees the memory.
    SendMessageW(window, WM_DROPFILES, reinterpret_cast<WPARAM>(memory), 0);
}

}  // namespace

// The wheel zooms and the scroll bars move the picture. Up to version 0.6.1 the wheel could be
// set to scroll instead: see decision 0110.
TEST(CropBoardWheelZoomsAndTheScrollBarsMoveThePicture) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        // The picture fits the canvas at first, and the wheel zooms into it.
        CHECK(!Scrolls(board.canvas, SB_HORZ) && !Scrolls(board.canvas, SB_VERT));
        const LONG fitted = WidthOf(board.Paint().Selection());
        Wheel(board, 1);
        CHECK(WidthOf(board.Paint().Selection()) > fitted);
        const auto scrollsBothWays = [&board] {
            return Scrolls(board.canvas, SB_HORZ) && Scrolls(board.canvas, SB_VERT);
        };
        for (int i = 0; i < 10 && !scrollsBothWays(); ++i) {
            Wheel(board, 1);
        }
        CHECK(scrollsBothWays());
        const LONG zoomed = WidthOf(board.Paint().Selection());

        // The scroll bars move the picture.
        SendMessageW(board.canvas, WM_VSCROLL, SB_TOP, 0);
        SendMessageW(board.canvas, WM_HSCROLL, SB_TOP, 0);
        CHECK(ScrollPosition(board.canvas, SB_VERT) == 0);
        CHECK(ScrollPosition(board.canvas, SB_HORZ) == 0);
        SendMessageW(board.canvas, WM_VSCROLL, SB_LINEDOWN, 0);
        CHECK(ScrollPosition(board.canvas, SB_VERT) > 0);
        SendMessageW(board.canvas, WM_HSCROLL, SB_PAGEDOWN, 0);
        CHECK(ScrollPosition(board.canvas, SB_HORZ) > 0);
        SendMessageW(board.canvas, WM_VSCROLL, SB_TOP, 0);
        SendMessageW(board.canvas, WM_HSCROLL, SB_TOP, 0);
        CHECK(ScrollPosition(board.canvas, SB_VERT) == 0);
        CHECK(ScrollPosition(board.canvas, SB_HORZ) == 0);

        // Toward the user, the wheel zooms out again, and scrolls nothing.
        Wheel(board, -1);
        CHECK(WidthOf(board.Paint().Selection()) < zoomed);
        CHECK(ScrollPosition(board.canvas, SB_VERT) == 0);
        CHECK(ScrollPosition(board.canvas, SB_HORZ) == 0);
        // The menu of the options has nothing for the wheel: closing by itself, and the grid.
        const HMENU options = GetSubMenu(GetMenu(board.window.hwnd()), 4);
        CHECK_EQ(GetMenuItemCount(options), 3);
        CHECK(board.delegate.changed.empty());
    });
    CHECK(ran);
}

// The same handle under a finger, which leaves the pointer of Windows on it.
TEST(CropBoardHandleStaysAsItIsWhereAFingerLeftIt) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const RECT selection = board.Paint().Selection();
        const POINT corner{selection.left, selection.top};
        const POINT inside{(selection.left + selection.right) / 2,
                           (selection.top + selection.bottom) / 2};
        {
            // A tap on the handle: the pointer goes there, and a button goes down and up.
            const test::AsAFinger finger;
            board.Mouse(WM_MOUSEMOVE, corner);
            CHECK(board.Paint().CountAccent() == 0);
            board.Mouse(WM_LBUTTONDOWN, corner, MK_LBUTTON);
            CHECK(board.Paint().CountAccent() > 0);  // held
            board.Mouse(WM_LBUTTONUP, corner);
            CHECK(board.Paint().CountAccent() == 0);
        }
        // The moves that Windows sends for the pointer that rests there are not marked.
        board.Mouse(WM_MOUSEMOVE, corner);
        CHECK(board.StaleAfterPainting() == 0);
        CHECK(board.Paint().CountAccent() == 0);
        // A mouse that moves is a pointer again.
        board.Mouse(WM_MOUSEMOVE, {corner.x + 1, corner.y});
        CHECK(board.Paint().CountAccent() > 0);
        board.Mouse(WM_MOUSEMOVE, inside);
    });
    CHECK(ran);
}

// A finger comes down near a handle more often than on it, and a pointer there would move the
// selection or begin another one. The finger takes the handle, and the edge keeps the distance
// that it has to the finger.
TEST(CropBoardHandleIsTakenByAFingerThatComesDownNearIt) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const RECT selection = board.Paint().Selection();
        // Beyond the box of the handle, which reaches 7 from the corner, and within the 22 of
        // a finger.
        const int off = board.Px(16);
        const POINT inside{selection.left + off, selection.top + off};
        const POINT outside{selection.right + off, selection.bottom + off};
        const auto drag = [&board](POINT from, POINT by) {
            board.Mouse(WM_MOUSEMOVE, from);
            board.Mouse(WM_LBUTTONDOWN, from, MK_LBUTTON);
            board.Mouse(WM_MOUSEMOVE, {from.x + by.x, from.y + by.y}, MK_LBUTTON);
            board.Mouse(WM_LBUTTONUP, {from.x + by.x, from.y + by.y});
        };
        const auto same = [](const RECT& one, const RECT& other) {
            return std::abs(one.left - other.left) <= 1 && std::abs(one.top - other.top) <= 1 &&
                   std::abs(one.right - other.right) <= 1 &&
                   std::abs(one.bottom - other.bottom) <= 1;
        };

        // The mouse there moves the selection, and back.
        drag(inside, {20, 10});
        RECT moved = selection;
        OffsetRect(&moved, 20, 10);
        CHECK(same(board.Paint().Selection(), moved));
        drag({inside.x + 20, inside.y + 10}, {-20, -10});
        REQUIRE(same(board.Paint().Selection(), selection));

        {
            const test::AsAFinger finger;
            // A finger there takes the corner. Nothing jumps when it comes down.
            board.Mouse(WM_MOUSEMOVE, inside);
            board.Mouse(WM_LBUTTONDOWN, inside, MK_LBUTTON);
            CHECK(same(board.Paint().Selection(), selection));
            CHECK(board.Paint().CountAccent() > 0);  // the handle is held
            board.Mouse(WM_MOUSEMOVE, {inside.x + 20, inside.y + 10}, MK_LBUTTON);
            board.Mouse(WM_LBUTTONUP, {inside.x + 20, inside.y + 10});
            RECT resized = selection;
            resized.left += 20;
            resized.top += 10;
            CHECK(same(board.Paint().Selection(), resized));

            // And from outside the selection, where the mouse would begin another one.
            drag(outside, {-20, -10});
            resized.right -= 20;
            resized.bottom -= 10;
            CHECK(same(board.Paint().Selection(), resized));

            // In its middle, a finger moves the selection as the mouse does.
            const POINT middle{(resized.left + resized.right) / 2,
                               (resized.top + resized.bottom) / 2};
            drag(middle, {-10, 10});
            OffsetRect(&resized, -10, 10);
            CHECK(same(board.Paint().Selection(), resized));
        }
        board.Mouse(WM_MOUSEMOVE, {1, 1});
    });
    CHECK(ran);
}

// A toolbar of Windows marks the button under the pointer itself.
TEST(CropBoardToolbarShowsNoPointerWhereAFingerLeftIt) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const CountedMenus menus;
        REQUIRE(menus.placed());
        const HWND toolbar =
            FindWindowExW(board.window.hwnd(), nullptr, TOOLBARCLASSNAMEW, nullptr);
        REQUIRE(toolbar != nullptr);
        RECT button{};
        REQUIRE(SendMessageW(toolbar, TB_GETITEMRECT, 0, reinterpret_cast<LPARAM>(&button)) != 0);
        const LPARAM on = MAKELPARAM((button.left + button.right) / 2, button.bottom / 2);
        const auto hot = [toolbar] {
            return static_cast<int>(SendMessageW(toolbar, TB_GETHOTITEM, 0, 0));
        };

        // The mouse first: without this, the test would show nothing.
        SendMessageW(toolbar, WM_MOUSEMOVE, 0, on);
        REQUIRE(hot() == 0);
        SendMessageW(toolbar, WM_MOUSELEAVE, 0, 0);
        REQUIRE(hot() == -1);
        {
            // A finger that is held there is a right click when it goes.
            const test::AsAFinger finger;
            SendMessageW(toolbar, WM_MOUSEMOVE, 0, on);
            CHECK_EQ(hot(), -1);
            SendMessageW(toolbar, WM_RBUTTONDOWN, MK_RBUTTON, on);
            SendMessageW(toolbar, WM_RBUTTONUP, 0, on);
            CHECK_EQ(hot(), -1);
        }
        CHECK_EQ(menus.count(), 0);
        SendMessageW(toolbar, WM_MOUSEMOVE, 0, on);
        CHECK_EQ(hot(), -1);
        // A mouse that moves is a pointer again.
        SendMessageW(toolbar, WM_MOUSEMOVE, 0, on + 1);
        CHECK_EQ(hot(), 0);
        SendMessageW(toolbar, WM_MOUSELEAVE, 0, 0);
    });
    CHECK(ran);
}

// On the light bars a toolbar grays the icon of a disabled button itself. On the dark ones its
// gray is too light, so the button gets a picture in the color of its text, which still shows
// what is in the icon: "Paste" is disabled most of the time, and the shape of its clipboard is
// a blot.
TEST(CropBoardToolbarShadesTheIconsOfDisabledButtonsOnTheDarkBars) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        if (ui::chrome::CurrentPalette().highContrast) {
            return;  // silhouettes in the colors of the theme there
        }
        const HWND toolbar =
            FindWindowExW(board.window.hwnd(), nullptr, TOOLBARCLASSNAMEW, nullptr);
        REQUIRE(toolbar != nullptr);
        const auto disabled = [toolbar] {
            return reinterpret_cast<HIMAGELIST>(
                SendMessageW(toolbar, TB_GETDISABLEDIMAGELIST, 0, 0));
        };
        CHECK(disabled() == nullptr);
        {
            const test::DarkPalette dark;
            SendMessageW(board.window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
            REQUIRE(disabled() != nullptr);
            int width = 0;
            int height = 0;
            ImageList_GetIconSize(disabled(), &width, &height);
            // The first buttons of the board: "Open picture", "Copy" and "Paste".
            const ui::ToolbarIcon first[] = {ui::ToolbarIcon::AddPhotos, ui::ToolbarIcon::Copy,
                                             ui::ToolbarIcon::Paste};
            const win::UniqueImageList shades = ui::CreateToolbarShadeList(
                first, width, ui::chrome::DisabledText(ui::chrome::CurrentPalette()));
            const auto shown = test::ImagesOf(disabled());
            const auto expected = test::ImagesOf(shades.get());
            REQUIRE(shown.size() > expected.size() && expected.size() == 3);
            for (size_t i = 0; i < expected.size(); ++i) {
                CHECK_FOR(shown[i] == expected[i], std::to_wstring(i));
            }
        }
        SendMessageW(board.window.hwnd(), WM_SYSCOLORCHANGE, 0, 0);
        CHECK(disabled() == nullptr);
    });
    CHECK(ran);
}

// A right click, or a finger held on a touch screen, asks the window under it for a menu, and a
// window that has none passes the question on to its parent. So the board hears it for its
// toolbar and its status bar too, where it once opened the menu of the picture.
TEST(CropBoardOpensItsMenuOnlyOverThePicture) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const CountedMenus menus;
        REQUIRE(menus.placed());
        const auto askedAt = [](HWND window) {
            RECT rect{};
            GetWindowRect(window, &rect);
            SendMessageW(window, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(window),
                         MAKELPARAM(rect.left + 8, rect.top + 8));
        };

        const HWND toolbar =
            FindWindowExW(board.window.hwnd(), nullptr, TOOLBARCLASSNAMEW, nullptr);
        REQUIRE(toolbar != nullptr);
        askedAt(toolbar);
        CHECK_EQ(menus.count(), 0);
        const HWND status =
            FindWindowExW(board.window.hwnd(), nullptr, L"PolarPins.StatusStrip", nullptr);
        REQUIRE(status != nullptr);
        askedAt(status);
        CHECK_EQ(menus.count(), 0);
        // Windows asks the board itself for its title bar, and shows its own menu there. The
        // place named here is in the window, so that no menu of Windows opens in the test.
        RECT canvas{};
        GetWindowRect(board.canvas, &canvas);
        SendMessageW(board.window.hwnd(), WM_CONTEXTMENU,
                     reinterpret_cast<WPARAM>(board.window.hwnd()),
                     MAKELPARAM(canvas.left + 8, canvas.top + 8));
        CHECK_EQ(menus.count(), 0);

        // Over the picture, by the mouse and by the keyboard, which names no place.
        askedAt(board.canvas);
        CHECK_EQ(menus.count(), 1);
        SendMessageW(board.canvas, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(board.canvas),
                     MAKELPARAM(-1, -1));
        CHECK_EQ(menus.count(), 2);
    });
    CHECK(ran);
}

namespace {

// How wide and how high the zoomed picture is, by the scroll bars of a canvas that scrolls.
SIZE Zoomed(HWND canvas) {
    SCROLLINFO across{sizeof(across), SIF_RANGE};
    SCROLLINFO down{sizeof(down), SIF_RANGE};
    GetScrollInfo(canvas, SB_HORZ, &across);
    GetScrollInfo(canvas, SB_VERT, &down);
    return {across.nMax + 1, down.nMax + 1};
}

}  // namespace

// Two fingers that spread zoom the picture, and what was under them stays there. Two fingers
// that move take the picture along.
TEST(CropBoardIsZoomedAndMovedByTwoFingers) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const Gestures gestures;
        REQUIRE(gestures.placed());
        RECT client{};
        GetClientRect(board.canvas, &client);
        POINT middle{client.right / 2, client.bottom / 2};
        CHECK(!Scrolls(board.canvas, SB_HORZ) && !Scrolls(board.canvas, SB_VERT));
        const LONG fitted = WidthOf(board.Paint().Selection());

        // The first message says where the fingers are, and changes nothing.
        gestures.Tell(board.canvas, GID_ZOOM, GF_BEGIN, middle, 100);
        CHECK(WidthOf(board.Paint().Selection()) == fitted);
        CHECK(!Scrolls(board.canvas, SB_HORZ) && !Scrolls(board.canvas, SB_VERT));
        // Four times as far apart: the picture no longer fits, either way.
        gestures.Tell(board.canvas, GID_ZOOM, 0, middle, 400);
        REQUIRE(Scrolls(board.canvas, SB_HORZ) && Scrolls(board.canvas, SB_VERT));
        const SIZE large = Zoomed(board.canvas);
        gestures.Tell(board.canvas, GID_ZOOM, GF_END, middle, 400);

        // Half as far again, around a place beside the middle.
        GetClientRect(board.canvas, &client);
        const POINT aside{client.right / 3, client.bottom / 4};
        const auto under = [&board](POINT at, SIZE picture) {
            return std::pair{
                static_cast<double>(ScrollPosition(board.canvas, SB_HORZ) + at.x) / picture.cx,
                static_cast<double>(ScrollPosition(board.canvas, SB_VERT) + at.y) / picture.cy};
        };
        const auto before = under(aside, large);
        gestures.Tell(board.canvas, GID_ZOOM, GF_BEGIN, aside, 200);
        gestures.Tell(board.canvas, GID_ZOOM, 0, aside, 300);
        const SIZE larger = Zoomed(board.canvas);
        CHECK(std::abs(larger.cx - large.cx * 3 / 2) <= 2);
        CHECK(std::abs(larger.cy - large.cy * 3 / 2) <= 2);
        const auto after = under(aside, larger);
        CHECK_NEAR(after.first, before.first, 0.01);
        CHECK_NEAR(after.second, before.second, 0.01);
        // And they pinch again.
        gestures.Tell(board.canvas, GID_ZOOM, GF_END, aside, 200);
        CHECK(std::abs(Zoomed(board.canvas).cx - large.cx) <= 2);

        // Two fingers that move up and to the left by 40 and 30 take the picture there.
        const int x = ScrollPosition(board.canvas, SB_HORZ);
        const int y = ScrollPosition(board.canvas, SB_VERT);
        gestures.Tell(board.canvas, GID_PAN, GF_BEGIN, aside);
        gestures.Tell(board.canvas, GID_PAN, 0, {aside.x - 40, aside.y - 30});
        CHECK_EQ(ScrollPosition(board.canvas, SB_HORZ), x + 40);
        CHECK_EQ(ScrollPosition(board.canvas, SB_VERT), y + 30);
        CHECK(std::abs(Zoomed(board.canvas).cx - large.cx) <= 2);
        CHECK_EQ(gestures.closed(), 8);
        CHECK(board.StaleAfterPainting() == 0);
    });
    CHECK(ran);
}

// Windows scrolls a window that has scroll bars with one finger, unless the window says
// otherwise each time that fingers come. On the canvas one finger selects, as the mouse does.
TEST(CropBoardLeavesOneFingerToTheMouse) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        GESTURENOTIFYSTRUCT coming{sizeof(coming), 0, board.canvas, {}, 0};
        SendMessageW(board.canvas, WM_GESTURENOTIFY, 0, reinterpret_cast<LPARAM>(&coming));
        GESTURECONFIG asked[] = {{GID_ZOOM, 0, 0}, {GID_PAN, 0, 0}, {GID_ROTATE, 0, 0}};
        UINT count = 3;
        REQUIRE(GetGestureConfig(board.canvas, 0, 0, &count, asked, sizeof(GESTURECONFIG)) != 0);
        CHECK((asked[0].dwWant & GC_ZOOM) != 0);
        CHECK((asked[1].dwWant & GC_PAN) != 0);
        const DWORD oneFinger =
            GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY;
        CHECK((asked[1].dwBlock & oneFinger) == oneFinger);
        CHECK((asked[1].dwWant & oneFinger) == 0);
        CHECK((asked[2].dwWant & GC_ROTATE) == 0);
    });
    CHECK(ran);
}

// The canvas sets the pointer itself, as a handle or the selection under it asks.
TEST(CropBoardSetsThePointerOverItsCanvas) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        CHECK(SendMessageW(board.canvas, WM_SETCURSOR, reinterpret_cast<WPARAM>(board.canvas),
                           MAKELPARAM(HTCLIENT, WM_MOUSEMOVE)) == TRUE);
    });
    CHECK(ran);
}

// A picture dropped on the board replaces the one of the photo. Applied, it
// goes to the photo with its file, which the photo then keeps.
TEST(CropBoardAppliesAPictureDroppedOnIt) {
    const bool ran = WithBoard(kMiddle, [](const Board& board) {
        const int stored = board.delegate.needed;
        DropFile(board.window.hwnd(), L"C:\\Pictures\\notes.txt");
        CHECK(board.delegate.needed == stored);  // not a picture

        const std::filesystem::path dropped = L"C:\\Pictures\\other.png";
        DropFile(board.window.hwnd(), dropped.native());
        CHECK(board.delegate.needed != stored);
        CHECK(board.delegate.neededPath == dropped);
        board.window.DeliverPicture(board.delegate.needed,
                                    test::SolidPicture(200, 100, test::kGreen), 200, 100);
        Apply(board);
        REQUIRE(board.delegate.sources.size() == 1);
        const auto* path = std::get_if<std::filesystem::path>(&board.delegate.sources.back());
        CHECK(path != nullptr && *path == dropped);

        Apply(board);
        REQUIRE(board.delegate.sources.size() == 2);
        CHECK(std::holds_alternative<std::monostate>(board.delegate.sources.back()));
    });
    CHECK(ran);
}
