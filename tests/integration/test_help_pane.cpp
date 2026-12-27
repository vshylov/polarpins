// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <map>
#include <mutex>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_contents.hpp"
#include "core/help_page.hpp"
#include "core/help_search.hpp"
#include "core/help_travel.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "ui/help_pane.hpp"
#include "win/content.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;
using test::PaintPending;

// The fonts of the page differ between the computers that run these tests, so none of them
// asks where a line breaks: a place of the page is asked of the view, and the pane has to be
// there.

namespace {

constexpr float kNear = 0.01f;  // of a logical pixel

std::string_view FileOfTheProgram(std::wstring_view name) {
    return win::FindContent(core::HelpFileName(name)).value_or(std::string_view{});
}

core::HelpPage PageOf(const wchar_t* name) {
    std::wstring text = test::BuiltInText(name);
    constexpr std::wstring_view kMark = L"%APPNAME%";
    for (size_t at = text.find(kMark); at != std::wstring::npos; at = text.find(kMark, at)) {
        text.replace(at, kMark.size(), L"Polar Pins");
    }
    core::HelpPage page = core::ReadHelpPage(text);
    // A picture that the program draws is whole logical pixels large at every scale of a
    // screen. The pictures of the tests are as large as the page says, so the page says sizes
    // that every scale from 125% on has whole pixels for.
    for (core::HelpBlock& block : page.blocks) {
        block.pictureWidth -= block.pictureWidth % 4;
        block.pictureHeight -= block.pictureHeight % 4;
    }
    return page;
}

// What a pane has told its window, in the order that it was told.
struct Told final : ui::HelpPaneHost {
    void OnHelpTopicShown(std::wstring_view anchor) override { topics.emplace_back(anchor); }
    void OnHelpWaysChanged() override { ++ways; }
    void OnHelpLinkOut(const std::wstring& target) override { out.push_back(target); }

    std::vector<std::wstring> topics;
    std::vector<std::wstring> out;
    int ways = 0;
};

// The pictures that the program draws for a page, each in one color and as large as the page
// says, in the pixels of a screen at the given scale. The pane is tested with these: the real
// ones take their time, and are as large as the windows of the day. The pane has them drawn on
// its own thread and on the one that makes pictures ahead, so everything here is asked under a
// lock.
class PlainScenes {
public:
    void Take(const core::HelpPage& page, float scale) {
        const std::scoped_lock lock(lock_);
        scale_ = scale;
        for (const core::HelpBlock& block : page.blocks) {
            if (block.kind == core::HelpBlockKind::Picture) {
                sizes_.insert_or_assign(std::wstring(core::HelpSceneOf(block.picture)),
                                        SIZE{block.pictureWidth, block.pictureHeight});
            }
        }
    }

    core::PixelBuffer operator()(std::wstring_view name) {
        SIZE size{};
        {
            const std::scoped_lock lock(lock_);
            const auto found = sizes_.find(name);
            if (found == sizes_.end()) {
                return {};
            }
            size = found->second;
            threads_.push_back(GetCurrentThreadId());
        }
        return test::SolidPicture(
            static_cast<int>(std::lround(static_cast<float>(size.cx) * scale_)),
            static_cast<int>(std::lround(static_cast<float>(size.cy) * scale_)), kPlainScene);
    }

    // Every picture comes out this much higher from now on, in logical pixels.
    void Grow(int higher) {
        const std::scoped_lock lock(lock_);
        for (SIZE& size : sizes_ | std::views::values) {
            size.cy += higher;
        }
    }

    // How many pictures were drawn, and how many of them on the thread that asks.
    int drawn() {
        const std::scoped_lock lock(lock_);
        return static_cast<int>(threads_.size());
    }
    int drawnHere() {
        const std::scoped_lock lock(lock_);
        return static_cast<int>(std::ranges::count(threads_, GetCurrentThreadId()));
    }

    static constexpr std::uint32_t kPlainScene = 0xFFF0C814;

private:
    std::mutex lock_;
    std::map<std::wstring, SIZE, std::less<>> sizes_;  // in logical pixels
    std::vector<DWORD> threads_;                       // of each picture that was drawn
    float scale_ = 1;
};

// A pane with a page of the program, in a window of the test. The sizes are in pixels.
class Shown {
public:
    explicit Shown(const wchar_t* page = core::kHelpPageName, const wchar_t* startAt = nullptr,
                   int width = 900, int height = 800)
        : frame_(CreateWindowExW(0, L"STATIC", L"", WS_POPUP | WS_VISIBLE, 0, 0, width, height,
                                 nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)) {
        REQUIRE(frame_ != nullptr && pane.Create(frame_));
        scenes.Take(PageOf(page), static_cast<float>(GetDpiForWindow(frame_)) / 96.0f);
        pane.SetPage(PageOf(page));
        if (startAt) {
            pane.StartAt(startAt);  // before the pane has a width, as the help window does
        }
        Resize(width, height);
        REQUIRE(pane.view() != nullptr && pane.view()->ok());
    }
    ~Shown() {
        pane.Destroy();
        DestroyWindow(frame_);
    }
    Shown(const Shown&) = delete;
    Shown& operator=(const Shown&) = delete;

    void Resize(int width, int height) {
        MoveWindow(pane.hwnd(), 0, 0, width, height, TRUE);
        PaintPending();
    }

    // The pane has the pictures drawn that are no farther away than two of its heights. As many
    // pixels as at 100% are so few logical ones at a large scale that no picture is that near.
    void TakeALogicalSize() {
        const int dpi = static_cast<int>(GetDpiForWindow(pane.hwnd()));
        Resize(MulDiv(900, dpi, 96), MulDiv(800, dpi, 96));
    }

    float Scale() const { return static_cast<float>(GetDpiForWindow(pane.hwnd())) / 96.0f; }

