// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "core/manager_tiles.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/photo_drag_window.hpp"
#include "win/handles.hpp"

using namespace polarpins;
using test::Channel;
using test::OnHiddenDesktop;

namespace {

// Logical pixels, as in photo_drag_window.cpp.
constexpr int kDragCard = 48;
constexpr int kDragStackStep = 2;
constexpr int kDragCursorOffsetX = 8;
constexpr int kDragCursorOffsetY = 18;

// An image list as the Photo Manager has it at 100%, with one blue thumbnail.
struct Thumbnails {
    Thumbnails() {
        const core::ManagerTiles tiles = core::ComputeManagerTiles(3, 96, 16);
        images.reset(ImageList_Create(tiles.cellSize, tiles.cellHeight, ILC_COLOR32, 1, 1));
        const core::PixelBuffer blue = test::SolidPicture(80, 60, test::kBlue);
        const win::UniqueBitmap cell =
            ui::ComposeThumbnailCell(blue, tiles.cellSize, tiles.cellHeight, tiles.padding, 4, 1);
        CHECK(cell != nullptr);
        image = ImageList_Add(images.get(), cell.get(), nullptr);
        CHECK(image == 0);
    }

    win::UniqueImageList images;
    int image = -1;
};

// The size of the window for so many cards, and where it is for the pointer.
RECT Expected(POINT cursor, int layers, UINT dpi) {
    const auto px = [dpi](int logical) { return MulDiv(logical, static_cast<int>(dpi), 96); };
    const int side = px(kDragCard) + (layers - 1) * px(kDragStackStep);
    const int left = cursor.x - side / 2 + px(kDragCursorOffsetX);
    const int top = cursor.y + px(kDragCursorOffsetY);
    return {left, top, left + side, top + side};
}

bool IsAt(HWND window, const RECT& expected) {
    RECT bounds{};
    GetWindowRect(window, &bounds);
    return EqualRect(&bounds, &expected) != FALSE;
}

// What the window shows, premultiplied BGRA, and as large as the window.
struct Shown {
    explicit Shown(const ui::PhotoDragWindow& cards) {
        const win::LayerBitmap& layer = cards.picture();
        RECT bounds{};
        GetWindowRect(cards.hwnd(), &bounds);
        CHECK(layer.width() == bounds.right - bounds.left);
        CHECK(layer.height() == bounds.bottom - bounds.top);
        side = layer.width();
        const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
        if (bits) {
            pixels.assign(bits, bits + static_cast<size_t>(layer.width()) * layer.height());
        }
    }

    std::uint32_t At(int x, int y) const { return pixels[static_cast<size_t>(y) * side + x]; }
    int Count(bool (*test)(std::uint32_t)) const {
        return static_cast<int>(std::ranges::count_if(pixels, test));
    }

    int side = 0;
    std::vector<std::uint32_t> pixels;
};

bool IsBlue(std::uint32_t pixel) {
    return Channel(pixel, 0) > 200 && Channel(pixel, 1) < 40 && Channel(pixel, 2) < 40;
}
// The sign that the photos cannot be dropped.
bool IsRed(std::uint32_t pixel) {
    return Channel(pixel, 2) > 150 && Channel(pixel, 1) < 80 && Channel(pixel, 0) < 80;
}
// A card, opaque.
bool IsLight(std::uint32_t pixel) {
    return Channel(pixel, 3) == 255 && Channel(pixel, 0) > 230 && Channel(pixel, 1) > 230 &&
           Channel(pixel, 2) > 230;
}

}  // namespace

// The cards follow the pointer below and to the right of it, so that it still
// points at the place of the drop, and they let the mouse through to it.
TEST(PhotoDragCardsFollowThePointer) {
    const bool ran = OnHiddenDesktop([] {
        const Thumbnails thumbnails;
        ui::PhotoDragWindow cards;
        CHECK(cards.Open(thumbnails.images.get(), thumbnails.image, 5, 96));
        CHECK(!IsWindowVisible(cards.hwnd()));  // until it knows where the pointer is

        const LONG_PTR style = GetWindowLongPtrW(cards.hwnd(), GWL_EXSTYLE);
        CHECK((style & WS_EX_TRANSPARENT) != 0);
        CHECK((style & WS_EX_NOACTIVATE) != 0);
        CHECK((style & WS_EX_TOPMOST) != 0);

        // Five photos make a stack of three cards.
        cards.Update({300, 200}, true);
        CHECK(IsWindowVisible(cards.hwnd()));
        CHECK(GetForegroundWindow() != cards.hwnd());
        CHECK(IsAt(cards.hwnd(), Expected({300, 200}, 3, 96)));

        cards.Update({420, 260}, false);
        CHECK(IsAt(cards.hwnd(), Expected({420, 260}, 3, 96)));
    });
    CHECK(ran);
}

TEST(PhotoDragCardsGrowWithTheScale) {
    const bool ran = OnHiddenDesktop([] {
        const Thumbnails thumbnails;
        for (const UINT dpi : {96u, 144u, 192u}) {
            // One photo is one card, and two are two.
            for (const int count : {1, 2}) {
                const std::wstring what =
                    std::to_wstring(dpi) + L" dpi, " + std::to_wstring(count) + L" photos";
                ui::PhotoDragWindow cards;
                CHECK(cards.Open(thumbnails.images.get(), thumbnails.image, count, dpi));
                cards.Update({200, 150}, true);
                CHECK_FOR(IsAt(cards.hwnd(), Expected({200, 150}, count, dpi)), what);
                // The thumbnail fills the front card at every scale.
                const int card = MulDiv(kDragCard, static_cast<int>(dpi), 96);
                CHECK_FOR(Shown(cards).Count(IsBlue) > card * card / 4, what);
            }
        }
    });
    CHECK(ran);
}

