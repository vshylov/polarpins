// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <chrono>
#include <thread>

#include "app/paint_pace.hpp"
#include "test_framework.hpp"

using namespace polarpins;
using namespace std::chrono_literals;

namespace {

// The pace on a thread whose windows and whose time are those of the test: the bench says
// whether a window waits to be painted, and notes how often it was asked and how often it
// painted.
struct Bench {
    bool windowWaits = true;
    std::chrono::steady_clock::time_point time{};  // a clock that starts with nothing
    int asked = 0;
    int painted = 0;
    app::PaintPace pace{[this] {
                            ++asked;
                            painted += windowWaits;
                            return windowWaits;
                        },
                        [this] { return time; }};
};

}  // namespace

// A menu that is opened while the photos come is painted by the next part of that work.
TEST(PaintPacePaintsTheWindowsThatWaitBeforeAPartOfTheWork) {
    Bench bench;
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 1);
}

// A thumbnail of the Photo Manager leaves a tile to be painted, and is handled in less time than
// the painting takes. The parts of the work may come that quickly.
TEST(PaintPaceDoesNotPaintAgainForAWhile) {
    Bench bench;
    bench.pace.Paint();
    for (const auto later : {0ms, 1ms, 28ms}) {
        bench.time += later;
        bench.pace.Paint();
    }
    CHECK_EQ(bench.painted, 1);
    CHECK_EQ(bench.asked, 1);  // nor does it ask Windows what waits

    bench.time += 1ms;  // 30 ms after the painting
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 2);
    // From the last painting on, and not from the first.
    bench.time += 29ms;
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 2);
    bench.time += 1ms;
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 3);
    CHECK_EQ(app::kPaintingPause.count(), 30);
}

// Otherwise a menu that is opened a moment after a part of the work would stay empty for as
// long as the pause is, though nothing has been painted.
TEST(PaintPaceAsksAgainAtOnceWhileNoWindowWaits) {
    Bench bench;
    bench.windowWaits = false;
    bench.pace.Paint();
    bench.pace.Paint();
    CHECK_EQ(bench.asked, 2);
    CHECK_EQ(bench.painted, 0);

    bench.windowWaits = true;
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 1);
    bench.pace.Paint();
    CHECK_EQ(bench.painted, 1);
    CHECK_EQ(bench.asked, 3);
}

TEST(PaintPaceHasNothingToPaintForAThreadWithoutWindows) {
    // The windows of Windows and its clock, as the program has them, on a thread that has made
    // no window.
    std::thread([] {
        app::PaintPace pace;
        pace.Paint();
        CHECK(!win::PaintWindowsOfThread());
    }).join();
}