    // Where the pane begins when it opens a topic: where the view has it, or as far down as
    // the page goes.
    float TopFor(std::wstring_view topic) const {
        return std::clamp(pane.view()->TopOf(topic).value_or(-1.0f), 0.0f, pane.LastTop());
    }

    // Lets the pane scroll to where it is going.
    void Settle() {
        for (int waited = 0; waited < 3000; waited += 5) {
            PaintPending();
            if (std::abs(pane.top() - pane.wanted()) < kNear) {
                return;
            }
            Sleep(5);
        }
        CHECK_FOR(false, L"the pane is still scrolling");
    }

    // The middle of a box of the page as the mouse has it: in pixels of the pane.
    LPARAM PointIn(const core::RectF& box) const {
        const float scale = Scale();
        return MAKELPARAM(static_cast<int>((box.x + box.width / 2) * scale),
                          static_cast<int>((box.y + box.height / 2 - pane.top()) * scale));
    }

    // Whether a box of the page is in the pane as a whole.
    bool Sees(const core::RectF& box) const {
        return box.y >= pane.top() && box.bottom() <= pane.top() + pane.ViewHeight();
    }

    void Press(WPARAM key, bool withShift = false) {
        BYTE keys[256]{};
        if (withShift) {
            keys[VK_SHIFT] = 0x80;
        }
        SetKeyboardState(keys);
        SendMessageW(pane.hwnd(), WM_KEYDOWN, key, 0);
        keys[VK_SHIFT] = 0;
        SetKeyboardState(keys);
    }

    void MoveTo(LPARAM point) { SendMessageW(pane.hwnd(), WM_MOUSEMOVE, 0, point); }

    void Click(LPARAM point) {
        SendMessageW(pane.hwnd(), WM_LBUTTONDOWN, MK_LBUTTON, point);
        SendMessageW(pane.hwnd(), WM_LBUTTONUP, 0, point);
    }

    // The first line of a link of the page.
    core::RectF BoxOf(core::HelpLinkPlace link) const {
        const std::vector<core::RectF> lines =
            pane.view()->BoxesOf(link.block, pane.view()->Link(link)->range);
        REQUIRE(!lines.empty());
        return lines.front();
    }

    // The color of a pixel of the pane as it paints itself.
    COLORREF ColorAt(int x, int y) {
        RECT client{};
        GetClientRect(pane.hwnd(), &client);
        const test::Canvas canvas(client.right, client.bottom);
        SendMessageW(pane.hwnd(), WM_PRINTCLIENT, reinterpret_cast<WPARAM>(canvas.dc()),
                     PRF_CLIENT);
        return canvas.At(x, y);
    }

    Told told;
    PlainScenes scenes;
    ui::HelpPane pane{told, FileOfTheProgram,
                      [this](std::wstring_view name) { return scenes(name); }};

private:
    HWND frame_;
};

// The links of a page in its order, and the first of them that leads into the page or out.
std::vector<core::HelpLinkPlace> LinksOf(const core::HelpPage& page) {
    std::vector<core::HelpLinkPlace> links;
    for (size_t block = 0; block < page.blocks.size(); ++block) {
        for (size_t link = 0; link < page.blocks[block].links.size(); ++link) {
            links.push_back({block, link});
        }
    }
    return links;
}

core::HelpLinkPlace FirstLink(const core::HelpPage& page, bool intoThePage) {
    for (const core::HelpLinkPlace& link : LinksOf(page)) {
        if (page.blocks[link.block].links[link.link].target.starts_with(L'#') == intoThePage) {
            return link;
        }
    }
    REQUIRE(false);
    return {};
}

// How far a notch of the wheel takes the page on this computer, in logical pixels.
float NotchOf(const Shown& shown) {
    UINT lines = 3;
    SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
    return lines == WHEEL_PAGESCROLL ? shown.pane.ViewHeight() * 0.875f
                                     : 100.0f * static_cast<float>(lines) / 3;
}

// The block that the pane begins in, and how much of it is above the pane.
core::HelpPlace PlaceOf(const Shown& shown) {
    const render::HelpPageView& view = *shown.pane.view();
    std::vector<core::HelpSpan> blocks;
    for (size_t i = 0; i < view.page().blocks.size(); ++i) {
        blocks.push_back({view.BoxOf(i).y, view.BoxOf(i).height});
    }
    return core::HelpPlaceAt(blocks, shown.pane.top());
}

}  // namespace

TEST(HelpPaneOpensAtItsTopicAndKeepsTheWayBack) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown(core::kHelpPageName, core::kHelpCropBoard);
        ui::HelpPane& pane = shown.pane;
        CHECK(pane.topic() == core::kHelpCropBoard);
        CHECK(pane.top() > 100);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);
        // The topic that a window opens with is no stop of a way.
        CHECK(!pane.CanGoBack() && !pane.CanGoForward());
        pane.GoBack();
        pane.GoForward();
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);

        const int told = shown.told.ways;
        pane.OpenTopic(core::kHelpPhotoManager);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpPhotoManager), kNear);
        CHECK(pane.CanGoBack() && !pane.CanGoForward());
        CHECK(shown.told.ways > told);
        // Its window chose the topic, so it is not told of it.
        CHECK(shown.told.topics.empty());

        // The same topic again is no new stop, and a topic that the page has not is nothing.
        pane.OpenTopic(core::kHelpPhotoManager);
        pane.OpenTopic(L"no-such-topic");
        CHECK(pane.topic() == core::kHelpPhotoManager);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpPhotoManager), kNear);

        pane.GoBack();
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);
        CHECK(!pane.CanGoBack() && pane.CanGoForward());
        CHECK(shown.told.topics == std::vector<std::wstring>{core::kHelpCropBoard});
        pane.GoForward();
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpPhotoManager), kNear);
        CHECK(shown.told.topics.back() == core::kHelpPhotoManager);
        CHECK(pane.CanGoBack() && !pane.CanGoForward());
    });
    CHECK(ran);
}