// Over a place that takes the photos, the front card shows the photo that
// leads. Elsewhere it shows that they cannot be dropped there.
TEST(PhotoDragCardsShowWhetherThePhotosCanBeDropped) {
    const bool ran = OnHiddenDesktop([] {
        const Thumbnails thumbnails;
        ui::PhotoDragWindow cards;
        CHECK(cards.Open(thumbnails.images.get(), thumbnails.image, 3, 96));

        cards.Update({300, 200}, true);
        const Shown allowed(cards);
        CHECK(allowed.Count(IsBlue) > 400);
        CHECK(allowed.Count(IsRed) == 0);
        // The cards behind the front one show at its left, and the corner
        // beside them is clear.
        CHECK(IsLight(allowed.At(1, allowed.side / 2)));
        CHECK(IsLight(allowed.At(3, allowed.side / 2)));
        CHECK(allowed.At(allowed.side - 1, 0) == 0);
        CHECK(allowed.At(0, allowed.side - 1) == 0);

        // A move that keeps the place keeps the picture.
        cards.Update({310, 205}, true);
        CHECK(Shown(cards).pixels == allowed.pixels);

        cards.Update({320, 210}, false);
        const Shown refused(cards);
        CHECK(refused.Count(IsBlue) == 0);
        CHECK(refused.Count(IsRed) > 100);
        // The stroke of the sign crosses the middle of the front card.
        constexpr int kFrontMiddle = 2 * kDragStackStep + kDragCard / 2;
        CHECK(IsRed(refused.At(kFrontMiddle, kFrontMiddle)));

        cards.Update({330, 215}, true);
        CHECK(Shown(cards).pixels == allowed.pixels);
    });
    CHECK(ran);
}

// The place of a thumbnail that is not there yet, at every size and scale: a quiet square where
// the thumbnail goes, with the sign in its middle and nothing around it.
TEST(PlaceholderFillsThePlaceOfTheThumbnailAndHasTheSignInItsMiddle) {
    constexpr BYTE kFill = 40;
    constexpr BYTE kSign = 160;
    for (const int dpi : {96, 120, 144, 192}) {
        for (int index = 0; index < static_cast<int>(core::kManagerThumbSizes.size()); ++index) {
            const std::wstring what =
                std::to_wstring(dpi) + L" dpi, size " + std::to_wstring(index);
            const core::ManagerTiles tiles = core::ComputeManagerTiles(index, dpi, 16);
            const win::UniqueBitmap cell =
                ui::ComposePlaceholderCell(tiles, 4 * dpi / 96, {RGB(255, 255, 255), kFill, kSign});
            DIBSECTION section{};
            CHECK_FOR(GetObjectW(cell.get(), sizeof(section), &section) != 0, what);
            CHECK_FOR(section.dsBm.bmWidth == tiles.cellSize, what);
            CHECK_FOR(section.dsBm.bmHeight == tiles.cellHeight, what);
            const auto* bits = static_cast<const std::uint32_t*>(section.dsBm.bmBits);
            if (!bits) {
                continue;
            }
            const core::PixelRect& sign = tiles.sign;
            const int edge = tiles.padding + tiles.thumbSide;
            int around = 0;
            int unevenFill = 0;
            int strong = 0;
            for (int y = 0; y < tiles.cellHeight; ++y) {
                for (int x = 0; x < tiles.cellSize; ++x) {
                    const int alpha = Channel(bits[y * tiles.cellSize + x], 3);
                    const bool inPlace =
                        x >= tiles.padding && x < edge && y >= tiles.padding && y < edge;
                    const bool inSign = x >= sign.x && x < sign.x + sign.width && y >= sign.y &&
                                        y < sign.y + sign.height;
                    if (!inPlace) {
                        around += alpha != 0;
                    } else if (inSign) {
                        strong += alpha >= kSign;
                    } else if (y >= sign.y && y < sign.y + sign.height) {
                        unevenFill += alpha != kFill;  // beside the sign, far from the corners
                    }
                }
            }
            CHECK_FOR(around == 0, what);
            CHECK_FOR(unevenFill == 0, what);
            // The sign is there, and it is a drawing, not a block.
            const int area = sign.width * sign.height;
            CHECK_FOR(strong > area / 5 && strong < area * 4 / 5, what);
        }
    }
}

// Before its thumbnail has been read, the card is blank.
TEST(PhotoDragCardIsBlankWithoutAThumbnail) {
    const bool ran = OnHiddenDesktop([] {
        const Thumbnails thumbnails;
        ui::PhotoDragWindow cards;
        CHECK(cards.Open(thumbnails.images.get(), -1, 1, 96));
        cards.Update({300, 200}, true);
        const Shown shown(cards);
        CHECK(shown.Count(IsBlue) == 0 && shown.Count(IsRed) == 0);
        CHECK(IsLight(shown.At(shown.side / 2, shown.side / 2)));
    });
    CHECK(ran);
}
