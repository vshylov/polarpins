// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <chrono>
#include <utility>
#include <variant>
#include <vector>

#include "app/loader_results.hpp"
#include "test_framework.hpp"

using namespace polarpins;
using namespace std::chrono_literals;

namespace {

// Results that are told apart by the numbers of their photos.
std::vector<app::PhotoResult> ResultsFor(std::vector<core::PhotoId> ids) {
    std::vector<app::PhotoResult> results;
    for (const core::PhotoId id : ids) {
        app::PictureDecoded decoded;
        decoded.id = id;
        results.emplace_back(std::move(decoded));
    }
    return results;
}

using Rest = app::LoaderResults::Rest;

core::PhotoId IdOf(const app::PhotoResult& result) {
    return std::visit([](const auto& item) { return item.id; }, result);
}

// The results on a thread whose input and whose time are those of the test. Each result takes
// as long to handle as the test says, and the bench notes which ones were handled.
struct Bench {
    bool inputWaits = false;
    std::chrono::milliseconds each{0};
    std::chrono::steady_clock::time_point time{};
    int asked = 0;  // how often the results asked whether input waits
    std::vector<core::PhotoId> handled;
    app::LoaderResults results{[this] {
                                   ++asked;
                                   return inputWaits;
                               },
                               [this] { return time; }};

    Rest HandleSlice() {
        return results.HandleSlice([this](app::PhotoResult& result) {
            handled.push_back(IdOf(result));
            time += each;
        });
    }
};

}  // namespace

TEST(LoaderResultsAreHandledInTheOrderThatTheyCameIn) {
    Bench bench;
    bench.results.Add(ResultsFor({3, 1, 2}));
    bench.results.Add(ResultsFor({5, 4}));
    CHECK_EQ(bench.results.waiting().size(), size_t{5});

    CHECK(bench.HandleSlice() == Rest::None);
    CHECK((bench.handled == std::vector<core::PhotoId>{3, 1, 2, 5, 4}));
    CHECK(bench.results.waiting().empty());
    CHECK(!bench.results.deferred());

    CHECK(bench.HandleSlice() == Rest::None);  // nothing waits
    CHECK_EQ(bench.handled.size(), size_t{5});
}

// All the photos of a profile take seconds. The thread handles its messages in between, such as
// the one that tells the Photo Manager of the photos that have come.
TEST(LoaderResultsLetOtherMessagesGoFirstOnceTheirSliceIsOver) {
    Bench bench;
    bench.each = 20ms;
    bench.results.Add(ResultsFor({1, 2, 3, 4}));
    CHECK(bench.HandleSlice() == Rest::AfterMessages);
    CHECK_EQ(bench.handled.size(), size_t{2});
    // No timer is to be waited for: the next message of the loader goes on at once.
    CHECK(!bench.results.deferred());
    CHECK(bench.HandleSlice() == Rest::None);
    CHECK_EQ(bench.handled.size(), size_t{4});
}

// The thumbnail of a photo that is there does not wait behind all the photos that are to come.
TEST(LoaderResultsForPhotosThatAreThereGoBeforeNewPhotos) {
    const auto photo = [](core::PhotoId id) {
        app::PhotoLoaded loaded;
        loaded.id = id;
        return app::PhotoResult(std::move(loaded));
    };
    const auto change = [](core::PhotoId id) {
        app::PictureChanged changed;
        changed.id = id;
        return app::PhotoResult(std::move(changed));
    };
    Bench bench;
    std::vector<app::PhotoResult> first;
    first.push_back(photo(11));
    first.push_back(photo(12));
    bench.results.Add(std::move(first));
    std::vector<app::PhotoResult> second = ResultsFor({2});
    second.push_back(photo(13));
    second.push_back(change(1));
    bench.results.Add(std::move(second));
    bench.results.Add(ResultsFor({3}));
    CHECK(bench.HandleSlice() == Rest::None);
    // Either kind keeps its own order.
    CHECK((bench.handled == std::vector<core::PhotoId>{2, 1, 3, 11, 12, 13}));
}