// The reader comes back to where they left a topic, not to where the topic begins.
TEST(HelpPaneComesBackToThePlaceThatWasLeft) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown(core::kHelpPageName, core::kHelpCropBoard);
        ui::HelpPane& pane = shown.pane;
        shown.Press(VK_DOWN);
        shown.Press(VK_DOWN);
        shown.Settle();
        const float left = pane.top();
        CHECK_NEAR(left, shown.TopFor(core::kHelpCropBoard) + 80, kNear);
        pane.OpenTopic(core::kHelpHome);
        CHECK_NEAR(pane.top(), 0.0f, kNear);
        pane.GoBack();
        CHECK_NEAR(pane.top(), left, 0.05f);
        CHECK(pane.topic() == core::kHelpCropBoard);
    });
    CHECK(ran);
}

TEST(HelpPaneScrollsWithTheKeysTheWheelAndItsBar) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const HWND window = pane.hwnd();
        const float page = pane.ViewHeight() * 0.875f;
        const float last = pane.LastTop();
        REQUIRE(last > 10 * pane.ViewHeight());
        CHECK_NEAR(pane.top(), 0.0f, kNear);

        // The page moves there in steps, and the place that it is going to is known at once.
        shown.Press(VK_DOWN);
        CHECK_NEAR(pane.wanted(), 40.0f, kNear);
        CHECK(pane.top() < pane.wanted());
        shown.Settle();
        CHECK_NEAR(pane.top(), 40.0f, kNear);
        shown.Press(VK_UP);
        shown.Press(VK_UP);  // not above the beginning
        shown.Settle();
        CHECK_NEAR(pane.top(), 0.0f, kNear);

        shown.Press(VK_NEXT);
        shown.Press(VK_SPACE);
        shown.Settle();
        CHECK_NEAR(pane.top(), 2 * page, 0.05f);
        shown.Press(VK_PRIOR);
        shown.Press(VK_SPACE, true);
        shown.Settle();
        CHECK_NEAR(pane.top(), 0.0f, 0.05f);
        shown.Press(VK_END);
        CHECK_NEAR(pane.top(), last, kNear);
        shown.Press(VK_DOWN);  // not below the end
        CHECK_NEAR(pane.wanted(), last, kNear);
        shown.Press(VK_HOME);
        CHECK_NEAR(pane.top(), 0.0f, kNear);
        // A key that is not for the page changes nothing.
        shown.Press('A');
        CHECK_NEAR(pane.wanted(), 0.0f, kNear);

        // Down is a turn towards the user, which Windows counts below zero.
        const float notch = NotchOf(shown);
        SendMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(0, -2 * WHEEL_DELTA), 0);
        CHECK_NEAR(pane.wanted(), 2 * notch, 0.05f);
        SendMessageW(window, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA / 2), 0);  // a fine wheel
        shown.Settle();
        CHECK_NEAR(pane.top(), 1.5f * notch, 0.05f);

        SendMessageW(window, WM_VSCROLL, SB_TOP, 0);
        SendMessageW(window, WM_VSCROLL, SB_LINEDOWN, 0);
        SendMessageW(window, WM_VSCROLL, SB_PAGEDOWN, 0);
        shown.Settle();
        CHECK_NEAR(pane.top(), 40 + page, 0.05f);
        SendMessageW(window, WM_VSCROLL, SB_LINEUP, 0);
        SendMessageW(window, WM_VSCROLL, SB_PAGEUP, 0);
        shown.Settle();
        CHECK_NEAR(pane.top(), 0.0f, 0.05f);
        SendMessageW(window, WM_VSCROLL, SB_BOTTOM, 0);
        CHECK_NEAR(pane.top(), last, kNear);

        // The bar shows the whole page in the pixels of the screen, and where the pane is.
        RECT client{};
        GetClientRect(window, &client);
        SCROLLINFO info{sizeof(info), SIF_ALL};
        REQUIRE(GetScrollInfo(window, SB_VERT, &info) != FALSE);
        const float scale = shown.Scale();
        CHECK_EQ(info.nMin, 0);
        CHECK_EQ(info.nMax, static_cast<int>(std::lround(pane.view()->height() * scale)) - 1);
        CHECK_EQ(info.nPage, static_cast<UINT>(client.bottom));
        CHECK_EQ(info.nPos, static_cast<int>(std::lround(last * scale)));
        // Its box is where it is while nobody drags it, and the page stays with it.
        SendMessageW(window, WM_VSCROLL, SB_THUMBTRACK, 0);
        CHECK_NEAR(pane.top(), static_cast<float>(info.nTrackPos) / scale, 1.0f);
    });
    CHECK(ran);
}

// A page that is scrolled fast stood still for every picture that it had not shown before.
// Once the page rests, the pane gets those ready that are near, and asks no more when they are.
TEST(HelpPaneReadiesThePicturesNearItWhileThePageRests) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        shown.TakeALogicalSize();
        ui::HelpPane& pane = shown.pane;
        const render::HelpPageView& view = *pane.view();
        // The pictures that are no farther from the pane than the view looks ahead.
        const auto nearby = [&] {
            const float reach = render::kHelpReadyReach * pane.ViewHeight();
            size_t count = 0;
            for (size_t i = 0; i < view.page().blocks.size(); ++i) {
                if (view.page().blocks[i].kind != core::HelpBlockKind::Picture) {
                    continue;
                }
                const core::RectF box = view.BoxOf(i);
                count += box.bottom() >= pane.top() - reach &&
                                 box.y <= pane.top() + pane.ViewHeight() + reach
                             ? 1
                             : 0;
            }
            return count;
        };
        // A slow computer takes its time for some pictures.
        const auto rests = [&](size_t pictures) {
            const ULONGLONG end = GetTickCount64() + 20000;
            while (view.picturesHeld() < pictures && GetTickCount64() < end) {
                PaintPending();
                MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
            }
            // Longer than the pane waits between two pictures: it gets no more than these.
            const ULONGLONG more = GetTickCount64() + 300;
            while (GetTickCount64() < more) {
                PaintPending();
                Sleep(10);
            }
            return view.picturesHeld();
        };

        // Drawn once, at its beginning, the page has decoded what it shows there.
        const size_t atFirst = nearby();
        REQUIRE(view.picturesHeld() < atFirst);
        CHECK_EQ(rests(atFirst), atFirst);
        // The pane has stopped asking: its timer is gone once the view has nothing left.
        CHECK(KillTimer(pane.hwnd(), 2) == FALSE);

        // Farther down the page it goes on with the pictures there.
        SendMessageW(pane.hwnd(), WM_VSCROLL, SB_BOTTOM, 0);
        shown.Settle();
        const size_t atTheEnd = nearby();
        REQUIRE(atTheEnd >= 1);
        CHECK_EQ(rests(atFirst + atTheEnd), atFirst + atTheEnd);
    });
    CHECK(ran);
}

// A reader who turns the wheel on and on gives the page no rest. The program takes tens of
// milliseconds to draw a picture, and the page stood still that long whenever it came to one:
// the owner saw that. The pictures near where the page is going are drawn on another thread
// now, while the page goes on, and it finds them there.
TEST(HelpPaneScrollsOnWithoutARestAndFindsItsPicturesDrawnAhead) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        shown.TakeALogicalSize();
        ui::HelpPane& pane = shown.pane;
        const render::HelpPageView& view = *pane.view();
        const auto pictures = static_cast<int>(std::ranges::count(
            view.page().blocks, core::HelpBlockKind::Picture, &core::HelpBlock::kind));
        REQUIRE(pictures > 5);

        // The other thread is as fast as it is, and the reader is not faster here: the page
        // moves on when the pictures near it are made. It never rests meanwhile, which takes
        // its messages: the test steps it and has it paint itself.
        const auto made = [&] {
            const ULONGLONG end = GetTickCount64() + 20000;
            for (;;) {
                const render::HelpPageView::Lacking lacking = view.LackingNear(pane.wanted());
                if (lacking.made == lacking.all) {
                    return true;
                }
                if (GetTickCount64() > end) {
                    return false;
                }
                Sleep(2);
            }
        };
        REQUIRE(made());
        const int atFirst = shown.scenes.drawnHere();
        const float last = pane.LastTop();
        int steps = 0;
        while (pane.wanted() < last - kNear) {
            SendMessageW(pane.hwnd(), WM_VSCROLL, SB_PAGEDOWN, 0);
            while (std::abs(pane.top() - pane.wanted()) >= kNear) {
                REQUIRE(++steps < 20000);
                SendMessageW(pane.hwnd(), WM_TIMER, 1, 0);  // a step of its scrolling
                UpdateWindow(pane.hwnd());
            }
            REQUIRE(made());
        }
        CHECK_NEAR(pane.top(), last, kNear);
        // The page has shown every picture, and has drawn none of them itself on the way.
        CHECK_EQ(static_cast<int>(view.picturesHeld()), pictures);
        CHECK_EQ(shown.scenes.drawnHere(), atFirst);
        CHECK(shown.scenes.drawn() >= pictures);
    });
    CHECK(ran);
}

// A picture that the program draws may come out larger than the page said, as in a language
// with longer words. The pane lays the page out again when it has such a picture drawn, also
// one above what it shows, and the reader stays at the topic.
TEST(HelpPaneGivesAPictureOfTheProgramItsOwnSizeAndStaysWhereItIs) {
    const bool ran = OnHiddenDesktop([] {
        const core::HelpPage page = PageOf(core::kHelpPageName);
        // The topic after the third picture: what is above it gets higher.
        size_t pictures = 0;
        const auto topic = std::ranges::find_if(page.blocks, [&](const core::HelpBlock& block) {
            pictures += block.kind == core::HelpBlockKind::Picture ? 1 : 0;
            return pictures >= 3 && !block.anchor.empty();
        });
        REQUIRE(topic != page.blocks.end());
        Shown shown(core::kHelpPageName, topic->anchor.c_str());
        ui::HelpPane& pane = shown.pane;
        const render::HelpPageView& view = *pane.view();
        shown.TakeALogicalSize();
        CHECK_NEAR(pane.top(), shown.TopFor(topic->anchor), kNear);
        const float before = view.height();
        const float topBefore = pane.top();

        // Every picture comes out 30 pixels higher from now on.
        shown.scenes.Grow(30);
        pane.ForgetScenes();
        // As the page rests, the pane has the pictures near it drawn again, those above the
        // topic as well: the page grows above the pane, and the pane stays at its topic.
        const ULONGLONG end = GetTickCount64() + 20000;
        ULONGLONG quiet = GetTickCount64();
        int drawn = shown.scenes.drawn();
        while (GetTickCount64() < end && GetTickCount64() - quiet < 400) {
            PaintPending();
            Sleep(10);
            if (shown.scenes.drawn() != drawn) {
                drawn = shown.scenes.drawn();
                quiet = GetTickCount64();
            }
        }
        CHECK(view.height() >= before + 30 - kNear);
        CHECK(!view.NeedsLayout());
        CHECK(pane.top() >= topBefore + 30 - kNear);
        CHECK_NEAR(pane.top(), shown.TopFor(topic->anchor), kNear);
    });
    CHECK(ran);
}