TEST(LoaderResultsLetWaitingInputGoFirstOnceTheirSliceIsOver) {
    Bench bench;
    bench.inputWaits = true;
    bench.each = 12ms;
    bench.results.Add(ResultsFor({1, 2, 3, 4, 5, 6, 7}));

    // 12 and 24 milliseconds are within the slice, 36 are not.
    CHECK(bench.HandleSlice() == Rest::AfterInput);
    CHECK((bench.handled == std::vector<core::PhotoId>{1, 2, 3}));
    CHECK(bench.results.deferred());
    CHECK_EQ(bench.results.waiting().size(), size_t{4});
    CHECK_EQ(bench.asked, 1);  // the input is looked at only when the time is over

    // The rest goes on from there, a slice at a time.
    CHECK(bench.HandleSlice() == Rest::AfterInput);
    CHECK((bench.handled == std::vector<core::PhotoId>{1, 2, 3, 4, 5, 6}));
    CHECK(bench.results.deferred());

    // After the last one, there is nothing to come back for.
    CHECK(bench.HandleSlice() == Rest::None);
    CHECK_EQ(bench.handled.size(), size_t{7});
    CHECK(!bench.results.deferred());
    CHECK(bench.results.waiting().empty());
}

TEST(LoaderResultsSliceIsOverWhenItsTimeIsUpAndNotOnlyLater) {
    Bench bench;
    bench.inputWaits = true;
    bench.each = app::kLoaderResultsSlice;
    bench.results.Add(ResultsFor({1, 2, 3}));
    CHECK(bench.HandleSlice() == Rest::AfterInput);
    CHECK_EQ(bench.handled.size(), size_t{1});
    CHECK(bench.HandleSlice() == Rest::AfterInput);
    CHECK_EQ(bench.handled.size(), size_t{2});
    CHECK(bench.HandleSlice() == Rest::None);
    CHECK_EQ(bench.handled.size(), size_t{3});
}

TEST(LoaderResultsGoOnWhenTheInputHasBeenTakenMeanwhile) {
    Bench bench;
    bench.inputWaits = true;
    bench.each = 40ms;  // each result alone takes longer than a slice
    bench.results.Add(ResultsFor({1, 2, 3, 4}));
    CHECK(bench.HandleSlice() == Rest::AfterInput);
    CHECK_EQ(bench.handled.size(), size_t{1});

    bench.inputWaits = false;
    CHECK(bench.HandleSlice() == Rest::AfterMessages);
    CHECK_EQ(bench.handled.size(), size_t{2});
    CHECK(!bench.results.deferred());
}

TEST(LoaderResultThatIsTheLastOneNeverLeavesTheSliceUnfinished) {
    Bench bench;
    bench.inputWaits = true;
    bench.each = 5s;
    bench.results.Add(ResultsFor({1}));
    CHECK(bench.HandleSlice() == Rest::None);
    CHECK_EQ(bench.handled.size(), size_t{1});
    CHECK_EQ(bench.asked, 0);
}

TEST(LoaderResultsThatComeWhileOthersAreHandledWaitBehindThem) {
    app::LoaderResults results([] { return false; });
    results.Add(ResultsFor({1, 2}));
    std::vector<core::PhotoId> handled;
    bool added = false;
    const Rest rest = results.HandleSlice([&](app::PhotoResult& result) {
        handled.push_back(IdOf(result));
        if (!std::exchange(added, true)) {
            results.Add(ResultsFor({3}));
        }
    });
    CHECK(rest == Rest::None);
    CHECK((handled == std::vector<core::PhotoId>{1, 2, 3}));
}

TEST(LoaderResultsOfAClosingProgramAreTakenAsTheyWait) {
    // Closing looks through them in its own way, and then there are none.
    Bench bench;
    bench.results.Add(ResultsFor({8, 9}));
    std::vector<core::PhotoId> seen;
    for (const app::PhotoResult& result : bench.results.waiting()) {
        seen.push_back(IdOf(result));
    }
    CHECK((seen == std::vector<core::PhotoId>{8, 9}));
    bench.results.waiting().clear();
    CHECK(bench.HandleSlice() == Rest::None);
    CHECK(bench.handled.empty());
}

TEST(NoInputWaitsForAThreadThatHasNoWindows) {
    // The clock of Windows and its input, as the program has them: the thread of the tests has
    // no window that a key or the mouse could be meant for.
    CHECK(!app::InputWaits());
    app::LoaderResults results;
    results.Add(ResultsFor({1, 2, 3}));
    int handled = 0;
    CHECK(results.HandleSlice([&handled](app::PhotoResult&) { ++handled; }) == Rest::None);
    CHECK_EQ(handled, 3);
    CHECK_EQ(app::kLoaderResultsSlice.count(), 30);
}