// What the pane shows of a picture is what the program has drawn for it, pixel for pixel.
TEST(HelpPaneShowsThePicturesThatTheProgramDrawsForItsPage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const render::HelpPageView& view = *pane.view();
        const core::HelpPage& page = view.page();
        const auto figure = static_cast<size_t>(
            std::ranges::find(page.blocks, core::HelpBlockKind::Picture, &core::HelpBlock::kind) -
            page.blocks.begin());
        REQUIRE(figure < page.blocks.size());
        const core::RectF box = view.PictureBoxOf(figure);
        pane.ShowBlock(figure);
        shown.Settle();
        REQUIRE(shown.Sees(box));
        const float scale = shown.Scale();
        const COLORREF plain = RGB(0xF0, 0xC8, 0x14);
        const auto at = [&](float x, float y) {
            return shown.ColorAt(static_cast<int>(x * scale),
                                 static_cast<int>((y - pane.top()) * scale));
        };
        CHECK(test::Apart(at(box.x + box.width / 2, box.y + box.height / 2), plain) <= 2);
        CHECK(test::Apart(at(box.x + 2, box.y + 2), plain) <= 2);
        CHECK(test::Apart(at(box.right() - 3, box.bottom() - 3), plain) <= 2);
        const int drawn = shown.scenes.drawn();
        CHECK(drawn >= 1);

        // Other colors of the program are other pictures.
        pane.SetDark(true);
        PaintPending();
        CHECK(shown.scenes.drawn() > drawn);
    });
    CHECK(ran);
}

// The program speaks another language now, or has other icons: the help window gives the pane
// what draws the pictures as they are then, and the page shows those, the ones that it is
// near as well as the one in view.
TEST(HelpPaneShowsThePicturesOfTheScenesThatItIsGiven) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        shown.TakeALogicalSize();
        ui::HelpPane& pane = shown.pane;
        const render::HelpPageView& view = *pane.view();
        const core::HelpPage& page = view.page();
        const auto figure = static_cast<size_t>(
            std::ranges::find(page.blocks, core::HelpBlockKind::Picture, &core::HelpBlock::kind) -
            page.blocks.begin());
        REQUIRE(figure < page.blocks.size());
        pane.ShowBlock(figure);
        shown.Settle();
        const core::RectF box = view.PictureBoxOf(figure);
        REQUIRE(shown.Sees(box));
        const float scale = shown.Scale();
        const auto inTheMiddle = [&] {
            return shown.ColorAt(static_cast<int>((box.x + box.width / 2) * scale),
                                 static_cast<int>((box.y + box.height / 2 - pane.top()) * scale));
        };
        CHECK(test::Apart(inTheMiddle(), RGB(0xF0, 0xC8, 0x14)) <= 2);

        // Blue ones of the same sizes. Both threads of the pane ask for them.
        constexpr COLORREF kBlue = RGB(0x1E, 0x3C, 0xC8);
        std::atomic<int> drawn = 0;
        pane.SetScenes([&drawn, &scenes = shown.scenes](std::wstring_view name) {
            core::PixelBuffer picture = scenes(name);
            std::ranges::fill(picture.pixels, 0xFF1E3CC8);
            ++drawn;
            return picture;
        });
        PaintPending();
        CHECK(test::Apart(inTheMiddle(), kBlue) <= 2);
        // The pictures near the pane are drawn again as well, by the same scenes.
        const size_t nearby = view.picturesHeld() + view.LackingNear(pane.top()).all;
        const ULONGLONG end = GetTickCount64() + 20000;
        while (view.LackingNear(pane.top()).all > 0 && GetTickCount64() < end) {
            PaintPending();
            Sleep(10);
        }
        CHECK(view.LackingNear(pane.top()).all == 0);
        CHECK(drawn.load() >= 1);
        CHECK(view.picturesHeld() >= 1 && view.picturesHeld() <= nearby);
    });
    CHECK(ran);
}

TEST(HelpPaneFollowsALinkThatIsClicked) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const core::HelpLinkPlace link = FirstLink(page, true);
        const std::wstring anchor = page.blocks[link.block].links[link.link].target.substr(1);
        // The keyboard brings the first link into the pane.
        while (pane.focusedLink() != link) {
            shown.Press(VK_TAB);
            REQUIRE(pane.focusedLink().has_value());
        }
        shown.Settle();
        const core::RectF box = shown.BoxOf(link);
        REQUIRE(shown.Sees(box));

        // The pointer is a hand over a link, and an arrow beside it.
        const LPARAM cursor = MAKELPARAM(HTCLIENT, WM_MOUSEMOVE);
        const WPARAM self = reinterpret_cast<WPARAM>(pane.hwnd());
        CHECK(!pane.pointedLink().has_value());
        shown.MoveTo(shown.PointIn(box));
        CHECK(pane.pointedLink() == link);
        CHECK(SendMessageW(pane.hwnd(), WM_SETCURSOR, self, cursor) != FALSE);
        const LPARAM beside = MAKELPARAM(2, 2);  // in the margin of the page
        shown.MoveTo(beside);
        CHECK(!pane.pointedLink().has_value());
        CHECK(SendMessageW(pane.hwnd(), WM_SETCURSOR, self, cursor) == FALSE);
        shown.MoveTo(shown.PointIn(box));
        SendMessageW(pane.hwnd(), WM_MOUSELEAVE, 0, 0);
        CHECK(!pane.pointedLink().has_value());

        // A finger is no pointer over the link, and neither is the pointer of Windows that
        // rests where the finger left the screen, until a mouse moves.
        {
            const test::AsAFinger finger;
            shown.MoveTo(shown.PointIn(box));
            CHECK(!pane.pointedLink().has_value());
        }
        shown.MoveTo(shown.PointIn(box));
        CHECK(!pane.pointedLink().has_value());
        shown.MoveTo(shown.PointIn(box) + 1);
        CHECK(pane.pointedLink() == link);
        SendMessageW(pane.hwnd(), WM_MOUSELEAVE, 0, 0);

        // A button that goes down beside the link and up on it has clicked nothing.
        const float before = pane.top();
        SendMessageW(pane.hwnd(), WM_LBUTTONDOWN, MK_LBUTTON, beside);
        SendMessageW(pane.hwnd(), WM_LBUTTONUP, 0, shown.PointIn(box));
        CHECK_NEAR(pane.top(), before, kNear);
        CHECK(shown.told.topics.empty());
        // A click takes the keyboard off its link.
        CHECK(!pane.focusedLink().has_value());

        shown.Click(shown.PointIn(box));
        CHECK(pane.topic() == anchor);
        CHECK_NEAR(pane.top(), shown.TopFor(anchor), kNear);
        CHECK(shown.told.topics == std::vector<std::wstring>{anchor});
        CHECK(shown.told.out.empty());
        CHECK(pane.CanGoBack());
        pane.GoBack();
        CHECK_NEAR(pane.top(), before, 0.05f);
    });
    CHECK(ran);
}

TEST(HelpPaneGoesThroughItsLinksWithTheKeyboard) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const std::vector<core::HelpLinkPlace> links = LinksOf(page);
        REQUIRE(links.size() > 10);
        for (size_t i = 0; i < 4; ++i) {
            shown.Press(VK_TAB);
            CHECK(pane.focusedLink() == links[i]);
            // Each one comes into the pane.
            shown.Settle();
            CHECK(shown.Sees(shown.BoxOf(links[i])));
        }
        shown.Press(VK_TAB, true);
        CHECK(pane.focusedLink() == links[2]);

        // From no link the keyboard goes to the first one where the page is, and backward to
        // the one before it.
        const core::HelpLinkPlace later = links[links.size() / 2];
        const core::RectF box = shown.BoxOf(later);
        shown.Click(MAKELPARAM(2, 2));  // beside every link
        CHECK(!pane.focusedLink().has_value());
        SendMessageW(pane.hwnd(), WM_VSCROLL, SB_TOP, 0);
        while (pane.top() + pane.ViewHeight() < box.y) {
            shown.Press(VK_NEXT);
            shown.Settle();
        }
        const size_t at = PlaceOf(shown).block;
        shown.Press(VK_TAB);
        REQUIRE(pane.focusedLink().has_value());
        const core::HelpLinkPlace found = *pane.focusedLink();
        CHECK(found.block >= at);
        const auto place = std::ranges::find(links, found);
        REQUIRE(place != links.end() && place != links.begin());
        CHECK((place - 1)->block < at);
        shown.Settle();
        CHECK(shown.Sees(shown.BoxOf(found)));

        // Enter follows the link that the keyboard is on.
        const core::HelpLink& link = *pane.view()->Link(found);
        shown.told.topics.clear();
        shown.told.out.clear();
        shown.Press(VK_RETURN);
        if (link.target.starts_with(L'#')) {
            CHECK(shown.told.topics == std::vector<std::wstring>{link.target.substr(1)});
        } else {
            CHECK(shown.told.out == std::vector<std::wstring>{link.target});
        }
    });
    CHECK(ran);
}

TEST(HelpPaneGivesALinkToTheWebToItsWindow) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const core::HelpLinkPlace link = FirstLink(page, false);
        const std::wstring target = page.blocks[link.block].links[link.link].target;
        for (size_t presses = 0; pane.focusedLink() != link; ++presses) {
            REQUIRE(presses < 100);
            shown.Press(VK_TAB);
        }
        shown.Settle();
        const float top = pane.top();
        shown.Click(shown.PointIn(shown.BoxOf(link)));
        CHECK(shown.told.out == std::vector<std::wstring>{target});
        // The page stays where it is, and this is no stop of its way.
        CHECK_NEAR(pane.top(), top, kNear);
        CHECK(!pane.CanGoBack());
        CHECK(shown.told.topics.empty());
    });
    CHECK(ran);
}

TEST(HelpPaneMarksWhatASearchFindsInEitherCase) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const size_t found = pane.Search(L"Photo Manager");
        CHECK(found > 5);
        CHECK(pane.marks() == found);
        CHECK(pane.Search(L"PHOTO MANAGER") == found);
        CHECK(pane.Search(L"photo manager") == found);
        CHECK(!pane.currentMark().has_value());
        CHECK_NEAR(pane.top(), 0.0f, kNear);  // marking alone moves nothing

        // Each mark comes to the middle of the pane, where the page can go that far.
        float before = -1;
        for (size_t i = 0; i < found; ++i) {
            pane.FindNext(false);
            CHECK(pane.currentMark() == i);
            CHECK(pane.top() >= before);  // in the order of the page
            before = pane.top();
        }
        CHECK(before > pane.ViewHeight());
        pane.FindNext(false);  // and around
        CHECK(pane.currentMark() == size_t{0});
        pane.FindNext(true);
        CHECK(pane.currentMark() == found - 1);

        // No words, no marks.
        CHECK(pane.Search(L"  ") == 0);
        CHECK(pane.marks() == 0 && !pane.currentMark().has_value());
        pane.FindNext(false);
        CHECK(!pane.currentMark().has_value());
        CHECK(pane.Search(L"no such words in the help") == 0);
    });
    CHECK(ran);
}

// The mark that the search goes to comes to the middle of the pane.
TEST(HelpPanePutsTheMarkOfASearchInTheMiddle) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        // The same search by the letters of the page, which are all of one alphabet here.
        std::vector<std::wstring> texts;
        for (const core::HelpBlock& block : pane.view()->page().blocks) {
            std::wstring text = block.text;
            std::ranges::transform(text, text.begin(), [](wchar_t letter) {
                return static_cast<wchar_t>(std::towlower(letter));
            });
            texts.push_back(std::move(text));
        }
        const std::vector<core::HelpMark> marks = core::FindHelpWords(texts, L"photo");
        REQUIRE(marks.size() > 20);
        CHECK(pane.Search(L"Photo") == marks.size());
        const size_t middle = marks.size() / 2;
        for (size_t i = 0; i <= middle; ++i) {
            pane.FindNext(false);
        }
        CHECK(pane.currentMark() == middle);
        const std::vector<core::RectF> lines =
            pane.view()->BoxesOf(marks[middle].block, marks[middle].range);
        REQUIRE(!lines.empty());
        CHECK_NEAR(pane.top() + pane.ViewHeight() / 2,
                   (lines.front().y + lines.back().bottom()) / 2, kNear);
    });
    CHECK(ran);
}

TEST(HelpPaneFindsWordsOfOtherAlphabetsInEitherCase) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown(L"help_ru.htm");
        // "Photographs" in Russian, in capital letters and in small ones.
        const std::wstring capitals = {0x0424, 0x041E, 0x0422, 0x041E, 0x0413,
                                       0x0420, 0x0410, 0x0424, 0x0418};
        const std::wstring lowercase = {0x0444, 0x043E, 0x0442, 0x043E, 0x0433,
                                        0x0440, 0x0430, 0x0444, 0x0438};
        const size_t found = shown.pane.Search(lowercase);
        CHECK(found > 20);
        CHECK(shown.pane.Search(capitals) == found);
    });
    CHECK(ran);
}

TEST(HelpPaneStaysAtItsTopicWhenItGetsNarrower) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown(core::kHelpPageName, core::kHelpCropBoard);
        ui::HelpPane& pane = shown.pane;
        const float wide = pane.top();
        shown.Resize(450, 800);
        // The page is longer in a narrow pane, and the topic lower down.
        CHECK(pane.top() > wide + 100);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);
        // Only higher, the pane is laid out as it was.
        shown.Resize(450, 600);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);
        shown.Resize(900, 800);
        CHECK_NEAR(pane.top(), wide, kNear);
    });
    CHECK(ran);
}

TEST(HelpPaneStaysAtItsPlaceWhenItGetsNarrowerOrAnotherLanguage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown(core::kHelpPageName, core::kHelpCropBoard);
        ui::HelpPane& pane = shown.pane;
        pane.OpenTopic(core::kHelpPhotoManager);
        // Away from where the topic begins, to a place in the middle of some block.
        shown.Press(VK_NEXT);
        shown.Press(VK_DOWN);
        shown.Settle();
        const core::HelpPlace place = PlaceOf(shown);
        const float wide = pane.top();

        shown.Resize(450, 800);
        CHECK(pane.top() > wide + 100);
        CHECK(PlaceOf(shown).block == place.block);
        CHECK_NEAR(PlaceOf(shown).part, place.part, 0.01f);

        // The page of another language has the same blocks, of other heights.
        CHECK(pane.Search(L"photo") > 0);
        pane.SetPage(PageOf(L"help_de.htm"));
        CHECK(pane.view()->page().language == L"de");
        CHECK(PlaceOf(shown).block == place.block);
        CHECK_NEAR(PlaceOf(shown).part, place.part, 0.01f);
        // The way back is still there, and what the search had found in the other page is not.
        CHECK(pane.CanGoBack());
        CHECK(pane.marks() == 0);
        pane.GoBack();
        CHECK(pane.topic() == core::kHelpCropBoard);
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);

        // A page with other blocks is another page: it opens at the topic, with no way back.
        core::HelpPage shorter = PageOf(core::kHelpPageName);
        shorter.blocks.erase(shorter.blocks.begin() + 3);
        pane.SetPage(shorter);
        CHECK(!pane.CanGoBack() && !pane.CanGoForward());
        CHECK_NEAR(pane.top(), shown.TopFor(core::kHelpCropBoard), kNear);
    });
    CHECK(ran);
}

TEST(HelpPaneDrawsItsPageAndTheColorsOfAContrastTheme) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        // The name of the program stands on the night sky, which is dark.
        const COLORREF sky = shown.ColorAt(3, 3);
        CHECK(GetRValue(sky) < 60 && GetGValue(sky) < 80);
        // With a contrast theme there is no drawing behind a text: the ground of the theme.
        shown.pane.SetContrast(true);
        CHECK(test::Apart(shown.ColorAt(3, 3), GetSysColor(COLOR_WINDOW)) <= 2);
        shown.pane.SetContrast(false);
        CHECK(test::Apart(shown.ColorAt(3, 3), sky) <= 2);
    });
    CHECK(ran);
}

// In a dark window the sheet of the page is dark, and Windows draws the scroll bar of the pane
// in the theme of a dark window of Explorer. A contrast theme goes before the dark sheet.
TEST(HelpPaneHasADarkSheetAndADarkScrollBarInADarkWindow) {
    const bool ran = OnHiddenDesktop([] {
        // Narrower than a pane with the desktop beside its sheet: the sheet is the whole pane.
        Shown shown(core::kHelpPageName, core::kHelpAbout, 560, 400);
        const HWND pane = shown.pane.hwnd();
        const COLORREF white = RGB(255, 255, 255);
        const COLORREF sheet = RGB(28, 32, 49);
        // The sheet at its left edge, beside the text.
        const auto edgeOfSheet = [&shown] { return shown.ColorAt(3, 200); };
        const auto lightOf = [](COLORREF color) {
            return GetRValue(color) + GetGValue(color) + GetBValue(color);
        };
        SCROLLBARINFO bar{sizeof(bar)};
        REQUIRE(GetScrollBarInfo(pane, OBJID_VSCROLL, &bar));
        RECT frame{};
        GetWindowRect(pane, &frame);
        // The track of the bar above its lower arrow, where the thumb is not: the page has only
        // just begun.
        const int arrow = bar.rcScrollBar.right - bar.rcScrollBar.left;
        const int x = (bar.rcScrollBar.left + bar.rcScrollBar.right) / 2 - frame.left;
        const int y = bar.rcScrollBar.bottom - frame.top - 3 * arrow / 2;
        const auto trackOfBar = [&] {
            const test::Canvas canvas(frame.right - frame.left, frame.bottom - frame.top);
            SendMessageW(pane, WM_PRINT, reinterpret_cast<WPARAM>(canvas.dc()),
                         PRF_NONCLIENT | PRF_CLIENT | PRF_ERASEBKGND);
            return canvas.At(x, y);
        };
        CHECK(edgeOfSheet() == white);
        CHECK(lightOf(trackOfBar()) > 3 * 200);

        shown.pane.SetDark(true);
        CHECK(edgeOfSheet() == sheet);
        CHECK(lightOf(trackOfBar()) < 3 * 80);
        shown.pane.SetContrast(true);
        CHECK(test::Apart(edgeOfSheet(), GetSysColor(COLOR_WINDOW)) <= 2);
        shown.pane.SetContrast(false);
        CHECK(edgeOfSheet() == sheet);

        shown.pane.SetDark(false);
        CHECK(edgeOfSheet() == white);
        CHECK(lightOf(trackOfBar()) > 3 * 200);
    });
    CHECK(ran);
}

// A window that is not shown yet has its pane draw the page for the size that the pane is
// going to have, so that the first paint has nothing to read or to lay out.
TEST(HelpPaneDrawsItsPageAheadForTheSizeItIsGoingToHave) {
    const bool ran = OnHiddenDesktop([] {
        // In logical pixels, both panes are narrower than a pane with the desktop beside its
        // sheet, which has larger letters: the wider one has a wider text, and fewer lines.
        Shown shown(core::kHelpPageName, core::kHelpAbout, 560, 400);
        ui::HelpPane& pane = shown.pane;
        const auto pixels = [&shown](float logical) {
            return static_cast<int>(std::lround(logical * shown.Scale()));
        };
        shown.Resize(pixels(560), pixels(400));
        // The last topic of the page: a higher pane cannot begin as far down as a lower one.
        const std::wstring last(pane.view()->TopicAt(pane.view()->height()));
        pane.OpenTopic(last);
        PaintPending();
        RECT client{};
        GetClientRect(pane.hwnd(), &client);
        CHECK(pane.drawn().cx == client.right && pane.drawn().cy == client.bottom);
        const float narrow = pane.view()->height();

        // Wider and higher: the page is laid out for that width, and drawn as large.
        const int wider = client.right + pixels(180);
        const int higher = client.bottom + pixels(400);
        pane.DrawAhead(wider, higher);
        CHECK(pane.drawn().cx == wider && pane.drawn().cy == higher);
        CHECK(pane.view()->height() < narrow);
        const float wide = pane.view()->height();
        CHECK(pane.topic() == last);

        // The pane gets that size, and is where a pane of that size opens the topic.
        RECT window{};
        GetWindowRect(pane.hwnd(), &window);
        shown.Resize(window.right - window.left + pixels(180),
                     window.bottom - window.top + pixels(400));
        GetClientRect(pane.hwnd(), &client);
        CHECK(client.right == wider && client.bottom == higher);
        CHECK(pane.view()->height() == wide);
        CHECK_NEAR(pane.top(), shown.TopFor(last), kNear);
        CHECK(pane.drawn().cx == wider && pane.drawn().cy == higher);

        // No size, no drawing.
        pane.DrawAhead(0, 100);
        pane.DrawAhead(100, -1);
        CHECK(pane.drawn().cx == wider && pane.drawn().cy == higher);
        CHECK(pane.view()->height() == wide);
    });
    CHECK(ran);
}

TEST(HelpPaneWithoutAPageIsEmptyAndTakesEverything) {
    const bool ran = OnHiddenDesktop([] {
        Told told;
        ui::HelpPane pane(told, FileOfTheProgram);
        const HWND frame = CreateWindowExW(0, L"STATIC", L"", WS_POPUP | WS_VISIBLE, 0, 0, 300, 200,
                                           nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        REQUIRE(pane.Create(frame));
        MoveWindow(pane.hwnd(), 0, 0, 300, 200, TRUE);
        PaintPending();
        pane.OpenTopic(core::kHelpHome);
        pane.GoBack();
        pane.GoForward();
        pane.FindNext(false);
        pane.SetContrast(true);
        pane.ApplyScale();
        pane.DrawAhead(300, 200);
        CHECK(pane.drawn().cx == 0);
        CHECK(pane.Search(L"photo") == 0);
        SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_TAB, 0);
        SendMessageW(pane.hwnd(), WM_KEYDOWN, VK_NEXT, 0);
        SendMessageW(pane.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);
        SendMessageW(pane.hwnd(), WM_MOUSEMOVE, 0, MAKELPARAM(10, 10));
        SendMessageW(pane.hwnd(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
        SendMessageW(pane.hwnd(), WM_LBUTTONUP, 0, MAKELPARAM(10, 10));
        PaintPending();
        CHECK_NEAR(pane.top(), 0.0f, kNear);
        CHECK(pane.view() == nullptr && !pane.focusedLink().has_value());
        CHECK(told.topics.empty() && told.out.empty());
        pane.Destroy();
        DestroyWindow(frame);
    });
    CHECK(ran);
}
